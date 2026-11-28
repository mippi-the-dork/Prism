#include "Expressions/PrismExpression_BrightnessContrast.h"
#include "PrismTransforms.h"
void UPrismExpression_BrightnessContrast::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.A.R = FMath::Clamp(Brightness, -1.f, 1.f); Settings.A.G = FMath::Clamp(Contrast, -1.f, 1.f); Settings.A.B = FMath::Clamp(Pivot, 0.f, 1.f);
    Output = FPrismTransforms::Create(EPrismOp::BrightnessContrast, InContext->Cycle, Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId);
}
