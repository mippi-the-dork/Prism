#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_RadialWarp.generated.h"
/** Resample a texture using radial distortion around an adjustable center. */
UCLASS(meta=(DisplayName="Prism Radial Warp"))
class PRISMEDITOR_API UPrismExpression_RadialWarp : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="-1", ClampMax="1")) float Distortion = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float CenterX = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float CenterY = 0.5f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Radial Warp"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Resample a texture using radial distortion around an adjustable center.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
