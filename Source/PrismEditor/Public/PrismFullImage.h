#pragma once
#include "CoreMinimal.h"
#include "PrismImageAlgorithms.h"
#include "PrismMaskChannel.h"
#include "Data/TiledBlob.h"
#include "Model/Mix/MixUpdateCycle.h"

/** Full-image evaluation modes. They operate on global image coordinates, never independently per tile. */
enum class EPrismFullImageOp : uint8 { SignedDistance, UnsignedDistance, FloodFill };

struct FPrismFullImageSettings
{
    float Threshold = 0.5f;
    EPrismMaskChannel MaskChannel = EPrismMaskChannel::Luminance;
    bool bInvertMask = false;
    float DistanceRangePixels = 128.0f; // Signed: 0.5 +/- distance / (2 * range); unsigned: distance / range.
    bool bEightConnected = false;
    int32 Seed = 0;
    EPrismRegionChannel Channel = EPrismRegionChannel::RandomGrayscale;
};

/** Pure pixel processing used by BOTH the TextureGraph job and regression tests. */
class PRISMEDITOR_API FPrismFullImageProcessor
{
public:
    static bool IsSupportedImage(int32 Width, int32 Height, int32 ChannelCount);
    static bool Process(const TArray<FLinearColor>& Source, int32 Width, int32 Height,
        EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, TArray<FLinearColor>& Output);
};

/** Produces a single, complete TextureGraph image from an asynchronous CPU job. */
class PRISMEDITOR_API FPrismFullImageTransform
{
public:
    static TiledBlobPtr Create(MixUpdateCyclePtr Cycle, TiledBlobPtr Input,
        EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, int32 TargetId);
};
