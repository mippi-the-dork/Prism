#include "PrismFullImage.h"
#include "TextureGraphEngine.h"
#include "Data/Blobber.h"
#include "Data/RawBuffer.h"
#include "Device/DeviceManager.h"
#include "Device/Mem/Device_Mem.h"
#include "Device/FX/Device_FX.h"
#include "Job/Job.h"
#include "Transform/BlobTransform.h"
#include "Job/JobArgs.h"
#include "Job/JobBatch.h"
#include "Transform/Utility/T_CombineTiledBlob.h"
#include "Model/Mix/MixInterface.h"
#include "Helper/DataUtil.h"
#include "Helper/Promise.h"
#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogPrismFullImage, Log, All);

// TextureGraph may start Prism's game-thread completion while processing a
// rendering-command flush. Kicking off all 64 FX uploads immediately in that
// nested context generates one recursive FlushRenderingCommands warning per
// uploaded tile. Defer the *start* of the intact serial chain to the next core
// ticker tick. Allow A/B testing against the previous scheduling behavior.
static TAutoConsoleVariable<int32> CVarPrismDeferFXUpload(
    TEXT("prism.FullImage.DeferFXUpload"), 1,
    TEXT("1: start full-image FX uploads on the next editor tick (default). 0: Alpha 41 immediate kickoff."),
    ECVF_Default);


bool FPrismFullImageProcessor::MayCacheResult(bool bPublishedValidImage, bool bDiscardedEvaluation)
{
    return bPublishedValidImage && !bDiscardedEvaluation;
}

bool FPrismFullImageProcessor::IsSupportedImage(int32 Width, int32 Height, int32 ChannelCount)
{
    constexpr int64 MaxPixels = 4096ll * 4096ll;
    return Width > 0 && Height > 0 && ChannelCount >= 1 && ChannelCount <= 4 &&
        int64(Width) * int64(Height) <= MaxPixels;
}

FIntPoint FPrismFullImageProcessor::TileInterval(int32 TileIndex, int32 TileCount, int32 ImageExtent)
{
    if (TileCount <= 0 || ImageExtent <= 0 || TileIndex < 0 || TileIndex >= TileCount)
        return FIntPoint::ZeroValue;
    return FIntPoint(int64(TileIndex) * ImageExtent / TileCount,
        int64(TileIndex + 1) * ImageExtent / TileCount);
}

uint64 FPrismFullImageProcessor::TileIdentityHash(const uint8* Bytes, uint64 ByteCount,
    int32 Row, int32 Col, int32 TileWidth, int32 TileHeight)
{
    if (!Bytes || ByteCount == 0 || Row < 0 || Col < 0 || TileWidth <= 0 || TileHeight <= 0)
        return 0;
    // Content-only hashes alias uniform tiles across the FX device registry.
    // Hashing both contents and coordinates preserves deterministic reuse within
    // each spatial tile while giving equally colored tiles separate identities.
    const HashType PixelHash = DataUtil::Hash(Bytes, size_t(ByteCount));
    return DataUtil::Hash(HashTypeVec{
        PixelHash, HashType(uint32(Row)), HashType(uint32(Col)),
        HashType(uint32(TileWidth)), HashType(uint32(TileHeight)), HashType(37)});
}

uint64 FPrismFullImageProcessor::UncompressedOutputBytes(int32 Width, int32 Height)
{
    return IsSupportedImage(Width, Height, 4)
        ? uint64(Width) * uint64(Height) * sizeof(FLinearColor) : 0;
}

bool FPrismFullImageProcessor::ExtractTilePixels(const TArray<FLinearColor>& Source,
    int32 Width, int32 Height, int32 Row, int32 Col, int32 NumRows, int32 NumCols,
    TArray<FLinearColor>& Tile)
{
    Tile.Reset();
    if (!IsSupportedImage(Width, Height, 4) || Source.Num() != int64(Width) * Height ||
        NumRows <= 0 || NumCols <= 0 || NumRows > Height || NumCols > Width ||
        Row < 0 || Col < 0 || Row >= NumRows || Col >= NumCols)
        return false;
    const FIntPoint Y = TileInterval(Row, NumRows, Height);
    const FIntPoint X = TileInterval(Col, NumCols, Width);
    const int32 TileWidth = X.Y - X.X;
    const int32 TileHeight = Y.Y - Y.X;
    if (TileWidth <= 0 || TileHeight <= 0) return false;
    Tile.SetNumUninitialized(TileWidth * TileHeight);
    for (int32 LocalY = 0; LocalY < TileHeight; ++LocalY)
        FMemory::Memcpy(Tile.GetData() + LocalY * TileWidth,
            Source.GetData() + (Y.X + LocalY) * Width + X.X,
            size_t(TileWidth) * sizeof(FLinearColor));
    return true;
}

