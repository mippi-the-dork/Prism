#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismExpression_SlopeBlur.generated.h"
/** Multi-sample downhill color blur guided by a height texture. Flat height is identity. */
UCLASS(meta=(DisplayName="Prism Slope Blur"))
class PRISMEDITOR_API UPrismExpression_SlopeBlur : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="Height")) FTG_Texture InputB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="256", UIMin="0", UIMax="64", ToolTip="Maximum downhill displacement measured in output pixels")) float StrengthPixels = 12.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="1", ClampMax="8", UIMin="1", UIMax="8", ToolTip="Number of height-guided blur samples (1 to 8)")) int32 Samples = 4;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="128", UIMin="0", UIMax="32", ToolTip="Scales the height gradient response; zero disables displacement")) float SlopeSensitivity = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Repeat displacement coordinates instead of clamping to texture edges")) bool Repeat = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Slope Blur"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Blur color along the downhill gradient of a connected height texture. Flat height is unchanged. Up to eight samples.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
