#include "Expressions/PrismExpression_PolarWarp.h"
#include "PrismTransforms.h"
void UPrismExpression_PolarWarp::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = FLinearColor(CenterX, CenterY, AngleOffsetDegrees, RadialScale); Settings.Strength = Repeat ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::PolarWarp, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
