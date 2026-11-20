#include "Expressions/PrismExpression_Distance.h"
#include "PrismFullImage.h"
void UPrismExpression_Distance::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismFullImageSettings Settings;
    Settings.Threshold = FMath::Clamp(Threshold, 0.0f, 1.0f);
    Settings.MaskChannel = MaskChannel;
    Settings.bInvertMask = bInvertMask;
    Settings.DistanceRangePixels = float(FMath::Clamp(DistanceRangePixels, 1, 8192));
    const EPrismFullImageOp Op = Mode == EPrismDistanceMode::Signed
        ? EPrismFullImageOp::SignedDistance : EPrismFullImageOp::UnsignedDistance;
    Output = FPrismFullImageTransform::Create(InContext->Cycle, Input, Op, Settings, InContext->TargetId);
}
