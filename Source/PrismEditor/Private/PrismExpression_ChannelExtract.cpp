#include "Expressions/PrismExpression_ChannelExtract.h"
#include "PrismTransforms.h"
void UPrismExpression_ChannelExtract::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(FMath::Clamp(static_cast<int32>(Channel), 0, 4)); Settings.Strength = Invert ? 1.0f : 0.0f;
    Output = FPrismTransforms::Create(EPrismOp::ChannelExtract, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
