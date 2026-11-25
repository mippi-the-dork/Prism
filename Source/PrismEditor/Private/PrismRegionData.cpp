#include "PrismImageAlgorithms.h"

namespace
{
    float StableRegionRandom(int32 Region, int32 Seed)
    {
        // Integer hash makes region randomization stable independent of thread order.
        uint32 V = static_cast<uint32>(Region) * 0x9E3779B9u + static_cast<uint32>(Seed);
        V ^= V >> 16;
        V *= 0x7FEB352Du;
        V ^= V >> 15;
        V *= 0x846CA68Bu;
        V ^= V >> 16;
        return float(V & 0x00FFFFFFu) / float(0x00FFFFFFu);
    }
}

bool FPrismRegionData::Measure(const TArray<int32>& Labels, int32 Width, int32 Height,
    TArray<FPrismRegionStats>& OutStats)
{
    OutStats.Reset();
    if (Width <= 0 || Height <= 0 || int64(Width) * Height != Labels.Num()) return false;
    int32 MaxLabel = 0;
    for (int32 Label : Labels)
    {
        // A connected-component label can never exceed the number of pixels.
        // Reject invalid inputs before allocating one element per label.
        if (Label < 0 || Label > Labels.Num()) return false;
        MaxLabel = FMath::Max(MaxLabel, Label);
    }
    OutStats.SetNum(MaxLabel + 1);
    TArray<double> SumX, SumY;
    SumX.Init(0.0, MaxLabel + 1);
    SumY.Init(0.0, MaxLabel + 1);
    for (int32 Label = 1; Label <= MaxLabel; ++Label)
    {
        FPrismRegionStats& Stat = OutStats[Label];
        Stat.Label = Label;
        Stat.MinX = Width;
        Stat.MinY = Height;
        Stat.MaxX = -1;
        Stat.MaxY = -1;
    }
    for (int32 Y = 0; Y < Height; ++Y)
    {
        for (int32 X = 0; X < Width; ++X)
        {
            const int32 Label = Labels[Y * Width + X];
            if (Label == 0) continue;
            FPrismRegionStats& Stat = OutStats[Label];
            ++Stat.PixelCount;
            if (X == 0 || Y == 0 || X + 1 == Width || Y + 1 == Height)
                Stat.bTouchesCanvasEdge = true;
            // 4-edge perimeter, independent of the connectivity rule used to label islands.
            const int32 Index = Y * Width + X;
            if (X == 0 || Labels[Index - 1] != Label) ++Stat.PerimeterEdges;
            if (X + 1 == Width || Labels[Index + 1] != Label) ++Stat.PerimeterEdges;
            if (Y == 0 || Labels[Index - Width] != Label) ++Stat.PerimeterEdges;
            if (Y + 1 == Height || Labels[Index + Width] != Label) ++Stat.PerimeterEdges;
            Stat.MinX = FMath::Min(Stat.MinX, X);
            Stat.MinY = FMath::Min(Stat.MinY, Y);
            Stat.MaxX = FMath::Max(Stat.MaxX, X);
            Stat.MaxY = FMath::Max(Stat.MaxY, Y);
            SumX[Label] += X + 0.5;
            SumY[Label] += Y + 0.5;
        }
    }
    for (int32 Label = 1; Label <= MaxLabel; ++Label)
    {
        FPrismRegionStats& Stat = OutStats[Label];
        if (!Stat.PixelCount) return false; // sparse IDs are not a valid region map
        Stat.CentroidX = SumX[Label] / Stat.PixelCount;
        Stat.CentroidY = SumY[Label] / Stat.PixelCount;
    }
    return true;
}

