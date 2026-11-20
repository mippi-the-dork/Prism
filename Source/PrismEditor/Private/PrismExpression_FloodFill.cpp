#include "Expressions/PrismExpression_FloodFill.h"
#include "PrismFullImage.h"
void UPrismExpression_FloodFill::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismFullImageSettings Settings;
    Settings.Threshold = FMath::Clamp(Threshold, 0.0f, 1.0f);
    Settings.MaskChannel = MaskChannel;
    Settings.bInvertMask = bInvertMask;
    Settings.bEightConnected = bEightConnected;
    Settings.Seed = Seed;
    Settings.Channel = static_cast<EPrismRegionChannel>(Channel);
    Output = FPrismFullImageTransform::Create(InContext->Cycle, Input, EPrismFullImageOp::FloodFill,
        Settings, InContext->TargetId);
}
