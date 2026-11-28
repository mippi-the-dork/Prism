#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_SmoothstepMask.generated.h"
/** Create an antialiased transition mask between two luminance thresholds. */
UCLASS(meta=(DisplayName="Prism Smoothstep Mask"))
class PRISMEDITOR_API UPrismExpression_SmoothstepMask : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float LowerEdge = 0.25f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float UpperEdge = 0.75f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Invert = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Smoothstep Mask"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Create an antialiased transition mask between two luminance thresholds.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
