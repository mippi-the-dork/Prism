#pragma once

#include "CoreMinimal.h"

/** Independent CPU reference fixtures for the GPU parity harness.
 * These functions never call Prism's production transform implementation.
 * They provide gold values, not evidence that PrismOps.usf executed.
 */
namespace PrismGPUReference
{
    FLinearColor Unary(const FLinearColor& Source, int32 Mode, float Exponent, int32 Encoding);
    FLinearColor ColorDistanceMask(const FLinearColor& Source, const FLinearColor& Target,
        int32 Metric, float Tolerance, float Softness, bool bInvert);
    FVector2f VectorWarpUV(const FVector2f& UV, const FVector2f& Field, const FVector2f& Resolution,
        float StrengthPixels, bool bRepeat);
    FLinearColor SlopeBlurIdentity(const FLinearColor& Source);
}
