#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismExpression_Pixelate.generated.h"
/** Sample one pixel-center color per square block of output pixels. */
UCLASS(meta=(DisplayName="Prism Pixelate"))
class PRISMEDITOR_API UPrismExpression_Pixelate : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="1", ClampMax="128")) int32 BlockSize = 8;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Pixelate"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Sample one pixel-center color per square block of output pixels.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
