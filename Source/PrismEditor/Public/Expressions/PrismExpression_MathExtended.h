#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_MathExtended.generated.h"
/** Advanced component-wise operations over two RGB textures. Preserve A alpha. */
UCLASS(meta=(DisplayName="Prism Math Extended"))
class PRISMEDITOR_API UPrismExpression_MathExtended : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="B")) FTG_Texture InputB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismExtendedMathMode Mode = EPrismExtendedMathMode::Modulo;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0.000001", ClampMax="0.1", ToolTip="Denominator guard for Modulo and Atan2")) float Epsilon = 0.00001f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Math Extended"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Advanced component-wise operations over two RGB textures. Preserve A alpha.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
