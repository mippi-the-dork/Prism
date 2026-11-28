#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_CompareSelect.generated.h"
/** Choose between two image inputs using a mask and threshold. */
UCLASS(meta=(DisplayName="Prism Compare Select"))
class PRISMEDITOR_API UPrismExpression_CompareSelect : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="B")) FTG_Texture InputB;

    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="Mask")) FTG_Texture Mask;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Threshold = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Softness = 0.0f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Compare Select"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Choose between two image inputs using a mask and threshold.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
