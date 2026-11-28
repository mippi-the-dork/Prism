#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_MaskCombine.generated.h"
/** Combine two grayscale mask inputs using union, intersection, exclusion and more. */
UCLASS(meta=(DisplayName="Prism Mask Combine"))
class PRISMEDITOR_API UPrismExpression_MaskCombine : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="B")) FTG_Texture InputB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismMaskMode Mode = EPrismMaskMode::Union;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool UseLuminance = true;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Mask Combine"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Combine two grayscale mask inputs using union, intersection, exclusion and more.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
