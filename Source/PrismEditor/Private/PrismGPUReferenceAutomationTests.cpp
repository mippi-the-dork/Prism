#include "PrismGPUReferenceFixtures.h"
#include "PrismGPUPixelValidation.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace
{
    bool CompareFixture(FAutomationTestBase& Test, const TCHAR* Label, const TArray<FLinearColor>& Expected,
        const TArray<FLinearColor>& Actual, int32 Width, int32 Height, float Epsilon = 0.0005f)
    {
        const FPrismPixelComparison Result = FPrismGPUPixelValidation::Compare(Expected, Actual, Width, Height, Epsilon);
        Test.TestTrue(FString::Printf(TEXT("%s comparison dimensions"), Label), Result.bValid);
        Test.TestEqual(FString::Printf(TEXT("%s: %s"), Label, *Result.Describe(Width)), Result.FailedPixels, 0);
        return Result.bValid && Result.FailedPixels == 0;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism65UnaryGold, "Prism.GPUValidation.Golden.UnaryMathCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism65UnaryGold::RunTest(const FString& Parameters)
{
    const TArray<FLinearColor> Sources = {
        FLinearColor(-0.5f, 0.25f, 2.f, 0.25f), FLinearColor(0.f, 0.5f, 1.f, 0.75f),
        FLinearColor(-1.f, 2.f, 4.f, 1.f), FLinearColor(0.2f, 0.7f, 0.9f, 0.f)};
    const TArray<FLinearColor> Square = {
        FLinearColor(0.25f, 0.0625f, 4.f, 0.25f), FLinearColor(0.f, 0.25f, 1.f, 0.75f),
        FLinearColor(1.f, 4.f, 16.f, 1.f), FLinearColor(0.04f, 0.49f, 0.81f, 0.f)};
    TArray<FLinearColor> Actual;
    for (const FLinearColor& C : Sources) Actual.Add(PrismGPUReference::Unary(C, 3, 2.f, 0));
    CompareFixture(*this, TEXT("Unary square"), Square, Actual, 2, 2);
    TestTrue(TEXT("Power clamps negative bases for non-negative exponents"),
        FMath::IsNearlyEqual(PrismGPUReference::Unary(Sources[0], 14, 2.f, 0).R, 0.f));
    TestTrue(TEXT("Reciprocal zero safe"), FMath::IsFinite(PrismGPUReference::Unary(Sources[1], 2, 1.f, 0).R));
    TestTrue(TEXT("Signed encoding"), FMath::IsNearlyEqual(PrismGPUReference::Unary(Sources[0], 1, 1.f, 1).R, .75f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism65ColorGold, "Prism.GPUValidation.Golden.ColorDistanceMaskCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism65ColorGold::RunTest(const FString& Parameters)
{
    const FLinearColor Red(1.f, 0.f, 0.f, 0.4f), Blue(0.f, 0.f, 1.f, 0.6f);
    for (int32 Metric = 0; Metric < 3; ++Metric)
    {
        const FLinearColor Exact = PrismGPUReference::ColorDistanceMask(Red, Red, Metric, .1f, .05f, false);
        TestTrue(TEXT("Exact color white mask"), FMath::IsNearlyEqual(Exact.R, 1.f));
        TestTrue(TEXT("Mask alpha must be opaque"), FMath::IsNearlyEqual(Exact.A, 1.f));
        const FLinearColor Inverted = PrismGPUReference::ColorDistanceMask(Red, Red, Metric, .1f, .05f, true);
        TestTrue(TEXT("Inverted exact color black mask"), FMath::IsNearlyZero(Inverted.R));
        const FLinearColor Mismatch = PrismGPUReference::ColorDistanceMask(Blue, Red, Metric, .1f, .05f, false);
        TestTrue(TEXT("Blue outside narrow red tolerance"), FMath::IsNearlyZero(Mismatch.R));
    }
    const FLinearColor WideHSV = PrismGPUReference::ColorDistanceMask(Blue, Red, 2, .5f, 0.f, false);
    TestTrue(TEXT("HSV red-blue distance within 0.5 tolerance"), FMath::IsNearlyEqual(WideHSV.R, 1.f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism65WarpGold, "Prism.GPUValidation.Golden.VectorFieldWarpCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism65WarpGold::RunTest(const FString& Parameters)
{
    const FVector2f Size(16.f, 8.f), UV(.5f, .5f);
    const FVector2f Neutral = PrismGPUReference::VectorWarpUV(UV, FVector2f(.5f, .5f), Size, 4.f, false);
    const FVector2f Right = PrismGPUReference::VectorWarpUV(UV, FVector2f(1.f, .5f), Size, 4.f, false);
    const FVector2f Down = PrismGPUReference::VectorWarpUV(UV, FVector2f(.5f, 1.f), Size, 2.f, false);
    TestTrue(TEXT("Neutral warp unchanged"), Neutral.IsNearlyZero() == false && (Neutral - UV).IsNearlyZero());
    TestTrue(TEXT("Four pixel horizontal offset"), (Right - FVector2f(.75f, .5f)).IsNearlyZero());
    TestTrue(TEXT("Two pixel vertical offset"), (Down - FVector2f(.5f, .75f)).IsNearlyZero());
    const FVector2f Edge = PrismGPUReference::VectorWarpUV(FVector2f(.95f, .95f), FVector2f(1.f, 1.f), Size, 10.f, false);
    TestTrue(TEXT("Clamp to maximum texture edge"), (Edge - FVector2f(1.f, 1.f)).IsNearlyZero());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism65BlurGold, "Prism.GPUValidation.Golden.SlopeBlurIdentityCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism65BlurGold::RunTest(const FString& Parameters)
{
    const TArray<FLinearColor> Source = {
        FLinearColor(0.f, 0.f, 0.f, 1.f), FLinearColor(1.f, .25f, 0.f, .5f),
        FLinearColor(.5f, .75f, 1.f, 1.f), FLinearColor(.2f, .4f, .8f, .2f),
        FLinearColor(1.f, 1.f, 1.f, 0.f), FLinearColor(.1f, .2f, .3f, 1.f)};
    TArray<FLinearColor> Identity;
    for (const FLinearColor& C : Source) Identity.Add(PrismGPUReference::SlopeBlurIdentity(C));
    CompareFixture(*this, TEXT("Slope blur zero strength / flat height identity"), Source, Identity, 3, 2);
    return true;
}
#endif
