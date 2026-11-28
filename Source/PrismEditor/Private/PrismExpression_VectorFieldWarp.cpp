#include "Expressions/PrismExpression_VectorFieldWarp.h"
#include "PrismTransforms.h"
void UPrismExpression_VectorFieldWarp::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Strength = FMath::Clamp(StrengthPixels, -1024.f, 1024.f); Settings.Amount = Repeat ? 1.f : 0.f; Settings.Threshold = Nearest ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::VectorFieldWarp, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB);
}
