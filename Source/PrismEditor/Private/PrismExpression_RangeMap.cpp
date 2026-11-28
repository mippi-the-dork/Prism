#include "Expressions/PrismExpression_RangeMap.h"
#include "PrismTransforms.h"
void UPrismExpression_RangeMap::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = FLinearColor(InputLow, InputHigh, OutputLow, OutputHigh); Settings.Strength = ClampOutput ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::RangeMap, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
