#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismExpression_HueSaturation.generated.h"
/** Rotate hue and adjust saturation and exposure in RGB while preserving alpha. */
UCLASS(meta=(DisplayName="Prism Hue Saturation"))
class PRISMEDITOR_API UPrismExpression_HueSaturation : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="-180", ClampMax="180")) float HueDegrees = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="2")) float Saturation = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="-8", ClampMax="8")) float ExposureStops = 0.0f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Hue Saturation"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Rotate hue and adjust saturation and exposure in RGB while preserving alpha.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
