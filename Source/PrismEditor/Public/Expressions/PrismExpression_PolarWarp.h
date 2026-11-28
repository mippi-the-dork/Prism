#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_PolarWarp.generated.h"
/** Resample an image using polar coordinates around a movable center. */
UCLASS(meta=(DisplayName="Prism Polar Warp"))
class PRISMEDITOR_API UPrismExpression_PolarWarp : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float CenterX = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float CenterY = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float AngleOffsetDegrees = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-10", UIMax="10")) float RadialScale = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Repeat = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Polar Warp"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Resample an image using polar coordinates around a movable center.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
