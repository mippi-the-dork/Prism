#pragma once
#include "CoreMinimal.h"
#include "PrismNodeEnums.generated.h"

/** Compositing operations for Prism Layer Blend Modes. */
UENUM(BlueprintType)
enum class EPrismBlendMode : uint8
{
    Normal UMETA(DisplayName="Normal"),
    Multiply UMETA(DisplayName="Multiply"),
    Screen UMETA(DisplayName="Screen"),
    Add UMETA(DisplayName="Add"),
    Subtract UMETA(DisplayName="Subtract"),
    Overlay UMETA(DisplayName="Overlay"),
    Minimum UMETA(DisplayName="Minimum"),
    Maximum UMETA(DisplayName="Maximum")
};

/** The area of the mask used to create the outline. */
UENUM(BlueprintType)
enum class EPrismOutlineMode : uint8
{
    Outer UMETA(DisplayName="Outer"),
    Inner UMETA(DisplayName="Inner"),
    Centered UMETA(DisplayName="Centered")
};

/** Spatial gradient orientation. */
UENUM(BlueprintType)
enum class EPrismGradientDirection : uint8
{
    Horizontal UMETA(DisplayName="Horizontal (Left to Right)"),
    Vertical UMETA(DisplayName="Vertical (Bottom to Top)"),
    Radial UMETA(DisplayName="Radial (Center to Corners)"),
    Angular UMETA(DisplayName="Angular")
};

/** Procedural noise algorithm. */
UENUM(BlueprintType)
enum class EPrismNoiseType : uint8
{
    Value UMETA(DisplayName="Value Noise"),
    Fractal UMETA(DisplayName="Fractal Brownian Motion (fBm)"),
    Ridged UMETA(DisplayName="Ridged Fractal"),
    Billow UMETA(DisplayName="Billow Fractal")
};

/** Shape drawn inside each repeat cell. */
UENUM(BlueprintType)
enum class EPrismPatternShape : uint8
{
    Rectangle UMETA(DisplayName="Rectangle"),
    Circle UMETA(DisplayName="Circle"),
    Diamond UMETA(DisplayName="Diamond"),
    Hexagon UMETA(DisplayName="Hexagon"),
    RoundedRectangle UMETA(DisplayName="Rounded Rectangle"),
    Checkerboard UMETA(DisplayName="Checkerboard"),
    Brick UMETA(DisplayName="Brick Bond"),
    Cross UMETA(DisplayName="Cross")
};

UENUM(BlueprintType)
enum class EPrismCellDataMode : uint8
{
    RandomGrayscale UMETA(DisplayName="Random Grayscale"),
    RandomColor UMETA(DisplayName="Random Color"),
    CellID UMETA(DisplayName="Cell ID (Normalized)"),
    PositionX UMETA(DisplayName="Cell Position X"),
    PositionY UMETA(DisplayName="Cell Position Y")
};

UENUM(BlueprintType)
enum class EPrismStripeMode : uint8
{
    Horizontal UMETA(DisplayName="Horizontal Stripes"),
    Vertical UMETA(DisplayName="Vertical Stripes"),
    Checker UMETA(DisplayName="Checker"),
    Weave UMETA(DisplayName="Simple Weave")
};

/** Source channel for channel extraction and RGBA packing. */
UENUM(BlueprintType)
enum class EPrismChannel : uint8
{
    Red UMETA(DisplayName="Red"),
    Green UMETA(DisplayName="Green"),
    Blue UMETA(DisplayName="Blue"),
    Alpha UMETA(DisplayName="Alpha"),
    Luminance UMETA(DisplayName="Luminance")
};

/** Single-input swizzle sources for RGBA channel output. */
UENUM(BlueprintType)
enum class EPrismSwizzleChannel : uint8 { Red, Green, Blue, Alpha, Luminance, Zero, One };

/** Component-wise arithmetic and comparison on two image inputs. */
UENUM(BlueprintType)
enum class EPrismMathMode : uint8 { Add, Subtract, Multiply, Divide, Minimum, Maximum, Power, Difference, GreaterThan, LessThan };

/** Unary per-channel math; alpha passes through unchanged. */
UENUM(BlueprintType)
enum class EPrismUnaryMode : uint8
{
    Absolute, Negate, Reciprocal, Square, SquareRoot, Exponential, Logarithm,
    Sine, Cosine, Floor, Ceil, Fractional, Sign, Round, Power
};
/** How signed mathematical results are stored in an ordinary texture preview. */
UENUM(BlueprintType)
enum class EPrismMathEncoding : uint8
{
    Raw UMETA(DisplayName="Raw (Preserve Values)"),
    SignedToUnit UMETA(DisplayName="Signed -1..1 to 0..1"),
    Absolute UMETA(DisplayName="Absolute Magnitude")
};
/** RGB vector operations: scalar results are replicated across RGB; alpha passes through. */
UENUM(BlueprintType)
enum class EPrismVectorMode : uint8 { Dot, Distance, Length, Normalize, Cross, Reflect };
/** Binary mask composition; both inputs are evaluated as grayscale. */
UENUM(BlueprintType)
enum class EPrismMaskMode : uint8 { Union, Intersection, Subtract, Exclude, Add, Multiply, Screen, Overlay };

/** Explicit color-space encodings. These are transfer/conversion operations, not gamut/ICC management. */
UENUM(BlueprintType)
enum class EPrismColorSpaceMode : uint8 { LinearToSRGB, SRGBToLinear, RGBToHSV, HSVToRGB, RGBToHSL, HSLToRGB };
/** Two-input component-wise RGB math, alpha from A. */
UENUM(BlueprintType)
enum class EPrismExtendedMathMode : uint8 { Modulo, Atan2, Step, AbsoluteDifference, Average, GeometricMean, SignedPower, Hypotenuse, Equal, NotEqual };
/** Distance measured in normalized RGB or HSV space. */
UENUM(BlueprintType)
enum class EPrismColorDistanceMode : uint8 { RGBEuclidean, RGBMaximum, HSVEuclidean };
/** Coordinate outputs. */
UENUM(BlueprintType)
enum class EPrismCoordinateMode : uint8 { UV, CenteredUV, Radial, Angle, Polar };
