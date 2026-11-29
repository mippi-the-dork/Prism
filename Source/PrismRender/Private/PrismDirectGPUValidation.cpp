#include "PrismDirectGPUValidation.h"
#include "GlobalShader.h"
#include "DataDrivenShaderPlatformInfo.h"
#include "Engine/TextureRenderTarget.h"
#include "ShaderParameterStruct.h"
#include "PixelShaderUtils.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderTargetPool.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderingThread.h"
#include "RHI.h"
#include <type_traits>

class FPrismUnaryValidationPS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FPrismUnaryValidationPS);
    SHADER_USE_PARAMETER_STRUCT(FPrismUnaryValidationPS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
        SHADER_PARAMETER(FVector4f, ValidationSource)
        SHADER_PARAMETER(float, ValidationMode)
        SHADER_PARAMETER(float, ValidationExponent)
        SHADER_PARAMETER(float, ValidationEncoding)
        RENDER_TARGET_BINDING_SLOTS()
    END_SHADER_PARAMETER_STRUCT()
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    {
        return IsPCPlatform(Parameters.Platform) && EnumHasAllFlags(Parameters.Flags, EShaderPermutationFlags::HasEditorOnlyData);
    }
};
IMPLEMENT_GLOBAL_SHADER(FPrismUnaryValidationPS, "/Plugin/Prism/PrismOps.usf", "FSH_PrismUnaryValidationPS", SF_Pixel);

bool FPrismDirectGPUValidation::RenderUnary(const FLinearColor& Source, int32 Mode, float Exponent,
    int32 Encoding, TArray<FLinearColor>& Pixels, FString& Error)
{
    Pixels.Reset();
    Error.Reset();
    if (!FApp::CanEverRender() || !GIsRHIInitialized)
    {
        Error = TEXT("Direct GPU validation requires an initialized rendering RHI");
        return false;
    }
    constexpr int32 Width = 4;
    constexpr int32 Height = 4;
    UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    if (!Target) { Error = TEXT("Unable to allocate validation render target"); return false; }
    Target->AddToRoot();
    Target->InitCustomFormat(Width, Height, PF_FloatRGBA, true);
    Target->UpdateResourceImmediate(true);
    FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
    if (!Resource)
    {
        Target->RemoveFromRoot();
        Error = TEXT("Validation render target has no resource");
        return false;
    }
    ENQUEUE_RENDER_COMMAND(PrismDirectGPUUnary)([Resource, Source, Mode, Exponent, Encoding](FRHICommandListImmediate& RHICmdList)
    {
        FRDGBuilder GraphBuilder(RHICmdList);
        FRDGTextureRef Texture = GraphBuilder.RegisterExternalTexture(
            CreateRenderTarget(Resource->GetRenderTargetTexture(), TEXT("PrismUnaryValidationOutput")));
        TShaderMapRef<FPrismUnaryValidationPS> Shader(GetGlobalShaderMap(GMaxRHIFeatureLevel));
        auto* Params = GraphBuilder.AllocParameters<FPrismUnaryValidationPS::FParameters>();
        Params->ValidationSource = FVector4f(Source.R, Source.G, Source.B, Source.A);
        Params->ValidationMode = static_cast<float>(Mode);
        Params->ValidationExponent = Exponent;
        Params->ValidationEncoding = static_cast<float>(Encoding);
        Params->RenderTargets[0] = FRenderTargetBinding(Texture, ERenderTargetLoadAction::EClear);
        FPixelShaderUtils::AddFullscreenPass(GraphBuilder, GetGlobalShaderMap(GMaxRHIFeatureLevel),
            RDG_EVENT_NAME("Prism.DirectUnaryValidation"), Shader, Params, FIntRect(0, 0, 4, 4));
        GraphBuilder.Execute();
    });
    FlushRenderingCommands();
    const bool bRead = Resource->ReadLinearColorPixels(Pixels);
    Target->RemoveFromRoot();
    if (!bRead || Pixels.Num() != Width * Height)
    {
        Error = FString::Printf(TEXT("Direct shader GPU readback failed: %d/%d pixels"), Pixels.Num(), Width * Height);
        Pixels.Reset();
        return false;
    }
    return true;
}

