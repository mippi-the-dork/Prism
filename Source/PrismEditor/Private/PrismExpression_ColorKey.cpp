#include "Expressions/PrismExpression_ColorKey.h"
#include "PrismTransforms.h"
void UPrismExpression_ColorKey::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = KeyColor; Settings.Threshold = FMath::Clamp(Tolerance, 0.f, 1.f); Settings.Radius = FMath::Clamp(Softness, 0.f, 1.f); Settings.Strength = Invert ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::ColorKey, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
