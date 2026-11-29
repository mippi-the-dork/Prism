#include "PrismGPUReferenceFixtures.h"

namespace
{
    float SmoothStep(float A, float B, float X)
    {
        const float T = FMath::Clamp((X - A) / FMath::Max(B - A, 0.00001f), 0.f, 1.f);
        return T * T * (3.f - 2.f * T);
    }
    FVector3f RGBToHSV(const FLinearColor& C)
    {
        const float R = FMath::Clamp(C.R, 0.f, 1.f);
        const float G = FMath::Clamp(C.G, 0.f, 1.f);
        const float B = FMath::Clamp(C.B, 0.f, 1.f);
        const float Hi = FMath::Max3(R, G, B);
        const float Lo = FMath::Min3(R, G, B);
        const float D = Hi - Lo;
        float Hue = 0.f;
        if (D > 0.0000001f)
        {
            if (Hi == R) Hue = (G - B) / D;
            else if (Hi == G) Hue = 2.f + (B - R) / D;
            else Hue = 4.f + (R - G) / D;
            Hue = FMath::Frac(Hue / 6.f + 1.f);
        }
        return FVector3f(Hue, Hi > 0.0000001f ? D / Hi : 0.f, Hi);
    }
    float UnaryChannel(float X, int32 Mode, float Exponent)
    {
        switch (FMath::Clamp(Mode, 0, 14))
        {
        case 0: return FMath::Abs(X);
        case 1: return -X;
        case 2: return (X < 0.f ? -1.f : 1.f) / FMath::Max(FMath::Abs(X), 0.00001f);
        case 3: return X * X;
        case 4: return FMath::Sqrt(FMath::Max(0.f, X));
        case 5: return FMath::Exp(FMath::Clamp(X, -30.f, 30.f));
        case 6: return FMath::Loge(FMath::Max(X, 0.00001f));
        case 7: return FMath::Sin(X);
        case 8: return FMath::Cos(X);
        case 9: return FMath::FloorToFloat(X);
        case 10: return FMath::CeilToFloat(X);
        case 11: return X - FMath::FloorToFloat(X);
        case 12: return X > 0.f ? 1.f : (X < 0.f ? -1.f : 0.f);
        case 13: return FMath::FloorToFloat(X + 0.5f);
        default: return FMath::Pow(FMath::Max(X, Exponent < 0.f ? 0.00001f : 0.f), Exponent);
        }
    }
}

FLinearColor PrismGPUReference::Unary(const FLinearColor& Source, int32 Mode, float Exponent, int32 Encoding)
{
    const float ClampedExponent = FMath::Clamp(Exponent, -8.f, 8.f);
    auto Channel = [Mode, ClampedExponent, Encoding](float X)
    {
        float Y = UnaryChannel(X, Mode, ClampedExponent);
        if (Encoding == 1) Y = Y * 0.5f + 0.5f;
        else if (Encoding == 2) Y = FMath::Abs(Y);
        return Y;
    };
    return FLinearColor(Channel(Source.R), Channel(Source.G), Channel(Source.B), Source.A);
}

FLinearColor PrismGPUReference::ColorDistanceMask(const FLinearColor& Source, const FLinearColor& Target,
    int32 Metric, float Tolerance, float Softness, bool bInvert)
{
    float Distance = 0.f;
    if (Metric == 0)
    {
        const float DR = Source.R - Target.R, DG = Source.G - Target.G, DB = Source.B - Target.B;
        Distance = FMath::Sqrt(DR * DR + DG * DG + DB * DB) / 1.73205080757f;
    }
    else if (Metric == 1)
    {
        Distance = FMath::Max3(FMath::Abs(Source.R - Target.R), FMath::Abs(Source.G - Target.G), FMath::Abs(Source.B - Target.B));
    }
    else
    {
        const FVector3f A = RGBToHSV(Source), B = RGBToHSV(Target);
        const float Delta = FMath::Abs(A.X - B.X);
        const float H = FMath::Min(Delta, 1.f - Delta) * 2.f;
        Distance = FMath::Sqrt(H * H + FMath::Square(A.Y - B.Y) + FMath::Square(A.Z - B.Z)) / 1.73205080757f;
    }
    const float T = FMath::Clamp(Tolerance, 0.f, 1.f);
    const float S = FMath::Clamp(Softness, 0.f, 1.f);
    float Mask = 1.f - SmoothStep(T, FMath::Max(T + 0.00001f, T + S), Distance);
    if (bInvert) Mask = 1.f - Mask;
    return FLinearColor(Mask, Mask, Mask, 1.f);
}

FVector2f PrismGPUReference::VectorWarpUV(const FVector2f& UV, const FVector2f& Field,
    const FVector2f& Resolution, float StrengthPixels, bool bRepeat)
{
    const float Strength = FMath::Clamp(StrengthPixels, -1024.f, 1024.f);
    const FVector2f D = (Field - FVector2f(0.5f, 0.5f)) * (2.f * Strength);
    FVector2f P = UV + FVector2f(D.X / FMath::Max(Resolution.X, 1.f), D.Y / FMath::Max(Resolution.Y, 1.f));
    if (bRepeat) P = FVector2f(P.X - FMath::FloorToFloat(P.X), P.Y - FMath::FloorToFloat(P.Y));
    else P = FVector2f(FMath::Clamp(P.X, 0.f, 1.f), FMath::Clamp(P.Y, 0.f, 1.f));
    return P;
}

FLinearColor PrismGPUReference::SlopeBlurIdentity(const FLinearColor& Source)
{
    // For zero strength or flat height gradient the shader's source sampling is identical.
    return Source;
}
