#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_VectorMath.generated.h"
/** Treat RGB as 3D vectors. Dot/Distance/Length produce grayscale; Cross/Reflect can be negative, so use Signed result encoding to visualize them. */
UCLASS(meta=(DisplayName="Prism Vector Math"))
class PRISMEDITOR_API UPrismExpression_VectorMath : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Adjustment);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="B")) FTG_Texture InputB;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismVectorMode Mode = EPrismVectorMode::Dot;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Normalize both RGB input vectors before applying the selected operation. Normalize and Reflect also normalize internally where required.")) bool NormalizeInputs = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Raw keeps signed/unbounded mathematical results; Signed maps -1..1 to 0..1; Absolute removes the sign.")) EPrismMathEncoding ResultEncoding = EPrismMathEncoding::Raw;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Vector Math"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Treat RGB as 3D vectors. Dot/Distance/Length produce grayscale; Cross/Reflect can be negative, so use Signed result encoding to visualize them.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
