#include "Expressions/PrismExpression_Pixelate.h"
#include "PrismTransforms.h"
void UPrismExpression_Pixelate::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(FMath::Clamp(BlockSize, 1, 128));
    Output = FPrismTransforms::Create(EPrismOp::Pixelate, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
