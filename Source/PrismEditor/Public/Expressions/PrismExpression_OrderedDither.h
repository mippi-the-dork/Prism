#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismExpression_OrderedDither.generated.h"
/** Apply a deterministic 4x4 Bayer dither at the output pixel grid, preserving alpha. */
UCLASS(meta=(DisplayName="Prism Ordered Dither"))
class PRISMEDITOR_API UPrismExpression_OrderedDither : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="2", ClampMax="32")) int32 Levels = 4;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Grayscale = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Ordered Dither"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Apply a deterministic 4x4 Bayer dither at the output pixel grid, preserving alpha.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
