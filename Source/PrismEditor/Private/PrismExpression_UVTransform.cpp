#include "Expressions/PrismExpression_UVTransform.h"
#include "PrismTransforms.h"
void UPrismExpression_UVTransform::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = FLinearColor(FMath::Clamp(ScaleX, 0.01f, 64.f), FMath::Clamp(ScaleY, 0.01f, 64.f), FMath::Clamp(OffsetX, -10.f, 10.f), FMath::Clamp(OffsetY, -10.f, 10.f)); Settings.Amount = FMath::Clamp(RotationDegrees, -360.f, 360.f); Settings.Strength = Repeat ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::UVTransform, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
