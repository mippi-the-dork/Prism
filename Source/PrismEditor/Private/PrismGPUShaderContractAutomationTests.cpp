#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Interfaces/IPluginManager.h"
#include "PrismTransforms.h"
#include "PrismGPUReferenceFixtures.h"

#if WITH_DEV_AUTOMATION_TESTS
/**
 * Preflight for connecting the Alpha 65 numeric fixtures to TextureGraph execution.
 * This is a shader SOURCE and parameter-mapping contract, not an executed GPU parity test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism66UnaryShaderSourceContract,
    "Prism.GPUValidation.UnaryShaderSourceContract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPrism66UnaryShaderSourceContract::RunTest(const FString& Parameters)
{
    const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Prism"));
    if (!TestTrue(TEXT("Prism plugin is registered"), Plugin.IsValid())) return false;

    const FString ShaderPath = FPaths::Combine(Plugin->GetBaseDir(), TEXT("Shaders/PrismOps.usf"));
    FString ShaderSource;
    if (!FFileHelper::LoadFileToString(ShaderSource, *ShaderPath))
    {
        AddError(FString::Printf(TEXT("Cannot read actual Prism shader source: %s"), *ShaderPath));
        return false;
    }

    TestEqual(TEXT("Unary Math operation ID is stable"), static_cast<int32>(EPrismOp::UnaryMath), 50);
    const int32 UnaryStart = ShaderSource.Find(TEXT("if(Operation==50)"));
    const int32 NextStart = ShaderSource.Find(TEXT("if(Operation==51)"), ESearchCase::CaseSensitive, ESearchDir::FromStart,
        UnaryStart == INDEX_NONE ? 0 : UnaryStart + 1);
    if (!TestTrue(TEXT("Unary shader branch is present"), UnaryStart != INDEX_NONE) ||
        !TestTrue(TEXT("Unary shader branch has a bounded region"), NextStart > UnaryStart)) return false;

    const FString UnaryBranch = ShaderSource.Mid(UnaryStart, NextStart - UnaryStart);
    TestTrue(TEXT("Production unary dispatch invokes shared shader math"), UnaryBranch.Contains(TEXT("PrismEvaluateUnaryMath(src, Amount, Strength, ColorA.x)")));
    const int32 HelperStart = ShaderSource.Find(TEXT("float4 PrismEvaluateUnaryMath("));
    const int32 HelperEnd = ShaderSource.Find(TEXT("float Luma("), ESearchCase::CaseSensitive, ESearchDir::FromStart, HelperStart);
    if (!TestTrue(TEXT("Shared unary math function exists"), HelperStart != INDEX_NONE && HelperEnd > HelperStart)) return false;
    const FString Helper = ShaderSource.Mid(HelperStart, HelperEnd - HelperStart);
    TestTrue(TEXT("Shader uses operation mode parameter"), Helper.Contains(TEXT("round(Amount)")));
    TestTrue(TEXT("Shader uses exponent parameter"), Helper.Contains(TEXT("pow(baseValue,Strength)")));
    TestTrue(TEXT("Shader preserves source alpha"), Helper.Contains(TEXT("float4(r,src.a)")));
    TestTrue(TEXT("Shader supports signed encoding"), Helper.Contains(TEXT("r=r*0.5+0.5")));
    TestTrue(TEXT("Shader supports magnitude encoding"), Helper.Contains(TEXT("r=abs(r)")));
    TestTrue(TEXT("GPU validation entry invokes the same shader function"), ShaderSource.Contains(TEXT("return PrismEvaluateUnaryMath(ValidationSource, ValidationMode, ValidationExponent, ValidationEncoding)")));

    // Independent math spot-check. Does not imply shader execution.
    const FLinearColor Input(-0.5f, 0.25f, 2.f, 0.6f);
    const FLinearColor Expected(0.25f, 0.0625f, 4.f, 0.6f);
    const FLinearColor Actual = PrismGPUReference::Unary(Input, 3, 2.f, 0);
    TestTrue(TEXT("Golden unary square reference is unchanged"),
        FMath::IsNearlyEqual(Expected.R, Actual.R) &&
        FMath::IsNearlyEqual(Expected.G, Actual.G) &&
        FMath::IsNearlyEqual(Expected.B, Actual.B) &&
        FMath::IsNearlyEqual(Expected.A, Actual.A));
    return true;
}
#endif
