#include "Expressions/PrismExpression_HueSaturation.h"
#include "PrismTransforms.h"
void UPrismExpression_HueSaturation::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A.R = FMath::Clamp(HueDegrees, -180.f, 180.f); Settings.A.G = FMath::Clamp(Saturation, 0.f, 2.f); Settings.A.B = FMath::Clamp(ExposureStops, -8.f, 8.f);
    Output = FPrismTransforms::Create(EPrismOp::HueSaturation, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
