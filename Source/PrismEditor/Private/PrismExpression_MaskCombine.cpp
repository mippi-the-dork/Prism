#include "Expressions/PrismExpression_MaskCombine.h"
#include "PrismTransforms.h"
void UPrismExpression_MaskCombine::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.Strength = UseLuminance ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::MaskCombine, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB);
}
