#include "Expressions/PrismExpression_MultiColorMask.h"
#include "PrismTransforms.h"
void UPrismExpression_MultiColorMask::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = Color1; Settings.B = Color2; Settings.C = Color3; Settings.Threshold = FMath::Clamp(Tolerance, 0.f, 1.f); Settings.Radius = FMath::Clamp(Softness, 0.f, 1.f);
    Output = FPrismTransforms::Create(EPrismOp::MultiColorMask, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
