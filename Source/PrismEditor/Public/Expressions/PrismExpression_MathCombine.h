#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_MathCombine.generated.h"
/** Combine two images using arithmetic and component-wise comparison. */
UCLASS(meta=(DisplayName="Prism Math Combine"))
class PRISMEDITOR_API UPrismExpression_MathCombine : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="B")) FTG_Texture InputB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismMathMode Mode = EPrismMathMode::Add;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="2")) float Factor = 1.0f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Math Combine"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Combine two images using arithmetic and component-wise comparison.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
