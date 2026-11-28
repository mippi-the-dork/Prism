#include "Expressions/PrismExpression_UnaryMath.h"
#include "PrismTransforms.h"
void UPrismExpression_UnaryMath::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.Strength = FMath::Clamp(Parameter, -8.0f, 8.0f); Settings.A.R = static_cast<float>(ResultEncoding);
    Output = FPrismTransforms::Create(EPrismOp::UnaryMath, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
