#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_UnaryMath.generated.h"
/** Apply a mathematical function to RGB channels. Signed and out-of-range results may clip in LDR previews; Result Encoding controls visualization. */
UCLASS(meta=(DisplayName="Prism Unary Math"))
class PRISMEDITOR_API UPrismExpression_UnaryMath : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismUnaryMode Mode = EPrismUnaryMode::Absolute;
    /** Used only by Power. Other operations have no additional numerical argument. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", Alias="Power Exponent", PinDisplayName="Power Exponent", UIMin="-8", UIMax="8", EditCondition="Mode == EPrismUnaryMode::Power", DisplayName="Power Exponent", ToolTip="Exponent for Power mode only. All other modes ignore this setting.")) float Parameter = 2.0f;
    /** Raw results can be negative or exceed 1. Preview-friendly encoding is optional. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Raw keeps mathematical values; Signed maps -1..1 into 0..1; Absolute removes the sign. Alpha passes through.")) EPrismMathEncoding ResultEncoding = EPrismMathEncoding::Raw;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Unary Math"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Apply a mathematical function to RGB channels. Signed and out-of-range results may clip in LDR previews; Result Encoding controls visualization.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
