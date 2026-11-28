#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_VectorFieldWarp.generated.h"
/** Warp an image using the RG displacement field of a second texture; neutral is 0.5, 0.5. */
UCLASS(meta=(DisplayName="Prism Vector Field Warp"))
class PRISMEDITOR_API UPrismExpression_VectorFieldWarp : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="B")) FTG_Texture InputB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-256", UIMax="256", ToolTip="Maximum displacement in output pixels for each axis")) float StrengthPixels = 16.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Repeat = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Nearest = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Vector Field Warp"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Warp an image using the RG displacement field of a second texture; neutral is 0.5, 0.5.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