bool FPrismFullImageProcessor::PackTileBytes(const TArray<FLinearColor>& Source,
    int32 Width, int32 Height, int32 Row, int32 Col, int32 NumRows, int32 NumCols,
    uint8* Destination, uint64 DestinationByteCount)
{
    if (!Destination || !IsSupportedImage(Width, Height, 4) ||
        Source.Num() != int64(Width) * Height || NumRows <= 0 || NumCols <= 0 ||
        NumRows > Height || NumCols > Width || Row < 0 || Col < 0 ||
        Row >= NumRows || Col >= NumCols)
        return false;
    const FIntPoint Y = TileInterval(Row, NumRows, Height);
    const FIntPoint X = TileInterval(Col, NumCols, Width);
    const int32 TileWidth = X.Y - X.X;
    const int32 TileHeight = Y.Y - Y.X;
    const uint64 Required = uint64(TileWidth) * uint64(TileHeight) * sizeof(FLinearColor);
    if (TileWidth <= 0 || TileHeight <= 0 || DestinationByteCount != Required)
        return false;
    for (int32 LocalY = 0; LocalY < TileHeight; ++LocalY)
        FMemory::Memcpy(Destination + uint64(LocalY) * TileWidth * sizeof(FLinearColor),
            Source.GetData() + (Y.X + LocalY) * Width + X.X,
            size_t(TileWidth) * sizeof(FLinearColor));
    return true;
}

bool FPrismFullImageProcessor::AssembleTilePixels(const TArray<TArray<FLinearColor>>& Tiles,
    int32 Width, int32 Height, int32 NumRows, int32 NumCols, TArray<FLinearColor>& Output)
{
    Output.Reset();
    if (!IsSupportedImage(Width, Height, 4) || NumRows <= 0 || NumCols <= 0 ||
        NumRows > Height || NumCols > Width || int64(NumRows) * NumCols != Tiles.Num())
        return false;
    // Validate every tile before allocating an output. Invalid partial data must
    // never look like a successful fully reconstructed image.
    for (int32 Row = 0; Row < NumRows; ++Row)
    {
        const FIntPoint Y = TileInterval(Row, NumRows, Height);
        for (int32 Col = 0; Col < NumCols; ++Col)
        {
            const FIntPoint X = TileInterval(Col, NumCols, Width);
            if (Tiles[Row * NumCols + Col].Num() != (X.Y - X.X) * (Y.Y - Y.X))
                return false;
        }
    }
    Output.SetNumUninitialized(Width * Height);
    for (int32 Row = 0; Row < NumRows; ++Row)
    {
        const FIntPoint Y = TileInterval(Row, NumRows, Height);
        for (int32 Col = 0; Col < NumCols; ++Col)
        {
            const FIntPoint X = TileInterval(Col, NumCols, Width);
            const int32 TileWidth = X.Y - X.X;
            const TArray<FLinearColor>& Tile = Tiles[Row * NumCols + Col];
            for (int32 LocalY = 0; LocalY < Y.Y - Y.X; ++LocalY)
                FMemory::Memcpy(Output.GetData() + (Y.X + LocalY) * Width + X.X,
                    Tile.GetData() + LocalY * TileWidth,
                    size_t(TileWidth) * sizeof(FLinearColor));
        }
    }
    return true;
}

bool FPrismFullImageProcessor::Process(const TArray<FLinearColor>& Source, int32 Width, int32 Height,
    EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, TArray<FLinearColor>& Output)
{
    Output.Reset();
    if (!IsSupportedImage(Width, Height, 4) || int64(Width) * Height != Source.Num()) return false;
    TArray<uint8> Mask;
    Mask.SetNumUninitialized(Source.Num());
    for (int32 Index = 0; Index < Source.Num(); ++Index)
    {
        const FLinearColor& C = Source[Index];
        float MaskValue = 0.0f;
        switch (Settings.MaskChannel)
        {
        case EPrismMaskChannel::Red: MaskValue = C.R; break;
        case EPrismMaskChannel::Green: MaskValue = C.G; break;
        case EPrismMaskChannel::Blue: MaskValue = C.B; break;
        case EPrismMaskChannel::Alpha: MaskValue = C.A; break;
        default: MaskValue = C.R * 0.2126f + C.G * 0.7152f + C.B * 0.0722f; break;
        }
        const bool bForeground = FMath::IsFinite(MaskValue) && MaskValue >= Settings.Threshold;
        Mask[Index] = (bForeground != Settings.bInvertMask) ? 1 : 0;
    }
    TArray<float> Values;
    if (Op == EPrismFullImageOp::FloodFill)
    {
        int32 RegionCount = 0;
        if (Settings.Channel == EPrismRegionChannel::RandomColor)
        {
            if (!FPrismRegionData::GenerateColorFromMask(Mask, Width, Height, Settings.bEightConnected,
                Settings.Channel, Settings.Seed, Output, RegionCount, Settings.MinimumRegionPixels)) return false;
            return true;
        }
        if (!FPrismRegionData::GenerateFromMask(Mask, Width, Height, Settings.bEightConnected,
            Settings.Channel, Settings.Seed, Values, RegionCount, Settings.MinimumRegionPixels)) return false;
    }
    else
    {
        if (!FPrismImageAlgorithms::SignedEuclideanDistance(Mask, Width, Height, Values)) return false;
        const float Range = FMath::Clamp(Settings.DistanceRangePixels, 1.0f, 8192.0f);
        for (float& Value : Values)
        {
            // Adjustable visual range avoids losing a useful SDF in a tiny band near gray
            // when the image is large. The exact CPU distances remain unchanged.
            Value = (Op == EPrismFullImageOp::SignedDistance)
                ? FMath::Clamp(0.5f + Value / (2.0f * Range), 0.0f, 1.0f)
                : FMath::Clamp(FMath::Abs(Value) / Range, 0.0f, 1.0f);
        }
    }
    Output.SetNumUninitialized(Values.Num());
    for (int32 Index = 0; Index < Values.Num(); ++Index)
    {
        const float V = Values[Index];
        Output[Index] = FLinearColor(V, V, V, 1.0f);
    }
    return true;
}

