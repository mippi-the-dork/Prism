#include "Expressions/PrismExpression_OrderedDither.h"
#include "PrismTransforms.h"
void UPrismExpression_OrderedDither::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(FMath::Clamp(Levels, 2, 32)); Settings.Strength = Grayscale ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::OrderedDither, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
