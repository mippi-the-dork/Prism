#include "Expressions/PrismExpression_ChannelShuffle.h"
#include "PrismTransforms.h"
void UPrismExpression_ChannelShuffle::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = FLinearColor(static_cast<float>(Red), static_cast<float>(Green), static_cast<float>(Blue), static_cast<float>(Alpha));
    Output = FPrismTransforms::Create(EPrismOp::ChannelShuffle, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
