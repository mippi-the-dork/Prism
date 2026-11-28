#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_ColorDistanceMask.generated.h"
/** Compute a grayscale distance-to-color mask in RGB or HSV space. Hue is circular. */
UCLASS(meta=(DisplayName="Prism Color Distance Mask"))
class PRISMEDITOR_API UPrismExpression_ColorDistanceMask : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) FLinearColor TargetColor = FLinearColor::Red;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismColorDistanceMode Metric = EPrismColorDistanceMode::RGBEuclidean;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Tolerance = 0.1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Softness = 0.05f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Invert = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Color Distance Mask"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Compute a grayscale distance-to-color mask in RGB or HSV space. Hue is circular.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