// The validation entrypoints share HLSL helpers with PrismOps.usf production dispatch.
#define PRISM_DEFINE_VALIDATION_SHADER(ShaderName, ShaderEntry) \
class ShaderName : public FGlobalShader \
{ \
public: \
    DECLARE_GLOBAL_SHADER(ShaderName); \
    SHADER_USE_PARAMETER_STRUCT(ShaderName,FGlobalShader); \
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters,) \
        SHADER_PARAMETER(FVector4f,ValidationSource) \
        SHADER_PARAMETER(FVector4f,ValidationTarget) \
        SHADER_PARAMETER(FVector4f,ValidationUVField) \
        SHADER_PARAMETER(FVector4f,ValidationOptions) \
        SHADER_PARAMETER(FVector4f,ValidationResolution) \
        RENDER_TARGET_BINDING_SLOTS() \
    END_SHADER_PARAMETER_STRUCT() \
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters) \
    { return IsPCPlatform(Parameters.Platform) && EnumHasAllFlags(Parameters.Flags,EShaderPermutationFlags::HasEditorOnlyData); } \
}; \
IMPLEMENT_GLOBAL_SHADER(ShaderName,"/Plugin/Prism/PrismOps.usf",ShaderEntry,SF_Pixel)
PRISM_DEFINE_VALIDATION_SHADER(FPrismColorDistanceValidationPS,"FSH_PrismColorDistanceValidationPS");
PRISM_DEFINE_VALIDATION_SHADER(FPrismVectorWarpValidationPS,"FSH_PrismVectorWarpValidationPS");
PRISM_DEFINE_VALIDATION_SHADER(FPrismSlopeStepValidationPS,"FSH_PrismSlopeStepValidationPS");
#undef PRISM_DEFINE_VALIDATION_SHADER

bool FPrismDirectGPUValidation::RenderReference(EReferenceOperation Operation, const FLinearColor& Source,
    const FLinearColor& TargetColor, const FVector4f& UVField, const FVector4f& Options,
    const FVector4f& ResolutionAndSlope, TArray<FLinearColor>& Pixels, FString& Error)
{
    Pixels.Reset(); Error.Reset();
    if (!FApp::CanEverRender() || !GIsRHIInitialized)
    {
        Error=TEXT("GPU parity requires a rendering RHI"); return false;
    }
    constexpr int32 Width=4, Height=4;
    UTextureRenderTarget2D* Target=NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    if(!Target) { Error=TEXT("Could not create GPU validation target"); return false; }
    Target->AddToRoot();
    Target->InitCustomFormat(Width,Height,PF_FloatRGBA,true);
    Target->UpdateResourceImmediate(true);
    FTextureRenderTargetResource* Resource=Target->GameThread_GetRenderTargetResource();
    if(!Resource) { Target->RemoveFromRoot(); Error=TEXT("Render target has no resource"); return false; }
    ENQUEUE_RENDER_COMMAND(Prism68ReferenceGPU)([Resource,Source,TargetColor,UVField,Options,ResolutionAndSlope,Operation](FRHICommandListImmediate& RHICmdList)
    {
        FRDGBuilder GraphBuilder(RHICmdList);
        FRDGTextureRef Texture=GraphBuilder.RegisterExternalTexture(CreateRenderTarget(Resource->GetRenderTargetTexture(),TEXT("Prism68GPUReference")));
        auto Execute = [&](auto ShaderTag)
        {
            using FShaderType=std::remove_pointer_t<decltype(ShaderTag)>;
            TShaderMapRef<FShaderType> Shader(GetGlobalShaderMap(GMaxRHIFeatureLevel));
            auto* Params=GraphBuilder.AllocParameters<typename FShaderType::FParameters>();
            Params->ValidationSource=FVector4f(Source.R,Source.G,Source.B,Source.A);
            Params->ValidationTarget=FVector4f(TargetColor.R,TargetColor.G,TargetColor.B,TargetColor.A);
            Params->ValidationUVField=UVField;
            Params->ValidationOptions=Options;
            Params->ValidationResolution=ResolutionAndSlope;
            Params->RenderTargets[0]=FRenderTargetBinding(Texture,ERenderTargetLoadAction::EClear);
            FPixelShaderUtils::AddFullscreenPass(GraphBuilder,GetGlobalShaderMap(GMaxRHIFeatureLevel),
                RDG_EVENT_NAME("Prism.DirectReferenceValidation"),Shader,Params,FIntRect(0,0,Width,Height));
        };
        switch(Operation)
        {
            case EReferenceOperation::ColorDistanceMask: Execute((FPrismColorDistanceValidationPS*)nullptr); break;
            case EReferenceOperation::VectorWarpUV: Execute((FPrismVectorWarpValidationPS*)nullptr); break;
            case EReferenceOperation::SlopeStepUV: Execute((FPrismSlopeStepValidationPS*)nullptr); break;
        }
        GraphBuilder.Execute();
    });
    FlushRenderingCommands();
    const bool bRead=Resource->ReadLinearColorPixels(Pixels);
    Target->RemoveFromRoot();
    if(!bRead || Pixels.Num()!=Width*Height)
    {
        Error=FString::Printf(TEXT("GPU readback failed: %d/%d pixels"),Pixels.Num(),Width*Height);
        Pixels.Reset(); return false;
    }
    return true;
}

