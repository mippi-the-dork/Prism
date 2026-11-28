#include "Expressions/PrismExpression_VectorMath.h"
#include "PrismTransforms.h"
void UPrismExpression_VectorMath::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.Strength = NormalizeInputs ? 1.f : 0.f; Settings.A.R = static_cast<float>(ResultEncoding);
    Output = FPrismTransforms::Create(EPrismOp::VectorMath, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB);
}