/**
 * TextureGraph's native OutputCopy renders separately into each mix tile when the
 * output descriptor differs. A 1x1 full-image source is sampled at local UVs for
 * every destination tile, which repeats the whole image (8x8 on default mixes).
 * Split the globally processed pixels into spatially correct tiles BEFORE
 * publishing the promise. No distance calculation is performed per tile.
 */
TiledBlobPtr FPrismFullImageProcessor::CreateTiledCPUImage(const TArray<FLinearColor>& Pixels,
    int32 Width, int32 Height, int32 NumRows, int32 NumCols)
{
    if (Width <= 0 || Height <= 0 || NumRows <= 0 || NumCols <= 0 ||
        NumRows > Height || NumCols > Width || int64(Width) * Height != Pixels.Num())
        return nullptr;

    BlobPtrTiles Tiles(NumRows, NumCols);
    for (int32 Row = 0; Row < NumRows; ++Row)
    {
        const FIntPoint YRange = FPrismFullImageProcessor::TileInterval(Row, NumRows, Height);
        const int32 Y0 = YRange.X, Y1 = YRange.Y;
        for (int32 Col = 0; Col < NumCols; ++Col)
        {
            const FIntPoint XRange = FPrismFullImageProcessor::TileInterval(Col, NumCols, Width);
            const int32 X0 = XRange.X, X1 = XRange.Y;
            const int32 TileWidth = X1 - X0;
            const int32 TileHeight = Y1 - Y0;
            // One allocation and one row-wise copy directly into RawBuffer's
            // owned storage. Alpha 39 made a temporary TArray and then copied
            // that entire tile a second time into the upload buffer.
            const size_t ByteCount = size_t(TileWidth) * TileHeight * sizeof(FLinearColor);
            uint8* Bytes = new uint8[ByteCount];
            if (!FPrismFullImageProcessor::PackTileBytes(Pixels, Width, Height,
                Row, Col, NumRows, NumCols, Bytes, ByteCount))
            {
                delete[] Bytes;
                return nullptr;
            }
            BufferDescriptor TileDesc(TileWidth, TileHeight, 4, BufferFormat::Float);
            TileDesc.Name = TEXT("Prism_FullImage_Tile");
            const uint64 TileHash = FPrismFullImageProcessor::TileIdentityHash(
                Bytes, uint64(ByteCount), Row, Col, TileWidth, TileHeight);
            RawBufferPtr Raw = std::make_shared<RawBuffer>(Bytes, ByteCount, TileDesc,
                std::make_shared<CHash>(TileHash, true));
            DeviceBufferRef MemBuffer = Device_Mem::Get()->Create(Raw);
            if (!MemBuffer || !MemBuffer->IsValid())
            {
                UE_LOG(LogPrismFullImage, Error,
                    TEXT("Stage=TileCPUCreationFailed Tile=(%d,%d) Size=%dx%d BufferPresent=%d"),
                    Row, Col, TileWidth, TileHeight, MemBuffer ? 1 : 0);
                return nullptr;
            }
            Tiles[Row][Col] = std::make_shared<Blob>(MemBuffer);
        }
    }
    BufferDescriptor FullDesc(Width, Height, 4, BufferFormat::Float);
    FullDesc.Name = TEXT("Prism_FullImage_TiledOutput");
    return TiledBlob::InitFromTiles(FullDesc, Tiles);
}

/** Follows TextureGraph's Job_LoadStaticImageResource asynchronous-promise pattern.
 * The input is combined into one image BEFORE reading its pixels; this avoids tile-boundary artifacts.
 * The temporary output is private to this evaluation, then transferred to FX before publication.
 */
class FPrismFullImageJob final : public Job
{
    TiledBlobPtr Source;
    EPrismFullImageOp Op;
    FPrismFullImageSettings Settings;
    int32 NumOutputRows = 1;
    int32 NumOutputCols = 1;
    bool bPublishedValidImage = false;

