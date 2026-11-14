#include "PrismFullImage.h"
#include "TextureGraphEngine.h"
#include "Data/Blobber.h"
#include "Data/RawBuffer.h"
#include "Device/DeviceManager.h"
#include "Device/Mem/Device_Mem.h"
#include "Job/Job.h"
#include "Transform/BlobTransform.h"
#include "Job/JobArgs.h"
#include "Job/JobBatch.h"
#include "Transform/Utility/T_CombineTiledBlob.h"
#include "Model/Mix/MixInterface.h"
#include "Helper/DataUtil.h"

bool FPrismFullImageProcessor::Process(const TArray<FLinearColor>& Source, int32 Width, int32 Height,
    EPrismFullImageOp Op, const FPrismFullImageSettings& Settings, TArray<FLinearColor>& Output)
{
    Output.Reset();
    if (Width <= 0 || Height <= 0 || int64(Width) * Height != Source.Num()) return false;
    TArray<uint8> Mask;
    Mask.SetNumUninitialized(Source.Num());
    for (int32 Index = 0; Index < Source.Num(); ++Index)
    {
        const FLinearColor& C = Source[Index];
        const float Luma = C.R * 0.2126f + C.G * 0.7152f + C.B * 0.0722f;
        Mask[Index] = (Luma >= Settings.Threshold) ? 1 : 0;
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
        const float Diagonal = FMath::Sqrt(float(Width) * Width + float(Height) * Height);
        for (float& Value : Values)
        {
            // Signed uses 0.5 as the boundary crossing; unsigned maps absolute distance to [0,1].
            Value = (Op == EPrismFullImageOp::SignedDistance)
                ? FMath::Clamp(0.5f + Value / (2.0f * Diagonal), 0.0f, 1.0f)
                : FMath::Clamp(FMath::Abs(Value) / Diagonal, 0.0f, 1.0f);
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
 * The output resides in Device_Mem and is transferred to GPU by TextureGraph when consumed.
 */
class FPrismFullImageJob final : public Job
{
    TiledBlobPtr Source;
    EPrismFullImageOp Op;
    FPrismFullImageSettings Settings;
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
        return Job::BeginNative(RunInfo)
            .then([this]() { return Source->OnFinalise(); })
            .then([this]() { return Source->GetTile(0, 0)->Raw(); })
            .then([this](RawBufferPtr Raw)
            {
                if (!Raw || !Raw->GetData())
                {
                    UE_LOG(LogTemp, Error, TEXT("Prism: full-image readback returned no pixels"));
                    Result->CopyResolveLateBound(TextureHelper::GetBlack());
                    EndNative();
                    SetPromise(-1);
                    return -1;
                }
                const BufferDescriptor& InputDesc = Raw->GetDescriptor();
                TArray<FLinearColor> Pixels;
                Raw->GetAsLinearColor(Pixels);
                TArray<FLinearColor> Processed;
                if (!FPrismFullImageProcessor::Process(Pixels, InputDesc.Width, InputDesc.Height,
                    Op, Settings, Processed))
                {
                    UE_LOG(LogTemp, Error, TEXT("Prism: full-image processing failed"));
                    Result->CopyResolveLateBound(TextureHelper::GetBlack());
                    EndNative();
                    SetPromise(-1);
                    return -1;
                }
                BufferDescriptor OutputDesc(InputDesc.Width, InputDesc.Height, 4, BufferFormat::Float);
                OutputDesc.Name = TEXT("Prism_FullImage_Output");
                const size_t ByteCount = size_t(Processed.Num()) * sizeof(FLinearColor);
                uint8* Data = new uint8[ByteCount];
                FMemory::Memcpy(Data, Processed.GetData(), ByteCount);
                RawBufferPtr OutputRaw = std::make_shared<RawBuffer>(Data, ByteCount, OutputDesc);
                BlobRef ProducedBlob = TextureGraphEngine::GetBlobber()->Create(Device_Mem::Get(), OutputRaw);
                Result->CopyResolveLateBound(ProducedBlob.get());
                AddResultToBlobber();
                TextureGraphEngine::GetBlobber()->UpdateBlobHash(Job::Hash()->Value(), ProducedBlob);
                EndNative();
                SetPromise(0);
                return 0;
            })
            .fail([this](std::exception_ptr Exception)
            {
                UE_LOG(LogTemp, Error, TEXT("Prism: asynchronous full-image evaluation failed"));
                if (Result && !Result->IsFinalised())
                {
                    Result->CopyResolveLateBound(TextureHelper::GetBlack());
                }
                EndNative();
                SetPromise(-1);
                return -1;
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
