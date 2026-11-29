#include "PrismDirectGPUValidation.h"
#include "PrismGPUPixelValidation.h"
#include "PrismGPUReferenceFixtures.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace Prism69CPU
{
    float Fract(float Value) { return Value - FMath::FloorToFloat(Value); }
    FLinearColor Pixel(int32 Kind, int32 X, int32 Y, FIntPoint Size)
    {
        const float U = (X + 0.5f) / Size.X;
        const float V = (Y + 0.5f) / Size.Y;
        if (Kind == 0) return FLinearColor(U, V, .25f, .75f);
        if (Kind == 1)
        {
            const float Value = ((X + 2 * Y) % 3) * .5f;
            return FLinearColor(Value, 1.f - Value, V, .25f + .5f * Value);
        }
        if (Kind == 2) { const float Value = .6f * U + .2f * V; return FLinearColor(Value, Value, Value, 1.f); }
        if (Kind == 3) return FLinearColor(.4f, .4f, .4f, 1.f);
        if (Kind == 4) { const float V1 = X < Size.X / 2 ? .1f : .9f; return FLinearColor(V1,V1,V1,1.f); }
        if (Kind == 5) return FLinearColor(.75f,.25f,0.f,1.f);
        if (Kind == 6) return FLinearColor(X % 2 ? 1.f : 0.f,Y % 2 ? 1.f : 0.f,0.f,1.f);
        return FLinearColor(.5f,.5f,0.f,1.f);
    }
    FLinearColor Linear(int32 Kind, FVector2f UV, FIntPoint Size)
    {
        const float X = FMath::Clamp(UV.X * Size.X - .5f, 0.f, float(Size.X - 1));
        const float Y = FMath::Clamp(UV.Y * Size.Y - .5f, 0.f, float(Size.Y - 1));
        const int32 X0 = FMath::FloorToInt(X), Y0 = FMath::FloorToInt(Y);
        const int32 X1 = FMath::Min(X0 + 1, Size.X - 1), Y1 = FMath::Min(Y0 + 1, Size.Y - 1);
        const float FX = X - X0, FY = Y - Y0;
        const FLinearColor Top = FMath::Lerp(Pixel(Kind,X0,Y0,Size),Pixel(Kind,X1,Y0,Size),FX);
        const FLinearColor Bottom = FMath::Lerp(Pixel(Kind,X0,Y1,Size),Pixel(Kind,X1,Y1,Size),FX);
        return FMath::Lerp(Top, Bottom, FY);
    }
    float Luminance(const FLinearColor& C) { return C.R * .2126f + C.G * .7152f + C.B * .0722f; }
    FVector2f ApplyBoundary(FVector2f UV, bool bRepeat)
    {
        return bRepeat ? FVector2f(Fract(UV.X), Fract(UV.Y)) :
            FVector2f(FMath::Clamp(UV.X,0.f,1.f), FMath::Clamp(UV.Y,0.f,1.f));
    }
    FLinearColor Evaluate(FPrismDirectGPUValidation::EImageOperation Operation, int32 Source, int32 Field,
        const FVector4f& Options, const FLinearColor& Target, FIntPoint Size, int32 X, int32 Y)
    {
        const FVector2f UV((X+.5f)/Size.X,(Y+.5f)/Size.Y);
        const FVector2f PixelSize(1.f/Size.X,1.f/Size.Y);
        if(Operation == FPrismDirectGPUValidation::EImageOperation::ColorDistanceMask)
            return PrismGPUReference::ColorDistanceMask(Linear(Source,UV,Size),Target,
                FMath::RoundToInt(Options.X),Options.Y,Options.Z,Options.W>.5f);
        if(Operation == FPrismDirectGPUValidation::EImageOperation::VectorWarp)
        {
            const FLinearColor Flow=Linear(Field,UV,Size);
            const FVector2f NewUV=ApplyBoundary(UV + FVector2f(2.f*Flow.R-1.f,2.f*Flow.G-1.f)
                * PixelSize * Options.X, Options.W>.5f);
            if(Options.Y>.5f)
            {
                const int32 NX=FMath::Clamp(FMath::FloorToInt(NewUV.X*Size.X),0,Size.X-1);
                const int32 NY=FMath::Clamp(FMath::FloorToInt(NewUV.Y*Size.Y),0,Size.Y-1);
                return Pixel(Source,NX,NY,Size);
            }
            return Linear(Source,NewUV,Size);
        }
        const int32 Steps=FMath::Clamp(FMath::RoundToInt(Options.Y),1,8);
        FVector2f Pos=UV;
        FLinearColor Sum=Linear(Source,Pos,Size);
        for(int32 Step=0;Step<Steps;++Step)
        {
            const float Left=Luminance(Linear(Field,ApplyBoundary(Pos-FVector2f(PixelSize.X,0.f),false),Size));
            const float Right=Luminance(Linear(Field,ApplyBoundary(Pos+FVector2f(PixelSize.X,0.f),false),Size));
            const float Up=Luminance(Linear(Field,ApplyBoundary(Pos-FVector2f(0.f,PixelSize.Y),false),Size));
            const float Down=Luminance(Linear(Field,ApplyBoundary(Pos+FVector2f(0.f,PixelSize.Y),false),Size));
            const FVector2f Slope(Right-Left,Down-Up);
            const float Magnitude=Slope.Length();
            if(Magnitude>=.000001f)
            {
                const float Influence=FMath::Clamp(Magnitude*Options.Z,0.f,1.f);
                Pos=ApplyBoundary(Pos-(Slope/Magnitude)*PixelSize*(Options.X/Steps)*Influence,Options.W>.5f);
            }
            Sum+=Linear(Source,Pos,Size);
        }
        return Sum * (1.f/(Steps+1));
    }
    bool Check(FAutomationTestBase& Test, const TCHAR* Label,
        FPrismDirectGPUValidation::EImageOperation Operation, int32 Source, int32 Field,
        FVector4f Options, FLinearColor Target, FIntPoint Size, float Tolerance)
    {
        TArray<FLinearColor> Actual;
        FString Error;
        if(!FPrismDirectGPUValidation::RenderImage(Operation,Source,Field,Options,Target,Size,Actual,Error))
        {
            Test.AddError(FString::Printf(TEXT("%s: real GPU render/readback failed: %s"),Label,*Error));
            return false;
        }
        TArray<FLinearColor> Expected;
        Expected.Reserve(Size.X*Size.Y);
        for(int32 Y=0;Y<Size.Y;++Y)
            for(int32 X=0;X<Size.X;++X)
                Expected.Add(Evaluate(Operation,Source,Field,Options,Target,Size,X,Y));
        const FPrismPixelComparison Result=FPrismGPUPixelValidation::Compare(Expected,Actual,Size.X,Size.Y,Tolerance);
        if(!Result.bValid || Result.FailedPixels)
        {
            Test.AddError(FString::Printf(TEXT("%s (%dx%d source=%d field=%d): %s"),
                Label,Size.X,Size.Y,Source,Field,*Result.Describe(Size.X)));
            return false;
        }
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism69ImageColorMask,
    "Prism.GPUValidation.FullImage.ColorDistanceImageParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism69ImageColorMask::RunTest(const FString& Parameters)
{
    using namespace Prism69CPU;
    using E=FPrismDirectGPUValidation::EImageOperation;
    bool Pass=true;
    Pass=Check(*this,TEXT("RGB nonuniform"),E::ColorDistanceMask,0,7,FVector4f(0,.18f,.14f,0),FLinearColor(.4f,.6f,.25f),{11,7},.008f)&&Pass;
    Pass=Check(*this,TEXT("RGB invert checker"),E::ColorDistanceMask,1,7,FVector4f(0,.25f,.2f,1),FLinearColor(0,.9f,.2f),{12,9},.008f)&&Pass;
    Pass=Check(*this,TEXT("Maximum channel"),E::ColorDistanceMask,1,7,FVector4f(1,.2f,.25f,0),FLinearColor(.25f,.6f,.4f),{9,5},.008f)&&Pass;
    Pass=Check(*this,TEXT("HSV hue"),E::ColorDistanceMask,0,7,FVector4f(2,.3f,.2f,1),FLinearColor(.1f,.5f,.8f),{13,9},.012f)&&Pass;
    return Pass;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism69ImageWarp,
    "Prism.GPUValidation.FullImage.VectorWarpSampleParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism69ImageWarp::RunTest(const FString& Parameters)
{
    using namespace Prism69CPU;
    using E=FPrismDirectGPUValidation::EImageOperation;
    bool Pass=true;
    Pass=Check(*this,TEXT("neutral field linear"),E::VectorWarp,0,7,FVector4f(2,0,0,0),{}, {11,7},.007f)&&Pass;
    Pass=Check(*this,TEXT("constant flow linear clamp"),E::VectorWarp,0,5,FVector4f(3,0,0,0),{}, {11,7},.007f)&&Pass;
    Pass=Check(*this,TEXT("constant flow linear wrap UV"),E::VectorWarp,1,5,FVector4f(2.5f,0,0,1),{}, {12,8},.009f)&&Pass;
    Pass=Check(*this,TEXT("checker flow nearest"),E::VectorWarp,1,6,FVector4f(2,1,0,0),{}, {12,9},.008f)&&Pass;
    Pass=Check(*this,TEXT("checker flow nearest wrap UV"),E::VectorWarp,1,6,FVector4f(3,1,0,1),{}, {9,7},.008f)&&Pass;
    Pass=Check(*this,TEXT("negative displacement"),E::VectorWarp,0,5,FVector4f(-2.75f,0,0,0),{}, {11,7},.007f)&&Pass;
    return Pass;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism69ImageSlope,
    "Prism.GPUValidation.FullImage.SlopeBlurAccumulationParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism69ImageSlope::RunTest(const FString& Parameters)
{
    using namespace Prism69CPU;
    using E=FPrismDirectGPUValidation::EImageOperation;
    bool Pass=true;
    Pass=Check(*this,TEXT("flat height identity"),E::SlopeBlur,1,3,FVector4f(5,8,4,0),{}, {12,8},.008f)&&Pass;
    Pass=Check(*this,TEXT("zero strength"),E::SlopeBlur,1,2,FVector4f(0,8,4,0),{}, {9,7},.008f)&&Pass;
    Pass=Check(*this,TEXT("ramp 1 sample"),E::SlopeBlur,0,2,FVector4f(3,1,6,0),{}, {11,7},.009f)&&Pass;
    Pass=Check(*this,TEXT("ramp 4 samples"),E::SlopeBlur,0,2,FVector4f(4,4,8,0),{}, {13,9},.010f)&&Pass;
    Pass=Check(*this,TEXT("ramp 8 samples wrap"),E::SlopeBlur,1,2,FVector4f(6,8,7,1),{}, {11,7},.012f)&&Pass;
    Pass=Check(*this,TEXT("ridge field"),E::SlopeBlur,1,4,FVector4f(2,5,3,0),{}, {12,8},.011f)&&Pass;
    return Pass;
}
#endif
