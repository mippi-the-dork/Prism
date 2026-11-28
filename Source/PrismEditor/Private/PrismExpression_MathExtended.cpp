#include "Expressions/PrismExpression_MathExtended.h"
#include "PrismTransforms.h"
void UPrismExpression_MathExtended::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.Threshold = FMath::Clamp(Epsilon, 0.000001f, 0.1f);
    Output = FPrismTransforms::Create(EPrismOp::MathExtended, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB);
}
