#include "Expressions/PrismExpression_ColorDistanceMask.h"
#include "PrismTransforms.h"
void UPrismExpression_ColorDistanceMask::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = TargetColor; Settings.Amount = static_cast<float>(Metric); Settings.Threshold = FMath::Clamp(Tolerance, 0.f, 1.f); Settings.Radius = FMath::Clamp(Softness, 0.f, 1.f); Settings.Strength = Invert ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::ColorDistanceMask, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
