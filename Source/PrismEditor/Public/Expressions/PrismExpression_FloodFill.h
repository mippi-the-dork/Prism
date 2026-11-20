#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismMaskChannel.h"
#include "PrismExpression_FloodFill.generated.h"

UENUM()
enum class EPrismFloodFillChannel : uint8
{
    RandomGrayscale UMETA(DisplayName="Random Grayscale"),
    NormalizedIndex UMETA(DisplayName="Region Index"),
    PositionX UMETA(DisplayName="Position X"),
    PositionY UMETA(DisplayName="Position Y"),
    LocalGradientX UMETA(DisplayName="Local Gradient X"),
    LocalGradientY UMETA(DisplayName="Local Gradient Y"),
    AreaNormalized UMETA(DisplayName="Area"),
    CentroidX UMETA(DisplayName="Centroid X"),
    CentroidY UMETA(DisplayName="Centroid Y"),
    BoundingBoxWidth UMETA(DisplayName="Bounding Box Width"),
    BoundingBoxHeight UMETA(DisplayName="Bounding Box Height")
};

/** True full-image connected components; one stable value per connected region. */
UCLASS(meta=(DisplayName="Prism Flood Fill"))
class PRISMEDITOR_API UPrismExpression_FloodFill : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Threshold = 0.5f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismMaskChannel MaskChannel = EPrismMaskChannel::Luminance;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) bool bInvertMask = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) bool bEightConnected = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismFloodFillChannel Channel = EPrismFloodFillChannel::RandomGrayscale;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) int32 Seed = 0;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Flood Fill"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Exact connected regions with stable IDs and per-island data; global across tiles. GPU readback is required.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
};