// Alpha69: both inputs are generated into independent RDG render textures, then
// consumed by the same production image-sampling helpers as PrismOps.usf.
class FPrismImageFixturePS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FPrismImageFixturePS);
    SHADER_USE_PARAMETER_STRUCT(FPrismImageFixturePS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
        SHADER_PARAMETER(int32, ValidationFixtureKind)
        SHADER_PARAMETER(FVector4f, ValidationResolution)
        RENDER_TARGET_BINDING_SLOTS()
    END_SHADER_PARAMETER_STRUCT()
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    { return IsPCPlatform(Parameters.Platform) && EnumHasAllFlags(Parameters.Flags, EShaderPermutationFlags::HasEditorOnlyData); }
};
IMPLEMENT_GLOBAL_SHADER(FPrismImageFixturePS, "/Plugin/Prism/PrismOps.usf", "FSH_PrismImageFixturePS", SF_Pixel);

class FPrismFullImageValidationPS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FPrismFullImageValidationPS);
    SHADER_USE_PARAMETER_STRUCT(FPrismFullImageValidationPS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
        SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Input)
        SHADER_PARAMETER_RDG_TEXTURE(Texture2D, InputB)
        SHADER_PARAMETER(int32, ValidationImageOperation)
        SHADER_PARAMETER(FVector4f, ValidationResolution)
        SHADER_PARAMETER(FVector4f, ValidationImageOptions)
        SHADER_PARAMETER(FVector4f, ValidationTarget)
        RENDER_TARGET_BINDING_SLOTS()
    END_SHADER_PARAMETER_STRUCT()
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    { return IsPCPlatform(Parameters.Platform) && EnumHasAllFlags(Parameters.Flags, EShaderPermutationFlags::HasEditorOnlyData); }
};
IMPLEMENT_GLOBAL_SHADER(FPrismFullImageValidationPS, "/Plugin/Prism/PrismOps.usf", "FSH_PrismImageValidationPS", SF_Pixel);

