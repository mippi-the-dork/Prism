#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_ColorSpace.generated.h"
/** Convert between linear RGB, sRGB, HSV, and HSL coordinate color encodings. */
UCLASS(meta=(DisplayName="Prism Color Space"))
class PRISMEDITOR_API UPrismExpression_ColorSpace : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismColorSpaceMode Mode = EPrismColorSpaceMode::LinearToSRGB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Clamp RGB or HSV/HSL input to 0..1 before conversion")) bool ClampInput = true;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Color Space"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Convert between linear RGB, sRGB, HSV, and HSL coordinate color encodings.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
