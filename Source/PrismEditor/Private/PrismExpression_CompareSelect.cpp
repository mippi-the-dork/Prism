#include "Expressions/PrismExpression_CompareSelect.h"
#include "PrismTransforms.h"
void UPrismExpression_CompareSelect::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB || !Mask) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Threshold = FMath::Clamp(Threshold, 0.f, 1.f); Settings.Radius = FMath::Clamp(Softness, 0.f, 1.f);
    Output = FPrismTransforms::Create(EPrismOp::CompareSelect, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB, Mask);
}