bool FPrismDirectGPUValidation::RenderImage(EImageOperation Operation, int32 SourceFixture, int32 FieldFixture,
    const FVector4f& Options, const FLinearColor& TargetColor,
    FIntPoint Size, TArray<FLinearColor>& Pixels, FString& Error)
{
    Pixels.Reset(); Error.Reset();
    if (!FApp::CanEverRender() || !GIsRHIInitialized)
    { Error = TEXT("Full-image GPU validation requires an initialized RHI"); return false; }
    if (Size.X < 2 || Size.Y < 2 || Size.X > 256 || Size.Y > 256)
    { Error = TEXT("Invalid image fixture dimensions"); return false; }
    if (SourceFixture < 0 || SourceFixture > 7 || FieldFixture < 0 || FieldFixture > 7)
    { Error = TEXT("Invalid fixture pattern"); return false; }

    UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    if (!Target) { Error = TEXT("Failed to allocate full-image output"); return false; }
    Target->AddToRoot();
    Target->InitCustomFormat(Size.X, Size.Y, PF_FloatRGBA, true);
    Target->UpdateResourceImmediate(true);
    FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
    if (!Resource)
    { Target->RemoveFromRoot(); Error = TEXT("Full-image target has no GPU resource"); return false; }

    ENQUEUE_RENDER_COMMAND(Prism69FullImage)([Resource, Operation, SourceFixture, FieldFixture, Options, TargetColor, Size](FRHICommandListImmediate& RHICmdList)
    {
        FRDGBuilder GraphBuilder(RHICmdList);
        FRDGTextureRef Output = GraphBuilder.RegisterExternalTexture(
            CreateRenderTarget(Resource->GetRenderTargetTexture(), TEXT("Prism69FullImageOutput")));
        FRDGTextureDesc InputDesc = FRDGTextureDesc::Create2D(Size, PF_FloatRGBA,
            FClearValueBinding::Black, TexCreate_RenderTargetable | TexCreate_ShaderResource);
        FRDGTextureRef Source = GraphBuilder.CreateTexture(InputDesc, TEXT("Prism69SourceFixture"));
        FRDGTextureRef Field = GraphBuilder.CreateTexture(InputDesc, TEXT("Prism69FieldFixture"));
        const FIntRect Rect(0, 0, Size.X, Size.Y);
        auto AddFixturePass = [&](FRDGTextureRef Destination, int32 FixtureKind)
        {
            TShaderMapRef<FPrismImageFixturePS> Shader(GetGlobalShaderMap(GMaxRHIFeatureLevel));
            auto* Params = GraphBuilder.AllocParameters<FPrismImageFixturePS::FParameters>();
            Params->ValidationFixtureKind = FixtureKind;
            Params->ValidationResolution = FVector4f((float)Size.X, (float)Size.Y, 0, 0);
            Params->RenderTargets[0] = FRenderTargetBinding(Destination, ERenderTargetLoadAction::EClear);
            FPixelShaderUtils::AddFullscreenPass(GraphBuilder, GetGlobalShaderMap(GMaxRHIFeatureLevel),
                RDG_EVENT_NAME("Prism.ImageFixture"), Shader, Params, Rect);
        };
        AddFixturePass(Source, SourceFixture);
        AddFixturePass(Field, FieldFixture);

        TShaderMapRef<FPrismFullImageValidationPS> Shader(GetGlobalShaderMap(GMaxRHIFeatureLevel));
        auto* Params = GraphBuilder.AllocParameters<FPrismFullImageValidationPS::FParameters>();
        Params->Input = Source;
        Params->InputB = Field;
        Params->ValidationImageOperation = static_cast<int32>(Operation);
        Params->ValidationResolution = FVector4f((float)Size.X, (float)Size.Y, 0, 0);
        Params->ValidationImageOptions = Options;
        Params->ValidationTarget = FVector4f(TargetColor.R, TargetColor.G, TargetColor.B, TargetColor.A);
        Params->RenderTargets[0] = FRenderTargetBinding(Output, ERenderTargetLoadAction::EClear);
        FPixelShaderUtils::AddFullscreenPass(GraphBuilder, GetGlobalShaderMap(GMaxRHIFeatureLevel),
            RDG_EVENT_NAME("Prism.FullImageGPUValidation"), Shader, Params, Rect);
        GraphBuilder.Execute();
    });
    FlushRenderingCommands();
    const bool bRead = Resource->ReadLinearColorPixels(Pixels);
    Target->RemoveFromRoot();
    if (!bRead || Pixels.Num() != Size.X * Size.Y)
    {
        Error = FString::Printf(TEXT("Full-image GPU readback failed: %d/%d pixels"), Pixels.Num(), Size.X * Size.Y);
        Pixels.Reset();
        return false;
    }
    return true;
}
