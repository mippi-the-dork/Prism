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

DEFINE_LOG_CATEGORY_STATIC(LogPrismFullImage, Log, All);

bool FPrismFullImageProcessor::IsSupportedImage(int32 Width, int32 Height, int32 ChannelCount)
{
    constexpr int64 MaxPixels = 4096ll * 4096ll;
    return Width > 0 && Height > 0 && ChannelCount >= 1 && ChannelCount <= 4 &&
        int64(Width) * int64(Height) <= MaxPixels;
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
        if (!FPrismRegionData::GenerateFromMask(Mask, Width, Height, Settings.bEightConnected,
            Settings.Channel, Settings.Seed, Values, RegionCount)) return false;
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

/** Follows TextureGraph's Job_LoadStaticImageResource asynchronous-promise pattern.
 * The input is combined into one image BEFORE reading its pixels; this avoids tile-boundary artifacts.
 * The temporary output is private to this evaluation, then transferred to FX before publication.
 */
class FPrismFullImageJob final : public Job
{
    TiledBlobPtr Source;
    EPrismFullImageOp Op;
    FPrismFullImageSettings Settings;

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
                            if (Result && ReadyBlob.get() && !Result->IsFinalised())
                            {
                                Result->CopyResolveLateBound(ReadyBlob.get());
                                UE_LOG(LogPrismFullImage, Display,
                                    TEXT("Stage=PublishedToTextureGraph FXReady=%d"), bSuccess ? 1 : 0);
                            }
                            else if (Result && !Result->IsFinalised())
                            {
                                UE_LOG(LogPrismFullImage, Error,
                                    TEXT("Stage=MissingFXResult; resolving fallback"));
                                Result->CopyResolveLateBound(TextureHelper::GetBlack());
                                bSuccess = false;
                            }
                            UE_LOG(LogPrismFullImage, Display,
                                TEXT("Stage=FinalizingJob JobId=%lld"), GetJobId());
                            EndNative().then(
                                [this, JobLifetime, bSuccess, Completion = MoveTemp(Completion)](JobResultPtr) mutable
                                {
                                    UE_LOG(LogPrismFullImage, Display,
                                        TEXT("Stage=JobComplete Success=%d"), bSuccess ? 1 : 0);
                                    SetPromise(bSuccess ? 0 : -1);
                                    Completion.set_value(bSuccess ? 0 : -1);
                                });
                        };

                        if (Result && bReadbackSucceeded && Readback && Readback->GetData())
                        {
                            const BufferDescriptor& Desc = Readback->GetDescriptor();
                            UE_LOG(LogPrismFullImage, Display,
                                TEXT("Stage=ReadbackComplete Size=%ux%u Channels=%u Format=%d"),
                                Desc.Width, Desc.Height, Desc.ItemsPerPoint, int32(Desc.Format));
                            const uint64 PixelCount = uint64(Desc.Width) * uint64(Desc.Height);
                            if (FPrismFullImageProcessor::IsSupportedImage(
                                Desc.Width, Desc.Height, Desc.ItemsPerPoint))
                            {
                                TArray<FLinearColor> Pixels;
                                Readback->GetAsLinearColor(Pixels);
                                TArray<FLinearColor> Processed;
                                if (Pixels.Num() == int32(PixelCount) &&
                                    FPrismFullImageProcessor::Process(Pixels, Desc.Width, Desc.Height,
                                        Op, Settings, Processed) && Processed.Num() == Pixels.Num())
                                {
                                    float MinInput = TNumericLimits<float>::Max();
                                    float MaxInput = TNumericLimits<float>::Lowest();
                                    for (const FLinearColor& C : Pixels)
                                    {
                                        const float Luma = C.R * 0.2126f + C.G * 0.7152f + C.B * 0.0722f;
                                        MinInput = FMath::Min(MinInput, Luma);
                                        MaxInput = FMath::Max(MaxInput, Luma);
                                    }
                                    float MinOutput = 1.0f, MaxOutput = 0.0f;
                                    for (const FLinearColor& C : Processed)
                                    {
                                        MinOutput = FMath::Min(MinOutput, C.R);
                                        MaxOutput = FMath::Max(MaxOutput, C.R);
                                    }
                                    UE_LOG(LogPrismFullImage, Display,
                                        TEXT("Stage=CPUProcessed Pixels=%d InputLuma=[%.4f,%.4f] Output=[%.4f,%.4f] Threshold=%.4f RangePx=%.1f MaskChannel=%d Invert=%d"),
                                        Processed.Num(), MinInput, MaxInput, MinOutput, MaxOutput,
                                        Settings.Threshold, Settings.DistanceRangePixels,
                                        int32(Settings.MaskChannel), Settings.bInvertMask ? 1 : 0);
                                    BufferDescriptor OutDesc(Desc.Width, Desc.Height, 4, BufferFormat::Float);
                                    OutDesc.Name = TEXT("Prism_FullImage_Output");
                                    const size_t ByteCount = size_t(Processed.Num()) * sizeof(FLinearColor);
                                    uint8* Bytes = new uint8[ByteCount];
                                    FMemory::Memcpy(Bytes, Processed.GetData(), ByteCount);
                                    RawBufferPtr OutputRaw = std::make_shared<RawBuffer>(Bytes, ByteCount, OutDesc);
                                    // Do NOT use Blobber::Create(Device_Mem, OutputRaw) here: its global
                                    // content-hash cache can return an older *FX-backed* blob when
                                    // Threshold changes but output pixels stay identical. Transferring
                                    // that blob to FX again triggers Blob::TransferTo's assertion
                                    // (NewBuffer != ExistingBuffer). Each evaluation owns an independent
                                    // CPU-stage blob; TextureGraph may still deduplicate device buffers.
                                    BlobRef CPUBlob = TextureGraphEngine::GetBlobber()->Create(
                                        Device_Mem::Get()->Create(OutputRaw), /*NoCache=*/true);
                                    if (CPUBlob.get())
                                    {
                                        UE_LOG(LogPrismFullImage, Display,
                                            TEXT("Stage=FXTransferRequested"));
                                        // Keep the source CPU-owned until transfer completes.
                                        // A previously cached FX blob must never enter this path.
                                        if (CPUBlob->GetBufferRef()->GetOwnerDevice() != Device_Mem::Get())
                                        {
                                            UE_LOG(LogPrismFullImage, Error,
                                                TEXT("Stage=UnexpectedOutputDevice; avoiding invalid FX retransfer"));
                                            Finish(BlobRef(), false);
                                            return;
                                        }
                                        CPUBlob->TransferTo(Device_FX::Get()).then(
                                            [CPUBlob, Finish = MoveTemp(Finish)](DeviceBufferRef FXBuffer) mutable
                                            {
                                                AsyncTask(ENamedThreads::GameThread,
                                                    [CPUBlob, FXBuffer, Finish = MoveTemp(Finish)]() mutable
                                                    {
                                                        const bool bFXReady = FXBuffer && FXBuffer->IsValid() &&
                                                            FXBuffer->GetOwnerDevice() == Device_FX::Get() &&
                                                            static_cast<DeviceBuffer_FX*>(FXBuffer.get())->GetTexture() != nullptr;
                                                        UE_LOG(LogPrismFullImage, Display,
                                                            TEXT("Stage=FXTransferComplete Success=%d"), bFXReady ? 1 : 0);
                                                        Finish(bFXReady ? CPUBlob : BlobRef(), bFXReady);
                                                    });
                                            });
                                        return;
                                    }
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
        EPrismFullImageOp InOp, const FPrismFullImageSettings& InSettings)
        : Job(Mix, TargetId,
            std::make_shared<Null_Transform>(Device_Mem::Get(), TEXT("Prism_FullImage"), true, false))
        , Source(MoveTemp(InSource)), Op(InOp), Settings(InSettings)
    {
        Name = TEXT("Prism_FullImage");
        SetTiled(false);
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
        UE_LOG(LogPrismFullImage, Display,
            TEXT("Stage=JobStarted JobId=%lld Source=%p SourceFinal=%d SourceSize=%ux%u"),
            GetJobId(), Source.get(), Source && Source->IsFinalised() ? 1 : 0,
            Source ? Source->GetWidth() : 0, Source ? Source->GetHeight() : 0);
        if (!Source)
            return PublishOnGameThread(nullptr, false);
        return Job::BeginNative(RunInfo)
            .then([this, JobLifetime](int32)
            {
                UE_LOG(LogPrismFullImage, Display, TEXT("Stage=AwaitingCombinedInput"));
                return Source->OnFinalise();
            })
            // TextureGraph DeviceBuffer::Raw() asserts IsInGameThread(). OnFinalise()
            // can complete on a worker/render thread; do not invoke Raw() from that
            // continuation without first switching back to the game thread.
            .then([this, JobLifetime](const Blob*)
            {
                UE_LOG(LogPrismFullImage, Display, TEXT("Stage=InputFinalised"));
                return PromiseUtil::OnGameThread();
            })
            .then([this, JobLifetime](int32) -> AsyncRawBufferPtr
            {
                check(IsInGameThread());
                UE_LOG(LogPrismFullImage, Display, TEXT("Stage=ReadbackGameThread"));
                if (!Source || Source->Rows() == 0 || Source->Cols() == 0 || !Source->GetTile(0, 0))
                    return cti::make_ready_continuable(RawBufferPtr());
                UE_LOG(LogPrismFullImage, Display, TEXT("Stage=ReadbackRequested"));
                return Source->GetTile(0, 0)->Raw();
            })
            .then([this, JobLifetime](RawBufferPtr Raw)
            {
                return PublishOnGameThread(MoveTemp(Raw), true);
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
        WholeImage, Op, Settings);
    FullImageJob->AddArg(WithUnbounded(ARG_BLOB(WholeImage, "Source")));
    // Every processing setting participates in the job hash/caching identity.
    FullImageJob->AddArg(WithUnbounded(ARG_INT(int32(Op), "PrismMode")));
    FullImageJob->AddArg(WithUnbounded(ARG_FLOAT(Settings.Threshold, "PrismThreshold")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(int32(Settings.MaskChannel), "PrismMaskChannel")));
    FullImageJob->AddArg(WithUnbounded(ARG_BOOL(Settings.bInvertMask, "PrismInvertMask")));
    FullImageJob->AddArg(WithUnbounded(ARG_FLOAT(Settings.DistanceRangePixels, "PrismDistanceRangePx")));
    FullImageJob->AddArg(WithUnbounded(ARG_BOOL(Settings.bEightConnected, "PrismConnectivity")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(int32(Settings.Channel), "PrismRegionChannel")));
    FullImageJob->AddArg(WithUnbounded(ARG_INT(Settings.Seed, "PrismSeed")));
    if (auto Parent = WholeImage->Job().lock())
    {
        FullImageJob->AddPrev(std::static_pointer_cast<DeviceNativeTask>(Parent));
    }
    BufferDescriptor Desc(WholeImage->GetWidth(), WholeImage->GetHeight(), 4, BufferFormat::Float);
    TiledBlobPtr Result = FullImageJob->InitResult(TEXT("Prism_FullImage"), &Desc, 1, 1);
    Cycle->AddJob(TargetId, std::move(FullImageJob));
    return Result;
}
