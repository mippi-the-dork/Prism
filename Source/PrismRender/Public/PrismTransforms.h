#pragma once
#include "CoreMinimal.h"
#include "Job/Job.h"
#include "Model/Mix/MixUpdateCycle.h"
#include "Data/TiledBlob.h"


/** Supported image operations. Distance/Flood Fill have documented finite search radii. */
enum class EPrismOp : uint8 { Distance, Curve, GradientMap, FloodFill, Sharpen, HighPass, Posterize, SoftThreshold, LevelsRemap, ClampRange, InvertChannels, EdgeOutline, SobelNormal, Emboss, BevelLighting, LocalContrast, BlendModes, GammaCorrection, Morphology, MaskOutline, NormalBlend, NormalNormalize, NormalInvert, DynamicGradient, DirectionalWarp, HeightBlend, TileSeamPreview, CurveAsset, GradientAsset, GradientGenerator, CurveGenerator, NoiseGenerator, PatternGenerator, PatternSampler, CellData, StripeWeave, ChannelPack, ChannelExtract, BrightnessContrast, HueSaturation, UVTransform, Pixelate, OrderedDither, ColorKey, ChannelShuffle, MathCombine, CompareSelect, ColorRemap, RadialWarp, MultiColorMask, UnaryMath, RangeMap, SmoothstepMask, VectorMath, MaskCombine, PolarWarp, ColorSpace, MathExtended, ColorDistanceMask, VectorFieldWarp, CoordinateField, SlopeBlur };

// Shader/PrismOps.usf dispatches on these numeric IDs. Never renumber existing operations.
static_assert(static_cast<uint8>(EPrismOp::StripeWeave) == 35, "Preserve legacy operation IDs");
static_assert(static_cast<uint8>(EPrismOp::ChannelPack) == 36, "Alpha 58 shader mapping changed");
static_assert(static_cast<uint8>(EPrismOp::ColorKey) == 43, "Alpha 58 shader mapping changed");

static_assert(static_cast<uint8>(EPrismOp::MultiColorMask) == 49, "Alpha59 operation IDs are append-only");

static_assert(static_cast<uint8>(EPrismOp::UnaryMath) == 50 && static_cast<uint8>(EPrismOp::PolarWarp) == 55, "Alpha60 shader IDs must be append-only");

static_assert(static_cast<uint8>(EPrismOp::ColorSpace) == 56 && static_cast<uint8>(EPrismOp::CoordinateField) == 60, "Alpha62 operation IDs must be append-only");

static_assert(static_cast<uint8>(EPrismOp::SlopeBlur) == 61, "Alpha63 new operation ID must be append-only");

struct FPrismOpSettings
{
    float Radius = 8.0f;
    float Threshold = 0.5f;
    float Strength = 1.0f;
    float Amount = 6.0f;
    FLinearColor A = FLinearColor::Black;
    FLinearColor B = FLinearColor(0.333f, 0.333f, 0.333f, 1);
    FLinearColor C = FLinearColor(0.667f, 0.667f, 0.667f, 1);
    FLinearColor D = FLinearColor::White;
    FLinearColor Samples[8] = { FLinearColor::Black, FLinearColor(0.14f,0.14f,0.14f), FLinearColor(0.28f,0.28f,0.28f), FLinearColor(0.42f,0.42f,0.42f), FLinearColor(0.57f,0.57f,0.57f), FLinearColor(0.71f,0.71f,0.71f), FLinearColor(0.85f,0.85f,0.85f), FLinearColor::White };
};

class PRISMRENDER_API FPrismTransforms
{
public:
    static TiledBlobPtr Create(EPrismOp Op, MixUpdateCyclePtr Cycle, BufferDescriptor DesiredDesc,
        TiledBlobPtr Input, const FPrismOpSettings& Settings, int32 TargetId, TiledBlobPtr InputB = nullptr,
        TiledBlobPtr InputC = nullptr, TiledBlobPtr InputD = nullptr, TiledBlobPtr InputE = nullptr);
};
