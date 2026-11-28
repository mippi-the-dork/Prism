#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_RangeMap.generated.h"
/** Map an input value range to an output range with optional clamping. */
UCLASS(meta=(DisplayName="Prism Range Map"))
class PRISMEDITOR_API UPrismExpression_RangeMap : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float InputLow = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float InputHigh = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float OutputLow = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float OutputHigh = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool ClampOutput = true;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Range Map"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Map an input value range to an output range with optional clamping.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
