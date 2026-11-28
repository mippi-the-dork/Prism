#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_ChannelExtract.generated.h"
/** Extract one source channel (R, G, B, A or luminance) as a grayscale mask. */
UCLASS(meta=(DisplayName="Prism Channel Extract"))
class PRISMEDITOR_API UPrismExpression_ChannelExtract : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismChannel Channel = EPrismChannel::Luminance;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) bool Invert = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Channel Extract"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Extract one source channel (R, G, B, A or luminance) as a grayscale mask.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
