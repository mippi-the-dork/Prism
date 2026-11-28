#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismExpression_ColorKey.generated.h"
/** Turn pixels close to a chosen RGB key color transparent, with adjustable softness. */
UCLASS(meta=(DisplayName="Prism Color Key"))
class PRISMEDITOR_API UPrismExpression_ColorKey : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) FLinearColor KeyColor = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Tolerance = 0.1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Softness = 0.05f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Invert = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Color Key"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Turn pixels close to a chosen RGB key color transparent, with adjustable softness.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
