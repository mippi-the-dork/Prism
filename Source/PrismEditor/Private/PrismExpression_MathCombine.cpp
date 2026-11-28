#include "Expressions/PrismExpression_MathCombine.h"
#include "PrismTransforms.h"
void UPrismExpression_MathCombine::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.Strength = FMath::Clamp(Factor, 0.f, 2.f);
    Output = FPrismTransforms::Create(EPrismOp::MathCombine, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB);
}
