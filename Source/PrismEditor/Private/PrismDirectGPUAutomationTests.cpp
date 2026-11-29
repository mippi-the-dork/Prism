#include "PrismDirectGPUValidation.h"
#include "PrismGPUPixelValidation.h"
#include "PrismGPUReferenceFixtures.h"
#include "Misc/AutomationTest.h"
#include "RHI.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism67DirectUnaryGPUParity,
    "Prism.GPUValidation.DirectShader.UnaryMathNumericParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPrism67DirectUnaryGPUParity::RunTest(const FString& Parameters)
{
    if (!FApp::CanEverRender() || !GIsRHIInitialized)
    {
        AddError(TEXT("GPU PARITY NOT EXECUTED: rendering RHI is missing; this test must not silently pass"));
        return false;
    }
    struct FCase { const TCHAR* Label; FLinearColor Source; int32 Mode; float Exponent; int32 Encoding; float Tolerance; };
    const FCase Cases[] = {
        {TEXT("absolute/signed"), FLinearColor(-0.5f, 0.25f, 1.5f, 0.6f), 0, 1.f, 0, 0.002f},
        {TEXT("negate/raw"), FLinearColor(-0.5f, 0.25f, 2.f, 0.7f), 1, 1.f, 0, 0.002f},
        {TEXT("reciprocal/safe"), FLinearColor(-0.5f, 0.25f, 2.f, 0.8f), 2, 1.f, 0, 0.01f},
        {TEXT("square/HDR"), FLinearColor(-0.5f, 0.25f, 2.f, 0.5f), 3, 1.f, 0, 0.003f},
        {TEXT("sqrt/negative-domain"), FLinearColor(-0.5f, 0.25f, 1.f, 0.45f), 4, 1.f, 0, 0.003f},
        {TEXT("log/safe"), FLinearColor(0.25f, 0.5f, 2.f, 0.9f), 6, 1.f, 0, 0.006f},
        {TEXT("sine/raw"), FLinearColor(-0.5f, 0.25f, 1.f, 0.4f), 7, 1.f, 0, 0.003f},
        {TEXT("fraction/signed"), FLinearColor(-0.5f, 0.25f, 1.5f, 0.8f), 11, 1.f, 1, 0.003f},
        {TEXT("sign/magnitude"), FLinearColor(-0.5f, 0.0f, 2.f, 0.6f), 12, 1.f, 2, 0.003f},
        {TEXT("power/HDR"), FLinearColor(0.5f, 1.0f, 2.f, 0.6f), 14, 2.f, 0, 0.004f},
        {TEXT("negative-power/safe"), FLinearColor(0.5f, 1.f, 2.f, 0.6f), 14, -1.f, 0, 0.01f},
    };
    bool bAllPassed = true;
    for (const FCase& Case : Cases)
    {
        TArray<FLinearColor> Actual;
        FString Error;
        if (!FPrismDirectGPUValidation::RenderUnary(Case.Source, Case.Mode, Case.Exponent, Case.Encoding, Actual, Error))
        {
            AddError(FString::Printf(TEXT("%s: %s"), Case.Label, *Error));
            bAllPassed = false;
            continue;
        }
        TArray<FLinearColor> Expected;
        Expected.Init(PrismGPUReference::Unary(Case.Source, Case.Mode, Case.Exponent, Case.Encoding), 16);
        const FPrismPixelComparison Comparison = FPrismGPUPixelValidation::Compare(Expected, Actual, 4, 4, Case.Tolerance);
        if (!Comparison.bValid || Comparison.FailedPixels != 0)
        {
            AddError(FString::Printf(TEXT("%s mode=%d encoding=%d: %s"), Case.Label,
                Case.Mode, Case.Encoding, *Comparison.Describe(4)));
            bAllPassed = false;
        }
    }
    return bAllPassed;
}

