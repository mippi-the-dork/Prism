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
    BoundingBoxHeight UMETA(DisplayName="Bounding Box Height"),
    BoundingBoxFillRatio UMETA(DisplayName="Bounding Box Fill Ratio"),
    AspectRatio UMETA(DisplayName="Aspect Ratio"),
    PerimeterNormalized UMETA(DisplayName="Perimeter"),
    Compactness UMETA(DisplayName="Compactness"),
    DistanceToCentroid UMETA(DisplayName="Distance to Centroid"),
    RadialGradient UMETA(DisplayName="Radial Gradient"),
    RandomColor UMETA(DisplayName="Random Color", ToolTip="Stable random RGB color per island. Seed changes the colors, not connectivity."),
    RegionBoundary UMETA(DisplayName="Region Boundary", ToolTip="White along the one-pixel inside edge of each island."),
    RegionInterior UMETA(DisplayName="Region Interior", ToolTip="White in island pixels that do not touch the island edge."),
    TouchesCanvasEdge UMETA(DisplayName="Touches Canvas Edge", ToolTip="White for all pixels in islands touching the image boundary."),
    InverseRadialGradient UMETA(DisplayName="Inverse Radial Gradient", ToolTip="Bright at each island centroid, darker toward its outer bounds.")
};

/** True full-image connected components; one stable value per connected region. */
UCLASS(meta=(DisplayName="Prism Flood Fill"))
class PRISMEDITOR_API UPrismExpression_FloodFill : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_DYNAMIC_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Threshold = 0.5f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismMaskChannel MaskChannel = EPrismMaskChannel::Luminance;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) bool bInvertMask = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", DisplayName="Include Diagonal Neighbors", Alias="Include Diagonal Neighbors", ToolTip="Off: only edge-touching pixels connect (4-way). On: corner-touching pixels also connect (8-way).")) bool bEightConnected = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="1", ClampMax="16777216", DisplayName="Minimum Region Pixels", ToolTip="Ignore islands smaller than this many pixels. Removed pixels output black; remaining region IDs are compacted.")) int32 MinimumRegionPixels = 1;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Selects which region statistic or gradient to write as grayscale. Seed affects Random Grayscale and Random Color only.")) EPrismFloodFillChannel Channel = EPrismFloodFillChannel::RandomGrayscale;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ToolTip="Deterministic random seed. Only affects Random Grayscale and Random Color.")) int32 Seed = 0;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Flood Fill"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Exact connected regions with stable IDs and per-island data; global across tiles. GPU readback is required.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
    /** Repairs the saved display alias without renaming the serialized argument. Public for native migration regression tests. */
    static bool RepairLegacyConnectivityPin(class UTG_Pin* Pin);
private:
protected:
    virtual void Initialize() override;
};
