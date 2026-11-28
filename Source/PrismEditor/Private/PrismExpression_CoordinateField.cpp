#include "Expressions/PrismExpression_CoordinateField.h"
#include "PrismTransforms.h"
void UPrismExpression_CoordinateField::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    FPrismOpSettings Settings;
    Settings.Amount = static_cast<float>(Mode); Settings.A = FLinearColor(CenterX, CenterY, FMath::Clamp(Scale, 0.0001f, 64.f), 0.f);
    BufferDescriptor Desired = Output.GetBufferDescriptor();
    // Match the native Prism generator contract when the output has no resolved descriptor.
    if (Desired.Width <= 0) Desired.Width = 1024;
    if (Desired.Height <= 0) Desired.Height = 1024;
    if (Desired.Format == BufferFormat::Auto) Desired.Format = BufferFormat::Byte;
    if (Desired.ItemsPerPoint == 0) Desired.ItemsPerPoint = 4;
    Output = FPrismTransforms::Create(EPrismOp::CoordinateField, InContext->Cycle, Desired,
        FTG_Texture::GetWhite().RasterBlob, Settings, InContext->TargetId);
}
