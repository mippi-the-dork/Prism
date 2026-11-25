#include "PrismImageAlgorithms.h"
#include "Async/ParallelFor.h"
#include "HAL/IConsoleManager.h"

// Keep a serial comparison mode for exact-pixel and performance A/B tests.
static TAutoConsoleVariable<int32> CVarPrismParallelDistance(
    TEXT("prism.FullImage.ParallelDistance"), 1,
    TEXT("1: parallel full-image distance scan lines for large images (default). 0: serial reference path."),
    ECVF_Default);

namespace PrismImagePrivate
{
    constexpr double InfiniteDistance = 1.0e12;

    // Felzenszwalb-Huttenlocher lower-envelope 1D squared Euclidean distance transform.
    void Distance1D(const TArray<double>& Source, int32 N, TArray<double>& Output,
        TArray<int32>& Sites, TArray<double>& Boundaries)
    {
        // Reuse scratch across all row and column passes. At 2048x2048 the
        // previous version allocated two dynamic arrays for every scan line.
        check(Sites.Num() >= N && Boundaries.Num() >= N + 1);
        if (Output.Num() != N) Output.SetNumUninitialized(N);
        int32 K = 0;
        Sites[0] = 0;
        Boundaries[0] = -InfiniteDistance;
        Boundaries[1] = InfiniteDistance;
        for (int32 Q = 1; Q < N; ++Q)
        {
            double Intersection = 0.0;
            while (true)
            {
                const int32 V = Sites[K];
                Intersection = ((Source[Q] + double(Q) * Q) - (Source[V] + double(V) * V)) / (2.0 * (Q - V));
                if (Intersection > Boundaries[K] || K == 0) break;
                --K;
            }
            if (Intersection <= Boundaries[K] && K == 0)
            {
                Sites[0] = Q;
                Boundaries[0] = -InfiniteDistance;
                Boundaries[1] = InfiniteDistance;
            }
            else
            {
                ++K;
                Sites[K] = Q;
                Boundaries[K] = Intersection;
                Boundaries[K + 1] = InfiniteDistance;
            }
        }
        K = 0;
        for (int32 Q = 0; Q < N; ++Q)
        {
            while (Boundaries[K + 1] < Q) ++K;
            const double Delta = double(Q - Sites[K]);
            Output[Q] = Delta * Delta + Source[Sites[K]];
        }
    }

    // Each task owns independent scratch arrays; all tasks write to disjoint
    // rows/columns. The 1D envelope math stays identical to the serial path.
    // Chunking avoids allocating one set of scratch arrays per scan line.
    void DistanceToClass(const TArray<uint8>& Mask, int32 Width, int32 Height,
        uint8 TargetClass, TArray<double>& OutSquared, bool bParallel)
    {
        TArray<double> Intermediate;
        Intermediate.SetNumUninitialized(Width * Height);
        OutSquared.SetNumUninitialized(Width * Height);
        constexpr int32 LinesPerTask = 32;
        const int32 MaxExtent = FMath::Max(Width, Height);

        auto ProcessRows = [&](int32 TaskIndex)
        {
            TArray<double> InputLine, OutputLine, Boundaries;
            TArray<int32> Sites;
            InputLine.SetNumUninitialized(MaxExtent);
            Sites.SetNumUninitialized(MaxExtent);
            Boundaries.SetNumUninitialized(MaxExtent + 1);
            const int32 End = FMath::Min(Height, (TaskIndex + 1) * LinesPerTask);
            for (int32 Y = TaskIndex * LinesPerTask; Y < End; ++Y)
            {
                for (int32 X = 0; X < Width; ++X)
                    InputLine[X] = ((Mask[Y * Width + X] != 0) == (TargetClass != 0))
                        ? 0.0 : InfiniteDistance;
                Distance1D(InputLine, Width, OutputLine, Sites, Boundaries);
                FMemory::Memcpy(Intermediate.GetData() + Y * Width, OutputLine.GetData(),
                    size_t(Width) * sizeof(double));
            }
        };
        const int32 RowTasks = (Height + LinesPerTask - 1) / LinesPerTask;
        if (bParallel)
            ParallelFor(RowTasks, ProcessRows);
        else
            for (int32 Task = 0; Task < RowTasks; ++Task) ProcessRows(Task);

        auto ProcessCols = [&](int32 TaskIndex)
        {
            TArray<double> InputLine, OutputLine, Boundaries;
            TArray<int32> Sites;
            InputLine.SetNumUninitialized(MaxExtent);
            Sites.SetNumUninitialized(MaxExtent);
            Boundaries.SetNumUninitialized(MaxExtent + 1);
            const int32 End = FMath::Min(Width, (TaskIndex + 1) * LinesPerTask);
            for (int32 X = TaskIndex * LinesPerTask; X < End; ++X)
            {
                for (int32 Y = 0; Y < Height; ++Y)
                    InputLine[Y] = Intermediate[Y * Width + X];
                Distance1D(InputLine, Height, OutputLine, Sites, Boundaries);
                for (int32 Y = 0; Y < Height; ++Y)
                    OutSquared[Y * Width + X] = OutputLine[Y];
            }
        };
        const int32 ColTasks = (Width + LinesPerTask - 1) / LinesPerTask;
        if (bParallel)
            ParallelFor(ColTasks, ProcessCols);
        else
            for (int32 Task = 0; Task < ColTasks; ++Task) ProcessCols(Task);
    }

}