bool FPrismRegionData::Generate(const TArray<int32>& Labels, int32 Width, int32 Height,
    EPrismRegionChannel Channel, int32 Seed, TArray<float>& OutValues)
{
    OutValues.Reset();
    TArray<FPrismRegionStats> Stats;
    if (!Measure(Labels, Width, Height, Stats)) return false;
    const int32 MaxLabel = Stats.Num() - 1;
    OutValues.SetNumZeroed(Labels.Num());
    for (int32 Y = 0; Y < Height; ++Y)
    {
        for (int32 X = 0; X < Width; ++X)
        {
            const int32 Index = Y * Width + X;
            const int32 Label = Labels[Index];
            if (Label == 0) continue;
            const FPrismRegionStats& Stat = Stats[Label];
            float Value = 0.0f;
            switch (Channel)
            {
                case EPrismRegionChannel::RandomGrayscale: Value = StableRegionRandom(Label, Seed); break;
                case EPrismRegionChannel::NormalizedIndex: Value = float(Label) / FMath::Max(MaxLabel, 1); break;
                case EPrismRegionChannel::PositionX: Value = (float(Stat.MinX + Stat.MaxX) * 0.5f + 0.5f) / Width; break;
                case EPrismRegionChannel::PositionY: Value = (float(Stat.MinY + Stat.MaxY) * 0.5f + 0.5f) / Height; break;
                case EPrismRegionChannel::LocalGradientX: Value = (float(X - Stat.MinX) + 0.5f) / (Stat.MaxX - Stat.MinX + 1); break;
                case EPrismRegionChannel::LocalGradientY: Value = (float(Y - Stat.MinY) + 0.5f) / (Stat.MaxY - Stat.MinY + 1); break;
                case EPrismRegionChannel::AreaNormalized: Value = float(Stat.PixelCount) / float(Width * Height); break;
                case EPrismRegionChannel::CentroidX: Value = float(Stat.CentroidX / Width); break;
                case EPrismRegionChannel::CentroidY: Value = float(Stat.CentroidY / Height); break;
                case EPrismRegionChannel::BoundingBoxWidth: Value = float(Stat.MaxX - Stat.MinX + 1) / Width; break;
                case EPrismRegionChannel::BoundingBoxHeight: Value = float(Stat.MaxY - Stat.MinY + 1) / Height; break;
                case EPrismRegionChannel::BoundingBoxFillRatio:
                    Value = float(Stat.PixelCount) / float((Stat.MaxX - Stat.MinX + 1) * (Stat.MaxY - Stat.MinY + 1)); break;
                case EPrismRegionChannel::AspectRatio:
                    Value = float(Stat.MaxX - Stat.MinX + 1) /
                        float((Stat.MaxX - Stat.MinX + 1) + (Stat.MaxY - Stat.MinY + 1)); break;
                case EPrismRegionChannel::PerimeterNormalized:
                    Value = float(Stat.PerimeterEdges) / float(2 * (Width + Height)); break;
                case EPrismRegionChannel::Compactness:
                    Value = FMath::Clamp(float(4.0 * UE_PI * Stat.PixelCount /
                        (double(Stat.PerimeterEdges) * Stat.PerimeterEdges)), 0.0f, 1.0f); break;
                case EPrismRegionChannel::DistanceToCentroid:
                {
                    const double DX = X + 0.5 - Stat.CentroidX, DY = Y + 0.5 - Stat.CentroidY;
                    const double Diagonal = FMath::Sqrt(double(Width) * Width + double(Height) * Height);
                    Value = float(FMath::Sqrt(DX * DX + DY * DY) / Diagonal);
                    break;
                }
                case EPrismRegionChannel::RegionBoundary:
                case EPrismRegionChannel::RegionInterior:
                {
                    const bool bBoundary = X == 0 || Y == 0 || X + 1 == Width || Y + 1 == Height
                        || Labels[Index - 1] != Label || Labels[Index + 1] != Label
                        || Labels[Index - Width] != Label || Labels[Index + Width] != Label;
                    Value = (Channel == EPrismRegionChannel::RegionBoundary) ? (bBoundary ? 1.0f : 0.0f)
                        : (bBoundary ? 0.0f : 1.0f);
                    break;
                }
                case EPrismRegionChannel::TouchesCanvasEdge:
                    Value = Stat.bTouchesCanvasEdge ? 1.0f : 0.0f; break;
                case EPrismRegionChannel::RandomColor:
                    Value = StableRegionRandom(Label, Seed); break;
                case EPrismRegionChannel::InverseRadialGradient:
                case EPrismRegionChannel::RadialGradient:
                {
                    const double DX = X + 0.5 - Stat.CentroidX, DY = Y + 0.5 - Stat.CentroidY;
                    const double Radius = FMath::Sqrt(double(Stat.MaxX - Stat.MinX + 1) * (Stat.MaxX - Stat.MinX + 1)
                        + double(Stat.MaxY - Stat.MinY + 1) * (Stat.MaxY - Stat.MinY + 1)) * 0.5;
                    Value = FMath::Clamp(float(FMath::Sqrt(DX * DX + DY * DY) / FMath::Max(Radius, 0.5)), 0.0f, 1.0f);
                    if (Channel == EPrismRegionChannel::InverseRadialGradient) Value = 1.0f - Value;
                    break;
                }
                default: return false;
            }
            OutValues[Index] = FMath::Clamp(Value, 0.0f, 1.0f);
        }
    }
    return true;
}

