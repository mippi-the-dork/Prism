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
    int32 MinimumRegionPixels = 1;
    EPrismRegionChannel Channel = EPrismRegionChannel::RandomGrayscale;
};

/** Pure pixel processing used by BOTH the TextureGraph job and regression tests. */
class PRISMEDITOR_API FPrismFullImageProcessor
{
public:
    static bool MayCacheResult(bool bPublishedValidImage, bool bDiscardedEvaluation);
    static bool IsSupportedImage(int32 Width, int32 Height, int32 ChannelCount);
    /** Deterministic global-pixel bounds for a single spatial output tile. */
    static FIntPoint TileInterval(int32 TileIndex, int32 TileCount, int32 ImageExtent);
    /** Stable content-and-position identity for tile buffers. Identical pixels at
     * different tile locations must not share a TextureGraph device-buffer hash. */
    static uint64 TileIdentityHash(const uint8* Bytes, uint64 ByteCount,
        int32 Row, int32 Col, int32 TileWidth, int32 TileHeight);
    /** Copies an exact rectangle of a globally evaluated image into a row-major tile.
     * Used by the real publishing path and independent regression fixtures. */
    static bool ExtractTilePixels(const TArray<FLinearColor>& Source, int32 Width, int32 Height,
        int32 Row, int32 Col, int32 NumRows, int32 NumCols, TArray<FLinearColor>& Tile);
    /** Packs a tile directly into a caller-owned RGBA float byte buffer. This is
     * the production upload layout, avoiding an intermediate per-tile TArray. */
    static bool PackTileBytes(const TArray<FLinearColor>& Source, int32 Width, int32 Height,
        int32 Row, int32 Col, int32 NumRows, int32 NumCols,
        uint8* Destination, uint64 DestinationByteCount);
    /** Stitch a grid of tiles back to full-image coordinates, rejecting gaps/malformed tiles. */
    static bool AssembleTilePixels(const TArray<TArray<FLinearColor>>& Tiles,
        int32 Width, int32 Height, int32 NumRows, int32 NumCols, TArray<FLinearColor>& Output);
    /** Build the actual production upload blob in device memory. Used by the
     * rendering path and by structural automation coverage of live tile buffers. */
    static TiledBlobPtr CreateTiledCPUImage(const TArray<FLinearColor>& Pixels,
        int32 Width, int32 Height, int32 NumRows, int32 NumCols);
    /** Number of uncompressed bytes uploaded by the current RGBA-float tile path. */
    static uint64 UncompressedOutputBytes(int32 Width, int32 Height);
    static bool Process(const TArray<FLinearColor>& Source, int32 Width, int32 Height,
        EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, TArray<FLinearColor>& Output);
};

/** Computes globally, then exposes correctly partitioned tiles for TextureGraph output. */
class PRISMEDITOR_API FPrismFullImageTransform
{
public:
    static TiledBlobPtr Create(MixUpdateCyclePtr Cycle, TiledBlobPtr Input,
        EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, int32 TargetId);
};
