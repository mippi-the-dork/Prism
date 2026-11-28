#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_MultiColorMask.generated.h"
/** Create a combined mask from up to three independently specified colors. */
UCLASS(meta=(DisplayName="Prism Multi Color Mask"))
class PRISMEDITOR_API UPrismExpression_MultiColorMask : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) FLinearColor Color1 = FLinearColor::Red;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) FLinearColor Color2 = FLinearColor::Green;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) FLinearColor Color3 = FLinearColor::Blue;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Tolerance = 0.1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Softness = 0.05f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Multi Color Mask"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Create a combined mask from up to three independently specified colors.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
