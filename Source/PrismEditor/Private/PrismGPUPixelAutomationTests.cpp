#include "PrismGPUPixelValidation.h"
#include <limits>
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Editor.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism64ComparePixelFixtures,
    "Prism.GPUValidation.PixelComparisonContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism64ComparePixelFixtures::RunTest(const FString& Parameters)
{
    const TArray<FLinearColor> Gold = {
        FLinearColor(0.25f, 0.5f, 0.75f, 1.f), FLinearColor(0, 0, 0, 0),
        FLinearColor(1, 0, 0, 1), FLinearColor(0, 1, 0, 1)};
    TArray<FLinearColor> Actual = Gold;
    auto Good = FPrismGPUPixelValidation::Compare(Gold, Actual, 2, 2, 0.001f);
    TestTrue(TEXT("Equal linear image comparison valid"), Good.bValid);
    TestEqual(TEXT("Equal image zero errors"), Good.FailedPixels, 0);
    Actual[3].B = 0.125f;
    auto Bad = FPrismGPUPixelValidation::Compare(Gold, Actual, 2, 2, 0.001f);
    TestEqual(TEXT("One altered pixel identified"), Bad.FailedPixels, 1);
    TestEqual(TEXT("First failing pixel index"), Bad.FirstFailedPixel, 3);
    TestTrue(TEXT("Difference magnitude retained"), FMath::IsNearlyEqual(Bad.MaxAbsoluteChannelError, 0.125f));
    TestFalse(TEXT("Wrong dimensions rejected"), FPrismGPUPixelValidation::Compare(Gold, Actual, 3, 2, 0.001f).bValid);
    Actual[3].B = std::numeric_limits<float>::quiet_NaN();
    TestEqual(TEXT("NaN is never treated as passing"), FPrismGPUPixelValidation::Compare(Gold, Actual, 2, 2, 0.001f).FailedPixels, 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism64GPUClearReadback,
    "Prism.GPUValidation.RHIReadbackSmoke", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism64GPUClearReadback::RunTest(const FString& Parameters)
{
    if (!FApp::CanEverRender() || !GIsRHIInitialized)
    {
        AddWarning(TEXT("GPU READBACK NOT EXECUTED: this environment has no rendering RHI. This is not GPU validation."));
        return true;
    }
    UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World) { AddError(TEXT("GPU readback test requires an editor world")); return false; }
    const FLinearColor Clear(0.25f, 0.5f, 0.75f, 1.f);
    TArray<FLinearColor> Pixels;
    FString Error;
    if (!FPrismGPUPixelValidation::RenderAndReadClear(World, 7, 5, Clear, Pixels, Error))
    {
        AddError(Error);
        return false;
    }
    TArray<FLinearColor> Expected;
    Expected.Init(Clear, 35);
    const FPrismPixelComparison Comparison = FPrismGPUPixelValidation::Compare(Expected, Pixels, 7, 5, 0.003f);
    TestTrue(TEXT("Readback fixture dimensions valid"), Comparison.bValid);
    TestEqual(FString::Printf(TEXT("Linear PF_FloatRGBA clear/readback: %s"), *Comparison.Describe(7)), Comparison.FailedPixels, 0);
    return true;
}
#endif
