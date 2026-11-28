#include "Expressions/PrismExpression_SmoothstepMask.h"
#include "PrismTransforms.h"
void UPrismExpression_SmoothstepMask::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Threshold = LowerEdge; Settings.Amount = UpperEdge; Settings.Strength = Invert ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::SmoothstepMask, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