bool FPrismRegionData::FilterSmallRegions(TArray<int32>& InOutLabels, int32 Width, int32 Height,
    int32 MinimumRegionPixels, int32& OutRegionCount)
{
    OutRegionCount = 0;
    if (Width <= 0 || Height <= 0 || int64(Width) * Height != InOutLabels.Num()
        || MinimumRegionPixels < 1) return false;
    int32 MaxLabel = 0;
    for (const int32 Label : InOutLabels)
    {
        if (Label < 0 || Label > InOutLabels.Num()) return false;
        MaxLabel = FMath::Max(MaxLabel, Label);
    }
    TArray<int32> Counts;
    Counts.Init(0, MaxLabel + 1);
    for (const int32 Label : InOutLabels) if (Label > 0) ++Counts[Label];
    TArray<int32> Remap;
    Remap.Init(0, MaxLabel + 1);
    // IDs remain deterministic and dense, even when an earlier island is removed.
    for (int32 Label = 1; Label <= MaxLabel; ++Label)
        if (Counts[Label] >= MinimumRegionPixels) Remap[Label] = ++OutRegionCount;
    for (int32& Label : InOutLabels) Label = Remap[Label];
    return true;
}

bool FPrismRegionData::GenerateFromMask(const TArray<uint8>& BinaryMask, int32 Width, int32 Height,
    bool bEightConnected, EPrismRegionChannel Channel, int32 Seed,
    TArray<float>& OutValues, int32& OutRegionCount, int32 MinimumRegionPixels)
{
    OutValues.Reset();
    OutRegionCount = 0;
    TArray<int32> Labels;
    if (!FPrismImageAlgorithms::LabelRegions(BinaryMask, Width, Height,
        bEightConnected, Labels, OutRegionCount)) return false;
    if (!FilterSmallRegions(Labels, Width, Height, MinimumRegionPixels, OutRegionCount)) return false;
    if (!Generate(Labels, Width, Height, Channel, Seed, OutValues))
    {
        OutValues.Reset();
        OutRegionCount = 0;
        return false;
    }
    return true;
}


bool FPrismRegionData::GenerateColor(const TArray<int32>& Labels, int32 Width, int32 Height,
    EPrismRegionChannel Channel, int32 Seed, TArray<FLinearColor>& OutColors)
{
    OutColors.Reset();
    if (Channel != EPrismRegionChannel::RandomColor)
    {
        TArray<float> Values;
        if (!Generate(Labels, Width, Height, Channel, Seed, Values)) return false;
        OutColors.SetNumUninitialized(Values.Num());
        for (int32 I = 0; I < Values.Num(); ++I)
            OutColors[I] = FLinearColor(Values[I], Values[I], Values[I], 1.0f);
        return true;
    }
    TArray<FPrismRegionStats> Stats;
    if (!Measure(Labels, Width, Height, Stats)) return false;
    OutColors.SetNumUninitialized(Labels.Num());
    TArray<FLinearColor> Palette;
    Palette.SetNum(Stats.Num());
    Palette[0] = FLinearColor::Black;
    for (int32 Label = 1; Label < Palette.Num(); ++Label)
        Palette[Label] = FLinearColor(
            StableRegionRandom(Label * 3, Seed),
            StableRegionRandom(Label * 3 + 1, Seed),
            StableRegionRandom(Label * 3 + 2, Seed), 1.0f);
    for (int32 I = 0; I < Labels.Num(); ++I)
        OutColors[I] = Palette[Labels[I]];
    return true;
}

bool FPrismRegionData::GenerateColorFromMask(const TArray<uint8>& BinaryMask, int32 Width, int32 Height,
    bool bEightConnected, EPrismRegionChannel Channel, int32 Seed,
    TArray<FLinearColor>& OutColors, int32& OutRegionCount, int32 MinimumRegionPixels)
{
    OutColors.Reset();
    OutRegionCount = 0;
    TArray<int32> Labels;
    if (!FPrismImageAlgorithms::LabelRegions(BinaryMask, Width, Height,
        bEightConnected, Labels, OutRegionCount)) return false;
    if (!FilterSmallRegions(Labels, Width, Height, MinimumRegionPixels, OutRegionCount)) return false;
    if (!GenerateColor(Labels, Width, Height, Channel, Seed, OutColors))
    {
        OutColors.Reset();
        OutRegionCount = 0;
        return false;
    }
    return true;
}
