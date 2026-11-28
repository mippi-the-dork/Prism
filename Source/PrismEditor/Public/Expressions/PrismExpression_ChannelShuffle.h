#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_ChannelShuffle.generated.h"
/** Reorder source RGBA channels, including luminance or constants. */
UCLASS(meta=(DisplayName="Prism Channel Shuffle"))
class PRISMEDITOR_API UPrismExpression_ChannelShuffle : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismSwizzleChannel Red = EPrismSwizzleChannel::Red;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismSwizzleChannel Green = EPrismSwizzleChannel::Green;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismSwizzleChannel Blue = EPrismSwizzleChannel::Blue;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismSwizzleChannel Alpha = EPrismSwizzleChannel::Alpha;

    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Channel Shuffle"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Reorder source RGBA channels, including luminance or constants.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