    // TiledBlob_Promise::CopyResolveLateBound invokes NotifyCallbacks(), which
    // explicitly requires the game thread in UE 5.8. Never publish from a GPU
    // readback continuation on an arbitrary worker thread.
    AsyncInt PublishOnGameThread(RawBufferPtr Readback, bool bReadbackSucceeded)
    {
        // Keep the native job alive for every continuation, including callbacks which
        // execute after EndNative() notifies JobBatch::OnJobDone(). That notification
        // can release the batch's last owning reference during downstream evaluation.
        // Capturing only `this` in those callbacks risks use-after-free.
        const JobPtr JobLifetime = RunInfo.ThisJob.lock();
        checkf(JobLifetime.get() == this, TEXT("Prism full-image task must be owned by its active TextureGraph batch"));
        return cti::make_continuable<int32>(
            [this, JobLifetime, Readback = MoveTemp(Readback), bReadbackSucceeded](auto&& Completion) mutable
            {
                AsyncTask(ENamedThreads::GameThread,
                    [this, JobLifetime, Readback = MoveTemp(Readback), bReadbackSucceeded,
                     Completion = std::forward<decltype(Completion)>(Completion)]() mutable
                    {
                        check(IsInGameThread());
                        // TextureGraphEditor previews expect an FX-backed blob that already
                        // owns a UTexture. Never resolve Result to a Device_Mem blob: the
                        // preview's FNodeViewer::GetTextureFromBuffer asserts on its TexPtr.
                        // Both success and fallback finish via the same job-finalization path.
                        auto Finish = [this, JobLifetime, Completion = MoveTemp(Completion)](
                            BlobRef ReadyBlob, bool bSuccess) mutable
                        {
                            check(IsInGameThread());
                            bPublishedValidImage = bSuccess && ReadyBlob.get() != nullptr;
                            UE_LOG(LogPrismFullImage, Verbose,
                                TEXT("Stage=ResultOwnership JobId=%lld Source=%p Image=%p Promise=%p Discarded=%d PublishedImage=%d"),
                                GetJobId(), Source.get(), ReadyBlob.get().get(), Result.get().get(),
                                IsDiscard() ? 1 : 0, bPublishedValidImage ? 1 : 0);
                            if (Result && ReadyBlob.get() && !Result->IsFinalised())
                            {
                                Result->CopyResolveLateBound(ReadyBlob.get());
                                UE_LOG(LogPrismFullImage, Verbose,
                                    TEXT("Stage=PublishedToTextureGraph FXReady=%d"), bSuccess ? 1 : 0);
                            }
                            else if (Result && !Result->IsFinalised())
                            {
                                UE_LOG(LogPrismFullImage, Error,
                                    TEXT("Stage=MissingFXResult; resolving fallback"));
                                Result->CopyResolveLateBound(TextureHelper::GetBlack());
                                bSuccess = false;
                            }
                            UE_LOG(LogPrismFullImage, Verbose,
                                TEXT("Stage=FinalizingJob JobId=%lld"), GetJobId());
                            EndNative().then(
                                [this, JobLifetime, bSuccess, Completion = MoveTemp(Completion)](JobResultPtr) mutable
                                {
                                    UE_LOG(LogPrismFullImage, Verbose,
                                        TEXT("Stage=JobComplete Success=%d"), bSuccess ? 1 : 0);
                                    SetPromise(bSuccess ? 0 : -1);
                                    Completion.set_value(bSuccess ? 0 : -1);
                                });
                        };

                        if (Result && bReadbackSucceeded && Readback && Readback->GetData())
                        {
                            const BufferDescriptor& Desc = Readback->GetDescriptor();
                            UE_LOG(LogPrismFullImage, Verbose,
                                TEXT("Stage=ReadbackComplete Size=%ux%u Channels=%u Format=%d"),
                                Desc.Width, Desc.Height, Desc.ItemsPerPoint, int32(Desc.Format));
                            const uint64 PixelCount = uint64(Desc.Width) * uint64(Desc.Height);
                            if (FPrismFullImageProcessor::IsSupportedImage(
                                Desc.Width, Desc.Height, Desc.ItemsPerPoint))
                            {
                                const double CPUStartTime = FPlatformTime::Seconds();
                                TArray<FLinearColor> Pixels;
                                Readback->GetAsLinearColor(Pixels);
                                TArray<FLinearColor> Processed;
                                if (Pixels.Num() == int32(PixelCount) &&
                                    FPrismFullImageProcessor::Process(Pixels, Desc.Width, Desc.Height,
                                        Op, Settings, Processed) && Processed.Num() == Pixels.Num())
                                {
                                    // Full-image min/max sampling was added only for the
                                    // Alpha 45-56 investigation. Avoid two additional O(N)
                                    // scans during ordinary interactive editing.
                                    if (UE_LOG_ACTIVE(LogPrismFullImage, Verbose))
                                    {
                                        float MinInput = TNumericLimits<float>::Max();
                                        float MaxInput = TNumericLimits<float>::Lowest();
                                        for (const FLinearColor& C : Pixels)
                                        {
                                            const float Luma = C.R * 0.2126f + C.G * 0.7152f + C.B * 0.0722f;
                                            MinInput = FMath::Min(MinInput, Luma);
                                            MaxInput = FMath::Max(MaxInput, Luma);
                                        }
                                        float MinOutput = TNumericLimits<float>::Max();
                                        float MaxOutput = TNumericLimits<float>::Lowest();
                                        for (const FLinearColor& C : Processed)
                                        {
                                            MinOutput = FMath::Min(MinOutput, C.R);
                                            MaxOutput = FMath::Max(MaxOutput, C.R);
                                        }
                                        UE_LOG(LogPrismFullImage, Verbose,
                                            TEXT("Stage=CPUProcessed Pixels=%d InputLuma=[%.4f,%.4f] Output=[%.4f,%.4f] Threshold=%.4f RangePx=%.1f MaskChannel=%d Invert=%d"),
                                            Processed.Num(), MinInput, MaxInput, MinOutput, MaxOutput,
                                            Settings.Threshold, Settings.DistanceRangePixels,
                                            int32(Settings.MaskChannel), Settings.bInvertMask ? 1 : 0);
                                    }
                                    const double CPUMilliseconds = 1000.0 * (FPlatformTime::Seconds() - CPUStartTime);
                                    // OutputCopy is tiled in UE 5.8. Publishing a single full-image
                                    // blob causes every native output tile to repeat that image.
                                    // Create spatially correct tiles from the already-global field.
                                    const double TileStartTime = FPlatformTime::Seconds();
                                    TiledBlobPtr CPUImage = FPrismFullImageProcessor::CreateTiledCPUImage(Processed,
                                        Desc.Width, Desc.Height, NumOutputRows, NumOutputCols);
                                    const double TileMilliseconds = 1000.0 * (FPlatformTime::Seconds() - TileStartTime);
                                    if (CPUImage)
                                    {
                                        UE_LOG(LogPrismFullImage, Verbose,
                                            TEXT("Stage=TileCPUReady Tiles=%dx%d Width=%u Height=%u Valid=%d"),
                                            int32(CPUImage->Rows()), int32(CPUImage->Cols()),
                                            CPUImage->GetWidth(), CPUImage->GetHeight(),
                                            CPUImage->IsValid() ? 1 : 0);
                                        const uint64 UploadBytes = FPrismFullImageProcessor::UncompressedOutputBytes(Desc.Width, Desc.Height);
                                        const double QueueStartTime = FPlatformTime::Seconds();
                                        const bool bDeferredUpload = CVarPrismDeferFXUpload.GetValueOnGameThread() != 0;
                                        UE_LOG(LogPrismFullImage, Verbose,
                                            TEXT("Stage=Performance JobId=%lld Size=%ux%u CPUms=%.3f TilePackms=%.3f UploadCount=%d UploadMiB=%.2f Mode=SerialDirectPack DeferredKickoff=%d"),
                                            GetJobId(), Desc.Width, Desc.Height, CPUMilliseconds, TileMilliseconds, NumOutputRows * NumOutputCols,
                                            double(UploadBytes) / (1024.0 * 1024.0), bDeferredUpload ? 1 : 0);
                                        UE_LOG(LogPrismFullImage, Verbose,
                                            TEXT("Stage=FXTransferRequested Tiles=%dx%d"),
                                            NumOutputRows, NumOutputCols);
                                        // This closure retains both the tile memory and the
                                        // owning job via Finish while waiting for the next tick.
                                        // Only the kickoff is deferred. All 64 transfers still
                                        // execute serially and publication remains game-thread only.
                                        auto StartUploads = [CPUImage, QueueStartTime, Finish = MoveTemp(Finish)]() mutable
                                        {
                                            check(IsInGameThread());
                                            const double UploadStartTime = FPlatformTime::Seconds();
                                            UE_LOG(LogPrismFullImage, Verbose,
                                                TEXT("Stage=FXTransferStarted QueueWaitMs=%.3f"),
                                                1000.0 * (UploadStartTime - QueueStartTime));
                                            // TextureGraph's TiledBlob::TransferTo fires every tile
                                            // transfer simultaneously. Each Device_FX upload may flush
                                            // rendering commands; overlapping uploads caused one recursive
                                            // FlushRenderingCommands warning per tile. Preserve the proven
                                            // 8x8 output contract, but serialize FX uploads to avoid nested
                                            // flushes (without touching Unreal Engine source).
                                            AsyncDeviceBufferRef Uploads = cti::make_ready_continuable(DeviceBufferRef());
                                            for (int32 Row = 0; Row < CPUImage->Rows(); ++Row)
                                            {
                                                for (int32 Col = 0; Col < CPUImage->Cols(); ++Col)
                                                {
                                                    const BlobPtr Tile = CPUImage->GetTile(Row, Col);
                                                    Uploads = MoveTemp(Uploads).then([](DeviceBufferRef)
                                                    {
                                                        return PromiseUtil::OnGameThread();
                                                    }).then([Tile](int32) -> AsyncDeviceBufferRef
                                                    {
                                                        check(IsInGameThread());
                                                        return Tile->TransferTo(Device_FX::Get());
                                                    });
                                                }
                                            }
                                            MoveTemp(Uploads).then(
                                                [CPUImage, UploadStartTime, Finish = MoveTemp(Finish)](DeviceBufferRef) mutable
                                                {
                                                    AsyncTask(ENamedThreads::GameThread,
                                                        [CPUImage, UploadStartTime, Finish = MoveTemp(Finish)]() mutable
                                                        {
                                                            bool bFXReady = CPUImage->Rows() > 0 && CPUImage->Cols() > 0;
                                                            for (int32 Row = 0; Row < CPUImage->Rows() && bFXReady; ++Row)
                                                            {
                                                                for (int32 Col = 0; Col < CPUImage->Cols(); ++Col)
                                                                {
                                                                    BlobPtr Tile = CPUImage->GetTile(Row, Col);
                                                                    if (!Tile)
                                                                    {
                                                                        UE_LOG(LogPrismFullImage, Error,
                                                                            TEXT("Stage=TileValidationFailed Tile=(%d,%d) Reason=MissingBlob"), Row, Col);
                                                                        bFXReady = false;
                                                                        break;
                                                                    }
                                                                    DeviceBufferRef Buffer = Tile->GetBufferRef();
                                                                    if (!Buffer)
                                                                    {
                                                                        UE_LOG(LogPrismFullImage, Error,
                                                                            TEXT("Stage=TileValidationFailed Tile=(%d,%d) Reason=MissingBuffer"), Row, Col);
                                                                        bFXReady = false;
                                                                        break;
                                                                    }
                                                                    if (!Buffer->IsValid())
                                                                    {
                                                                        UE_LOG(LogPrismFullImage, Error,
                                                                            TEXT("Stage=TileValidationFailed Tile=(%d,%d) Reason=InvalidBuffer"), Row, Col);
                                                                        bFXReady = false;
                                                                        break;
                                                                    }
                                                                    if (Buffer->GetOwnerDevice() != Device_FX::Get())
                                                                    {
                                                                        UE_LOG(LogPrismFullImage, Error,
                                                                            TEXT("Stage=TileValidationFailed Tile=(%d,%d) Reason=WrongDevice"), Row, Col);
                                                                        bFXReady = false;
                                                                        break;
                                                                    }
                                                                    if (!static_cast<DeviceBuffer_FX*>(Buffer.get())->GetTexture())
                                                                    {
                                                                        UE_LOG(LogPrismFullImage, Error,
                                                                            TEXT("Stage=TileValidationFailed Tile=(%d,%d) Reason=MissingTexture"), Row, Col);
                                                                        bFXReady = false;
                                                                        break;
                                                                    }
                                                                }
                                                            }
                                                            UE_LOG(LogPrismFullImage, Verbose,
                                                                TEXT("Stage=FXTransferComplete Success=%d Tiles=%dx%d UploadWallMs=%.3f"),
                                                                bFXReady ? 1 : 0, CPUImage->Rows(), CPUImage->Cols(),
                                                                1000.0 * (FPlatformTime::Seconds() - UploadStartTime));
                                                            Finish(bFXReady ? BlobRef(std::static_pointer_cast<Blob>(CPUImage)) : BlobRef(), bFXReady);
                                                        });
                                                });
                                        };
                                        if (bDeferredUpload)
                                        {
                                            // StartUploads captures a move-only TextureGraph promise.
                                            // Keep that closure in a shared allocation rather than
                                            // storing it in copy-requiring TFunction. The ticker
                                            // delegate captures only a copyable shared reference.
                                            auto Pending = MakeShared<decltype(StartUploads), ESPMode::ThreadSafe>(
                                                MoveTemp(StartUploads));
                                            FTSTicker::GetCoreTicker().AddTicker(
                                                FTickerDelegate::CreateLambda([Pending](float) mutable
                                                {
                                                    (*Pending)();
                                                    return false;
                                                }));
                                        }
                                        else
                                        {
                                            StartUploads();
                                        }
                                        return;
                                    }
                                    UE_LOG(LogPrismFullImage, Error,
                                        TEXT("Stage=TileCPUImageFailed Size=%ux%u Tiles=%dx%d"),
                                        Desc.Width, Desc.Height, NumOutputRows, NumOutputCols);
                                }
                                else
                                {
                                    UE_LOG(LogPrismFullImage, Error,
                                        TEXT("Stage=ImageProcessingFailed ReadbackPixels=%d ExpectedPixels=%llu"),
                                        Pixels.Num(), PixelCount);
                                }
                            }
                            else
                            {
                                UE_LOG(LogPrismFullImage, Error,
                                    TEXT("Invalid or excessive input dimensions: %ux%u"), Desc.Width, Desc.Height);
                            }
                        }
                        UE_LOG(LogPrismFullImage, Error,
                            TEXT("Stage=Failed; resolving output to fallback"));
                        Finish(BlobRef(), false);
                    });
            });
    }

public:
    FPrismFullImageJob(UMixInterface* Mix, int32 TargetId, TiledBlobPtr InSource,
        EPrismFullImageOp InOp, const FPrismFullImageSettings& InSettings,
        int32 InRows, int32 InCols)
        : Job(Mix, TargetId,
            std::make_shared<Null_Transform>(Device_Mem::Get(), TEXT("Prism_FullImage"), true, false))
        , Source(MoveTemp(InSource)), Op(InOp), Settings(InSettings)
        , NumOutputRows(InRows), NumOutputCols(InCols)
    {
        Name = TEXT("Prism_FullImage");
        SetTiled(false);
    }

