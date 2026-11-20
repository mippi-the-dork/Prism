#pragma once
#include "CoreMinimal.h"
#include "PrismMaskChannel.generated.h"

/** Select which source channel produces the binary region mask for full-image operations. */
UENUM()
enum class EPrismMaskChannel : uint8
{
    Luminance UMETA(DisplayName="Luminance (RGB)"),
    Red UMETA(DisplayName="Red"),
    Green UMETA(DisplayName="Green"),
    Blue UMETA(DisplayName="Blue"),
    Alpha UMETA(DisplayName="Alpha")
};