namespace
{
    bool CompareDirectCase(FAutomationTestBase& Test, const TCHAR* Label,
        FPrismDirectGPUValidation::EReferenceOperation Operation,
        const FLinearColor& Source, const FLinearColor& Target, const FVector4f& UVField,
        const FVector4f& Options, const FVector4f& ResolutionAndSlope,
        const FLinearColor& ExpectedColor, float Tolerance)
    {
        TArray<FLinearColor> Actual;
        FString Error;
        if(!FPrismDirectGPUValidation::RenderReference(Operation,Source,Target,UVField,Options,ResolutionAndSlope,Actual,Error))
        {
            Test.AddError(FString::Printf(TEXT("%s: GPU execution/readback failed: %s"),Label,*Error));
            return false;
        }
        TArray<FLinearColor> Expected;
        Expected.Init(ExpectedColor,16);
        const FPrismPixelComparison Comparison=FPrismGPUPixelValidation::Compare(Expected,Actual,4,4,Tolerance);
        if(!Comparison.bValid || Comparison.FailedPixels>0)
        {
            Test.AddError(FString::Printf(TEXT("%s: %s"),Label,*Comparison.Describe(4)));
            return false;
        }
        return true;
    }
    FLinearColor UVResult(const FVector2f& UV) { return FLinearColor(UV.X,UV.Y,0,1); }
    // Independent golden for one slope integration step. This must not use the HLSL helper.
    FVector2f SlopeStepCPU(FVector2f UV, FVector2f Slope, FVector2f Size,
        float Strength, float Count, float Radius, bool bRepeat)
    {
        const float Magnitude=Slope.Length();
        if(Magnitude<0.000001f) return UV;
        const float Influence=FMath::Clamp(Magnitude*Radius,0.f,1.f);
        const FVector2f Unit=Slope/Magnitude;
        FVector2f Out=UV-FVector2f(Unit.X/Size.X,Unit.Y/Size.Y)*(Strength/Count)*Influence;
        if(bRepeat) return FVector2f(Out.X-FMath::FloorToFloat(Out.X),Out.Y-FMath::FloorToFloat(Out.Y));
        return FVector2f(FMath::Clamp(Out.X,0.f,1.f),FMath::Clamp(Out.Y,0.f,1.f));
    }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism68ColorDistanceGPUParity,
    "Prism.GPUValidation.DirectShader.ColorDistanceNumericParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism68ColorDistanceGPUParity::RunTest(const FString& Parameters)
{
    struct FCase { const TCHAR* Name; FLinearColor Source; FLinearColor Target; int32 Metric; float Tolerance; float Softness; bool Invert; };
    const FCase Cases[]={
        {TEXT("RGB/equal"),FLinearColor(.2f,.3f,.4f,0.25f),FLinearColor(.2f,.3f,.4f),0,.05f,.05f,false},
        {TEXT("RGB/far"),FLinearColor(1,0,0),FLinearColor(0,1,0),0,.1f,.2f,false},
        {TEXT("RGB/feather"),FLinearColor(.2f,.3f,.4f),FLinearColor(.4f,.3f,.4f),0,.04f,.2f,false},
        {TEXT("RGB/inverted"),FLinearColor(.2f,.3f,.4f),FLinearColor(.4f,.3f,.4f),0,.04f,.2f,true},
        {TEXT("MAX/equal"),FLinearColor(.25f,.5f,.75f),FLinearColor(.25f,.5f,.75f),1,.05f,.08f,false},
        {TEXT("MAX/channel"),FLinearColor(.25f,.5f,.75f),FLinearColor(.25f,.1f,.75f),1,.1f,.3f,false},
        {TEXT("MAX/invert"),FLinearColor(.25f,.5f,.75f),FLinearColor(.25f,.1f,.75f),1,.1f,.3f,true},
        {TEXT("HSV/hue-wrap"),FLinearColor(1,.01f,0),FLinearColor(1,0,.01f),2,.02f,.06f,false},
        {TEXT("HSV/value"),FLinearColor(.2f,.3f,.4f),FLinearColor(.4f,.6f,.8f),2,.02f,.3f,false},
        {TEXT("HSV/invert"),FLinearColor(0,1,.25f),FLinearColor(1,0,.25f),2,.1f,.4f,true},
        {TEXT("hard-step"),FLinearColor(.5f,.5f,.5f),FLinearColor(.5f,.5f,.5f),0,.01f,0.f,false},
        {TEXT("HDR/rgb"),FLinearColor(2.f,.1f,-.2f),FLinearColor(.3f,.2f,.1f),0,.2f,.4f,false}
    };
    bool All=true;
    for(const FCase& C: Cases)
    {
        const FLinearColor Expected=PrismGPUReference::ColorDistanceMask(C.Source,C.Target,C.Metric,C.Tolerance,C.Softness,C.Invert);
        All=CompareDirectCase(*this,C.Name,FPrismDirectGPUValidation::EReferenceOperation::ColorDistanceMask,
            C.Source,C.Target,FVector4f(0,0,0,0),FVector4f((float)C.Metric,C.Tolerance,C.Softness,C.Invert?1.f:0.f),
            FVector4f(64,64,0,0),Expected,.006f)&&All;
    }
    return All;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism68VectorWarpGPUParity,
    "Prism.GPUValidation.DirectShader.VectorWarpUVNumericParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism68VectorWarpGPUParity::RunTest(const FString& Parameters)
{
    struct FCase { const TCHAR* Name; FVector2f UV; FVector2f Field; FVector2f Size; float Strength; bool Repeat; };
    const FCase Cases[]={
        {TEXT("neutral"),{.3f,.7f},{.5f,.5f},{64,64},32,false},
        {TEXT("positive-x"),{.3f,.7f},{1,.5f},{64,64},16,false},
        {TEXT("negative-x"),{.3f,.7f},{0,.5f},{64,64},16,false},
        {TEXT("positive-y"),{.3f,.7f},{.5f,1},{64,64},16,false},
        {TEXT("negative-y"),{.3f,.7f},{.5f,0},{64,64},16,false},
        {TEXT("clamp-high"),{.95f,.95f},{1,1},{16,16},16,false},
        {TEXT("clamp-low"),{.05f,.05f},{0,0},{16,16},16,false},
        {TEXT("repeat-positive"),{.95f,.95f},{1,1},{16,16},8,true},
        {TEXT("repeat-negative"),{.05f,.05f},{0,0},{16,16},8,true},
        {TEXT("non-square"),{.25f,.75f},{.7f,.2f},{64,32},7,false},
        {TEXT("negative-strength"),{.25f,.75f},{.7f,.2f},{64,32},-7,false}
    };
    bool All=true;
    for(const FCase& C: Cases)
    {
        const FVector2f Expected=PrismGPUReference::VectorWarpUV(C.UV,C.Field,C.Size,C.Strength,C.Repeat);
        All=CompareDirectCase(*this,C.Name,FPrismDirectGPUValidation::EReferenceOperation::VectorWarpUV,
            FLinearColor::Black,FLinearColor::Black,FVector4f(C.UV.X,C.UV.Y,C.Field.X,C.Field.Y),
            FVector4f(C.Strength,0,0,C.Repeat?1.f:0.f),FVector4f(C.Size.X,C.Size.Y,0,0),UVResult(Expected),.003f)&&All;
    }
    return All;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism68SlopeGPUParity,
    "Prism.GPUValidation.DirectShader.SlopeStepNumericParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism68SlopeGPUParity::RunTest(const FString& Parameters)
{
    struct FCase { const TCHAR* Name; FVector2f UV; FVector2f Slope; FVector2f Size; float Strength; float Steps; float Radius; bool Repeat; };
    const FCase Cases[]={
        {TEXT("flat-height"),{.5f,.5f},{0,0},{64,64},8,4,1,false},
        {TEXT("zero-strength"),{.5f,.5f},{.3f,-.4f},{64,64},0,4,1,false},
        {TEXT("x-gradient"),{.5f,.5f},{.2f,0},{64,64},8,4,4,false},
        {TEXT("y-gradient"),{.5f,.5f},{0,-.4f},{64,64},8,4,4,false},
        {TEXT("diagonal"),{.5f,.5f},{.2f,.3f},{64,32},4,2,3,false},
        {TEXT("weak-influence"),{.5f,.5f},{.0001f,0},{64,64},8,4,.1f,false},
        {TEXT("clamp-edge"),{.01f,.01f},{.9f,.2f},{16,16},8,1,3,false},
        {TEXT("repeat-edge"),{.01f,.01f},{.9f,.2f},{16,16},8,1,3,true},
        {TEXT("multiple-steps"),{.7f,.2f},{.3f,.4f},{128,64},6,8,8,false},
        {TEXT("negative-strength"),{.5f,.5f},{.2f,.3f},{64,64},-5,4,3,false}
    };
    bool All=true;
    for(const FCase& C: Cases)
    {
        const FVector2f Expected=SlopeStepCPU(C.UV,C.Slope,C.Size,C.Strength,C.Steps,C.Radius,C.Repeat);
        All=CompareDirectCase(*this,C.Name,FPrismDirectGPUValidation::EReferenceOperation::SlopeStepUV,
            FLinearColor::Black,FLinearColor::Black,FVector4f(C.UV.X,C.UV.Y,0,0),
            FVector4f(C.Strength,C.Steps,C.Radius,C.Repeat?1.f:0.f),FVector4f(C.Size.X,C.Size.Y,C.Slope.X,C.Slope.Y),
            UVResult(Expected),.003f)&&All;
    }
    return All;
}
#endif