    // TextureGraph's ordinary Job dependency waits for execution, not its
    // separate T_FinaliseBlob job. Link the prepare stage to that finaliser.
    // JobBatch generates dependency lists in priority order before queuing
    // any tasks; AddPrev in Create elevates the upstream producer first.
    virtual void GetDependencies(JobPtrVec& Prior, JobPtrVec& After, JobRunInfo InRunInfo) override
    {
        Job::GetDependencies(Prior, After, InRunInfo);
        if (!Source || Source->IsFinalised() || Prior.empty())
            return;

        const JobPtr Producer = Source->Job().lock();
        if (Producer && !Producer->GeneratedAfterJobs().empty())
        {
            for (const JobPtr& Prepare : Prior)
            {
                for (const JobPtr& Finaliser : Producer->GeneratedAfterJobs())
                {
                    if (Prepare && Finaliser && !Finaliser->IsDone())
                        Prepare->AddPrev(std::static_pointer_cast<DeviceNativeTask>(Finaliser));
                }
            }
            UE_LOG(LogPrismFullImage, Verbose,
                TEXT("Stage=UpstreamFinaliserDependency Producer=%s Finalisers=%d"),
                *Producer->GetName(), int32(Producer->GeneratedAfterJobs().size()));
        }
        else
        {
            UE_LOG(LogPrismFullImage, Warning,
                TEXT("Stage=UpstreamFinaliserUnavailable Producer=%s"),
                Producer ? *Producer->GetName() : TEXT("None"));
        }
    }

