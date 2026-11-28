#include "Expressions/PrismExpression_RadialWarp.h"
#include "PrismTransforms.h"
void UPrismExpression_RadialWarp::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Strength = FMath::Clamp(Distortion, -1.f, 1.f); Settings.A = FLinearColor(FMath::Clamp(CenterX,0.f,1.f),FMath::Clamp(CenterY,0.f,1.f),0.f,0.f);
    Output = FPrismTransforms::Create(EPrismOp::RadialWarp, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
