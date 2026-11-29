#pragma once
#include "CoreMinimal.h"

/** Direct HLSL numerical validation using Prism's production unary function.
 * Does not exercise TextureGraph's graph evaluation or tiled-blob scheduler. */
class PRISMRENDER_API FPrismDirectGPUValidation
{
public:
    enum class EReferenceOperation : uint8 { ColorDistanceMask, VectorWarpUV, SlopeStepUV };
    /** Evaluates the SAME HLSL helpers used by production TextureGraph operations 58/59/61. */
    static bool RenderReference(EReferenceOperation Operation, const FLinearColor& Source,
        const FLinearColor& Target, const FVector4f& UVField, const FVector4f& Options,
        const FVector4f& ResolutionAndSlope, TArray<FLinearColor>& Pixels, FString& Error);
    enum class EImageOperation : uint8 { ColorDistanceMask, VectorWarp, SlopeBlur };
    /** Executes actual image sampling with separate GPU-generated source and field textures. */
    static bool RenderImage(EImageOperation Operation, int32 SourceFixture, int32 FieldFixture,
        const FVector4f& Options, const FLinearColor& TargetColor,
        FIntPoint Size, TArray<FLinearColor>& Pixels, FString& Error);
    static bool RenderUnary(const FLinearColor& Source, int32 Mode, float Exponent,
        int32 Encoding, TArray<FLinearColor>& Pixels, FString& Error);
};
