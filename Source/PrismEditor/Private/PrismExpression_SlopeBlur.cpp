#include "Expressions/PrismExpression_SlopeBlur.h"
#include "PrismTransforms.h"
void UPrismExpression_SlopeBlur::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input || !InputB) { Output = FTG_Texture::GetBlack(); return; }
    FPrismOpSettings Settings;
    Settings.Strength = FMath::Clamp(StrengthPixels, 0.f, 256.f);
    Settings.Amount = static_cast<float>(FMath::Clamp(Samples, 1, 8));
    Settings.Radius = FMath::Clamp(SlopeSensitivity, 0.f, 128.f);
    Settings.Threshold = Repeat ? 1.f : 0.f;
    Output = FPrismTransforms::Create(EPrismOp::SlopeBlur, InContext->Cycle,
        Output.GetBufferDescriptor(), Input, Settings, InContext->TargetId, InputB);
}