bool FPrismImageAlgorithms::LabelRegions(const TArray<uint8>& BinaryMask, int32 Width, int32 Height,
    bool bEightConnected, TArray<int32>& OutLabels, int32& OutRegionCount)
{
    OutLabels.Reset();
    OutRegionCount = 0;
    if (Width <= 0 || Height <= 0 || int64(Width) * Height != BinaryMask.Num()) return false;
    const int32 Num = BinaryMask.Num();
    OutLabels.Init(0, Num);
    TArray<int32> Queue;
    Queue.Reserve(Num);
    constexpr int32 DX[8] = {-1, 1, 0, 0, -1, 1, -1, 1};
    constexpr int32 DY[8] = {0, 0, -1, 1, -1, -1, 1, 1};
    for (int32 Start = 0; Start < Num; ++Start)
    {
        if (!BinaryMask[Start] || OutLabels[Start]) continue;
        ++OutRegionCount;
        Queue.Reset();
        Queue.Add(Start);
        OutLabels[Start] = OutRegionCount;
        for (int32 Head = 0; Head < Queue.Num(); ++Head)
        {
            const int32 Index = Queue[Head];
            const int32 X = Index % Width, Y = Index / Width;
            for (int32 Direction = 0; Direction < (bEightConnected ? 8 : 4); ++Direction)
            {
                const int32 NX = X + DX[Direction], NY = Y + DY[Direction];
                if (NX < 0 || NX >= Width || NY < 0 || NY >= Height) continue;
                const int32 Neighbor = NY * Width + NX;
                if (!BinaryMask[Neighbor] || OutLabels[Neighbor]) continue;
                OutLabels[Neighbor] = OutRegionCount;
                Queue.Add(Neighbor);
            }
        }
    }
    return true;
}

bool FPrismImageAlgorithms::SignedEuclideanDistance(const TArray<uint8>& BinaryMask, int32 Width, int32 Height,
    TArray<float>& OutDistances)
{
    OutDistances.Reset();
    if (Width <= 0 || Height <= 0 || int64(Width) * Height != BinaryMask.Num()) return false;
    // A uniform mask has no opposite-class sites. Match the existing capped
    // signed-distance convention without four complete 1D transform passes.
    const uint8 FirstClass = BinaryMask[0] != 0 ? 1 : 0;
    bool bUniform = true;
    for (int32 Index = 1; Index < BinaryMask.Num(); ++Index)
    {
        if ((BinaryMask[Index] != 0) != (FirstClass != 0))
        {
            bUniform = false;
            break;
        }
    }
    if (bUniform)
    {
        const float Cap = FMath::Sqrt(float(Width) * Width + float(Height) * Height);
        OutDistances.Init(FirstClass ? Cap : -Cap, BinaryMask.Num());
        return true;
    }
    // Small images remain serial to avoid task dispatch overhead.
    const bool bParallel = CVarPrismParallelDistance.GetValueOnAnyThread() != 0 &&
        int64(Width) * Height >= 512ll * 512ll;
    TArray<double> ToBackground, ToForeground;
    PrismImagePrivate::DistanceToClass(BinaryMask, Width, Height, 0, ToBackground, bParallel);
    PrismImagePrivate::DistanceToClass(BinaryMask, Width, Height, 1, ToForeground, bParallel);
    const float Cap = FMath::Sqrt(float(Width) * Width + float(Height) * Height);
    OutDistances.SetNumUninitialized(BinaryMask.Num());
    for (int32 Index = 0; Index < BinaryMask.Num(); ++Index)
    {
        const bool bInside = BinaryMask[Index] != 0;
        const double Squared = bInside ? ToBackground[Index] : ToForeground[Index];
        const float D = Squared >= PrismImagePrivate::InfiniteDistance * 0.5 ? Cap : FMath::Sqrt(float(Squared));
        OutDistances[Index] = bInside ? D : -D;
    }
    return true;
}
