#include "Expressions/PrismExpression_ChannelPack.h"
#include "PrismTransforms.h"
void UPrismExpression_ChannelPack::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Red || !Green || !Blue || !Alpha) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = FLinearColor(static_cast<float>(RedChannel), static_cast<float>(GreenChannel), static_cast<float>(BlueChannel), static_cast<float>(AlphaChannel));
    Output = FPrismTransforms::Create(EPrismOp::ChannelPack, InContext->Cycle, Output.GetBufferDescriptor(), Red, Settings, InContext->TargetId, Green, Blue, Alpha);
}