    // A failed evaluation is not a valid cached image. In particular, do not
    // associate the 1x1 fallback with the successful full-image job hash.
    virtual void AddResultToBlobber() override
    {
        if (FPrismFullImageProcessor::MayCacheResult(bPublishedValidImage, IsDiscard()))
            Job::AddResultToBlobber();
    }

protected:
    virtual AsyncPrepareResult PrepareTargets(JobBatch* Batch) override
    {
        return cti::make_ready_continuable(0);
    }
    virtual AsyncPrepareResult PrepareResources(JobBatch* Batch) override
    {
        return cti::make_ready_continuable(0);
    }
    virtual AsyncInt BindArgs_All(JobRunInfo Info) override
    {
        return cti::make_ready_continuable(0);
    }
    virtual AsyncInt UnbindArgs_All(JobRunInfo Info) override
    {
        return cti::make_ready_continuable(0);
    }
    virtual bool CanHandleTiles() const override { return false; }
    virtual bool IsAsync() const override { return true; }
    virtual cti::continuable<int32> ExecAsync(ENamedThreads::Type ExecThread,
        ENamedThreads::Type ReturnThread) override
    {
        const JobPtr JobLifetime = RunInfo.ThisJob.lock();
        checkf(JobLifetime.get() == this, TEXT("Prism full-image job lost its TextureGraph batch ownership"));
        UE_LOG(LogPrismFullImage, Verbose,
            TEXT("Stage=JobStarted JobId=%lld Source=%p SourceFinal=%d SourceSize=%ux%u"),
            GetJobId(), Source.get(), Source && Source->IsFinalised() ? 1 : 0,
            Source ? Source->GetWidth() : 0, Source ? Source->GetHeight() : 0);
        if (!Source)
            return PublishOnGameThread(nullptr, false);
        // GetDependencies links the prepare job to the producer finaliser.
        // Retain the defensive fallback for missing/stale producers, but do
        // not cache that fallback as a successful full-image result.
        return Job::BeginNative(RunInfo)
            .then([this, JobLifetime](int32)
            {
                return PromiseUtil::OnGameThread();
            })
            .then([this, JobLifetime](int32) -> AsyncRawBufferPtr
            {
                check(IsInGameThread());
                UE_LOG(LogPrismFullImage, Verbose,
                    TEXT("Stage=InputDependencyCheck JobId=%lld SourceFinal=%d"),
                    GetJobId(), Source && Source->IsFinalised() ? 1 : 0);
                if (!Source || !Source->IsFinalised())
                {
                    UE_LOG(LogPrismFullImage, Warning,
                        TEXT("Stage=UpstreamNotFinalised JobId=%lld; finaliser dependency did not resolve input; uncached fallback"),
                        GetJobId());
                    return cti::make_ready_continuable(RawBufferPtr());
                }
                if (Source->Rows() == 0 || Source->Cols() == 0 || !Source->GetTile(0, 0))
                    return cti::make_ready_continuable(RawBufferPtr());
                UE_LOG(LogPrismFullImage, Verbose, TEXT("Stage=ReadbackRequested"));
                return Source->GetTile(0, 0)->Raw();
            })
            .then([this, JobLifetime](RawBufferPtr Raw)
            {
                const bool bHasReadback = (Raw != nullptr);
                return PublishOnGameThread(MoveTemp(Raw), bHasReadback);
            })
            .fail([this, JobLifetime](std::exception_ptr)
            {
                UE_LOG(LogPrismFullImage, Error,
                    TEXT("Stage=AsyncException; publishing fallback on game thread"));
                return PublishOnGameThread(nullptr, false);
            });
    }
};

