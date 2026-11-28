#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismExpression_BrightnessContrast.generated.h"
/** Adjust RGB brightness and contrast around a configurable pivot without changing alpha. */
UCLASS(meta=(DisplayName="Prism Brightness Contrast"))
class PRISMEDITOR_API UPrismExpression_BrightnessContrast : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="-1", ClampMax="1")) float Brightness = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="-1", ClampMax="1")) float Contrast = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Pivot = 0.5f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Brightness Contrast"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Adjust RGB brightness and contrast around a configurable pivot without changing alpha.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
