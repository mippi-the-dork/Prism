#pragma once

#include "CoreMinimal.h"

/** Numeric comparison of *linear* pixels. Does not perform gamma conversion or compare screenshots. */
struct FPrismPixelComparison
{
    int32 PixelCount = 0;
    int32 FailedPixels = 0;
    int32 FirstFailedPixel = INDEX_NONE;
    float MaxAbsoluteChannelError = 0.0f;
    double SumSquaredChannelError = 0.0;
    bool bValid = false;

    double RMSE() const
    {
        return PixelCount > 0 ? FMath::Sqrt(SumSquaredChannelError / (4.0 * PixelCount)) : 0.0;
    }
    FString Describe(int32 Width) const;
};

class FPrismGPUPixelValidation
{
public:
    static FPrismPixelComparison Compare(const TArray<FLinearColor>& Expected,
        const TArray<FLinearColor>& Actual, int32 Width, int32 Height, float AbsoluteTolerance);

    /** Uses an actual GPU render target and synchronously reads its linear float pixels.
      * This checks the readback path, NOT the Prism shader or a TextureGraph evaluation.
      * Requires a render-capable editor, a valid world and a working RHI. */
    static bool RenderAndReadClear(class UObject* WorldContextObject, int32 Width, int32 Height,
        const FLinearColor& ClearValue, TArray<FLinearColor>& OutPixels, FString& OutError);
};