TiledBlobPtr FPrismFullImageTransform::Create(MixUpdateCyclePtr Cycle, TiledBlobPtr Input,
    EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, int32 TargetId)
{
    if (!Cycle || !Input) return TextureHelper::GetBlack();
    // Combine upfront as a graph job; never call Raw() synchronously in Evaluate().
    const TiledBlobPtr WholeImage = T_CombineTiledBlob::Create(Cycle, Input->GetDescriptor(), TargetId, Input);
    if (!WholeImage) return TextureHelper::GetBlack();
    JobUPtr FullImageJob = std::make_unique<FPrismFullImageJob>(Cycle->GetMix(), TargetId,
        WholeImage, Op, Settings,
        Cycle->GetMix()->GetNumYTiles(), Cycle->GetMix()->GetNumXTiles());
    FullImageJob->AddArg(WithUnbounded(ARG_BLOB(WholeImage, "Source")));
    // Every processing setting participates in the job hash/caching identity.
    FullImageJob->AddArg(WithUnbounded(ARG_INT(50, "PrismFullImagePipelineRevision")));
    // The result is spatially tiled using the owning mix's current grid.
    // The grid must participate in caching, otherwise a re-evaluation with
    // a different tile layout can reuse a blob with incompatible row/column
    // dimensions even though the CPU pixel values are identical.
    FullImageJob->AddArg(WithUnbounded(ARG_INT(Cycle->GetMix()->GetNumYTiles(), "PrismOutputRows")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(Cycle->GetMix()->GetNumXTiles(), "PrismOutputCols")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(int32(Op), "PrismMode")));
    FullImageJob->AddArg(WithUnbounded(ARG_FLOAT(Settings.Threshold, "PrismThreshold")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(int32(Settings.MaskChannel), "PrismMaskChannel")));
    FullImageJob->AddArg(WithUnbounded(ARG_BOOL(Settings.bInvertMask, "PrismInvertMask")));
    FullImageJob->AddArg(WithUnbounded(ARG_FLOAT(Settings.DistanceRangePixels, "PrismDistanceRangePx")));
    FullImageJob->AddArg(WithUnbounded(ARG_BOOL(Settings.bEightConnected, "PrismConnectivity")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(int32(Settings.Channel), "PrismRegionChannel")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(Settings.Seed, "PrismSeed")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(Settings.MinimumRegionPixels, "PrismMinimumRegionPixels")));
    if (auto Parent = WholeImage->Job().lock())
    {
        FullImageJob->AddPrev(std::static_pointer_cast<DeviceNativeTask>(Parent));
    }
    BufferDescriptor Desc(WholeImage->GetWidth(), WholeImage->GetHeight(), 4, BufferFormat::Float);
    // Native OutputCopy uses the mix's tile grid. Keep the full-image CPU
    // calculation, but publish spatial tiles so its per-tile shader samples
    // the correct region instead of repeating a single 1x1 source blob.
    TiledBlobPtr Result = FullImageJob->InitResult(TEXT("Prism_FullImage"), &Desc,
        Cycle->GetMix()->GetNumYTiles(), Cycle->GetMix()->GetNumXTiles());
    if (Result)
    {
        UE_LOG(LogPrismFullImage, Verbose,
            TEXT("Stage=SpatialTiledOutput Size=%ux%u Tiles=%dx%d"),
            Result->GetWidth(), Result->GetHeight(), int32(Result->Rows()), int32(Result->Cols()));
    }
    Cycle->AddJob(TargetId, std::move(FullImageJob));
    return Result;
}
