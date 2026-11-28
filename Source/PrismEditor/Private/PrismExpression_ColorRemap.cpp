#include "Expressions/PrismExpression_ColorRemap.h"
#include "PrismTransforms.h"
void UPrismExpression_ColorRemap::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A = Shadows; Settings.B = Highlights; Settings.Threshold = FMath::Clamp(BlackPoint, 0.f, 1.f); Settings.Amount = FMath::Max(Settings.Threshold + 0.0001f, FMath::Clamp(WhitePoint, 0.f, 1.f));
    Output = FPrismTransforms::Create(EPrismOp::ColorRemap, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
