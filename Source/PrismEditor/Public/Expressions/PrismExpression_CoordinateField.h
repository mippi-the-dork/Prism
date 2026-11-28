#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismNodeEnums.h"
#include "PrismExpression_CoordinateField.generated.h"
/** Generate normalized UV, centered radial distance, or polar angle as texture channels. */
UCLASS(meta=(DisplayName="Prism Coordinate Field"))
class PRISMEDITOR_API UPrismExpression_CoordinateField : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Procedural);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismCoordinateMode Mode = EPrismCoordinateMode::UV;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-2", UIMax="2")) float CenterX = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", UIMin="-2", UIMax="2")) float CenterY = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0.0001", ClampMax="64")) float Scale = 1.f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Coordinate Field"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Generate normalized UV, centered radial distance, or polar angle as texture channels.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
