#pragma once
#include "CoreMinimal.h"
#include "Expressions/TG_Expression.h"
#include "TG_Texture.h"
#include "PrismMaskChannel.h"
#include "PrismExpression_Distance.generated.h"

UENUM()
enum class EPrismDistanceMode : uint8
{
    Signed UMETA(DisplayName="Signed (0.5 = Boundary)"),
    Unsigned UMETA(DisplayName="Unsigned (0 = Boundary)")
};

/** Exact full-image Euclidean distance. Reads the complete image asynchronously; GPU readback required. */
UCLASS(meta=(DisplayName="Prism Distance Transform"))
class PRISMEDITOR_API UPrismExpression_Distance : public UTG_Expression
{
    GENERATED_BODY()
public:
    TG_DECLARE_EXPRESSION(TG_Category::Filter);
    UPROPERTY(meta=(TGType="TG_Input", PinDisplayName="")) FTG_Texture Input;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="0", ClampMax="1")) float Threshold = 0.5f;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismMaskChannel MaskChannel = EPrismMaskChannel::Luminance;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) bool bInvertMask = false;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting", ClampMin="1", ClampMax="8192", UIMin="1", UIMax="1024")) int32 DistanceRangePixels = 128;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Setting")) EPrismDistanceMode Mode = EPrismDistanceMode::Signed;
    UPROPERTY(EditAnywhere, Category=NoCategory, meta=(TGType="TG_Output", PinDisplayName="")) FTG_Texture Output;
    virtual FTG_Name GetDefaultName() const override { return TEXT("Prism Distance Transform"); }
    virtual FText GetTooltipText() const override { return FText::FromString(TEXT("Full-image Euclidean distance, globally correct across TextureGraph tiles. Distance Range controls pixels mapped from the boundary toward black/white (signed) or white (unsigned). Threshold only changes hard masks when it crosses actual pixel values. GPU readback is required.")); }
    virtual void Evaluate(FTG_EvaluationContext* InContext) override;
private:
};
