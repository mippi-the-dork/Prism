#include "Expressions/PrismExpression_ColorSpace.h"
#include "PrismTransforms.h"
void UPrismExpression_ColorSpace::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.Strength = ClampInput ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::ColorSpace, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
