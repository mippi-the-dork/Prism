#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_ChannelPack.generated.h"
/** Pack four input textures into RGBA using independently selectable source channels. */
UCLASS(meta=(DisplayName="Prism Channel Pack"))
class PRISMEDITOR_API UPrismExpression_ChannelPack : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="Red")) FTG_Texture Red;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="Green")) FTG_Texture Green;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="Blue")) FTG_Texture Blue;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="Alpha")) FTG_Texture Alpha;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismChannel RedChannel = EPrismChannel::Red;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismChannel GreenChannel = EPrismChannel::Red;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismChannel BlueChannel = EPrismChannel::Red;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismChannel AlphaChannel = EPrismChannel::Alpha;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Channel Pack"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Pack four input textures into RGBA using independently selectable source channels.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
