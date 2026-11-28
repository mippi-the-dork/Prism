#include "PrismGPUPixelValidation.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/TextureRenderTarget.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "RenderingThread.h"
#include "RHI.h"

FString FPrismPixelComparison::Describe(int32 Width) const
{
    if (!bValid) return TEXT("Invalid comparison: missing pixels or dimensions");
    const int32 X = FirstFailedPixel == INDEX_NONE ? -1 : FirstFailedPixel % Width;
    const int32 Y = FirstFailedPixel == INDEX_NONE ? -1 : FirstFailedPixel / Width;
    return FString::Printf(TEXT("pixels=%d failed=%d first=(%d,%d) maxError=%.8g rmse=%.8g"),
        PixelCount, FailedPixels, X, Y, MaxAbsoluteChannelError, RMSE());
}

FPrismPixelComparison FPrismGPUPixelValidation::Compare(const TArray<FLinearColor>& Expected,
    const TArray<FLinearColor>& Actual, int32 Width, int32 Height, float AbsoluteTolerance)
{
    FPrismPixelComparison Result;
    if (Width <= 0 || Height <= 0 || AbsoluteTolerance < 0.0f ||
        static_cast<int64>(Width) * Height != Expected.Num() || Expected.Num() != Actual.Num()) return Result;
    Result.bValid = true;
    Result.PixelCount = Expected.Num();
    for (int32 Index = 0; Index < Expected.Num(); ++Index)
    {
        const float E[4] = {Expected[Index].R, Expected[Index].G, Expected[Index].B, Expected[Index].A};
        const float A[4] = {Actual[Index].R, Actual[Index].G, Actual[Index].B, Actual[Index].A};
        bool bFailed = false;
        for (int32 Channel = 0; Channel < 4; ++Channel)
        {
            const float Delta = FMath::Abs(E[Channel] - A[Channel]);
            if (!FMath::IsFinite(Delta))
            {
                bFailed = true;
                Result.MaxAbsoluteChannelError = TNumericLimits<float>::Max();
                continue;
            }
            Result.MaxAbsoluteChannelError = FMath::Max(Result.MaxAbsoluteChannelError, Delta);
            Result.SumSquaredChannelError += static_cast<double>(Delta) * Delta;
            bFailed |= Delta > AbsoluteTolerance;
        }
        if (bFailed)
        {
            ++Result.FailedPixels;
            if (Result.FirstFailedPixel == INDEX_NONE) Result.FirstFailedPixel = Index;
        }
    }
    return Result;
}

bool FPrismGPUPixelValidation::RenderAndReadClear(UObject* WorldContextObject, int32 Width, int32 Height,
    const FLinearColor& ClearValue, TArray<FLinearColor>& OutPixels, FString& OutError)
{
    OutPixels.Reset();
    OutError.Reset();
    if (!FApp::CanEverRender() || !GIsRHIInitialized || !WorldContextObject ||
        Width <= 0 || Height <= 0 || Width > 4096 || Height > 4096)
    {
        OutError = TEXT("No RHI, no valid world, or invalid fixture dimensions");
        return false;
    }
    UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
    if (!Target) { OutError = TEXT("Render target allocation failed"); return false; }
    Target->AddToRoot();
    Target->InitCustomFormat(Width, Height, PF_FloatRGBA, true);
    Target->UpdateResourceImmediate(true);
    UKismetRenderingLibrary::ClearRenderTarget2D(WorldContextObject, Target, ClearValue);
    // ReadLinearColorPixels synchronizes with the render thread and obtains actual RHI pixels.
    FTextureRenderTargetResource* Resource = Target->GameThread_GetRenderTargetResource();
    const bool bRead = Resource && Resource->ReadLinearColorPixels(OutPixels);
    Target->RemoveFromRoot();
    if (!bRead || OutPixels.Num() != Width * Height)
    {
        OutError = FString::Printf(TEXT("GPU readback failed: received %d of %d pixels"), OutPixels.Num(), Width * Height);
        OutPixels.Reset();
        return false;
    }
    return true;
}
