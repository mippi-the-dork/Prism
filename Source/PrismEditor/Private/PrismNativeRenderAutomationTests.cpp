// Alpha 70. These tests intentionally execute the native TextureGraph render task.
// Unlike the direct shader tests, this path includes TG evaluation, job dispatch,
// completion, output target materialization and an RHI readback.
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "TextureGraph.h"
#include "TG_Graph.h"
#include "TG_Node.h"
#include "Blueprint/TG_AsyncRenderTask.h"
#include "Expressions/Output/TG_Expression_Output.h"
#include "Expressions/PrismExpression_CoordinateField.h"
#include "Expressions/PrismExpression_UnaryMath.h"
#include "Expressions/PrismExpression_ColorDistanceMask.h"
#include "Expressions/PrismExpression_VectorFieldWarp.h"
#include "Expressions/PrismExpression_SlopeBlur.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/TextureRenderTarget.h"

namespace Prism70Native
{
    enum class EOperation { ColorDistance, Warp, SlopeBlur, ChainedUnary };

    static bool Connect(UTG_Graph& Graph, UTG_Node& Producer, UTG_Node& Consumer, const TCHAR* Input)
    {
        FTG_Name FromName(TEXT("Output"));
        FTG_Name ToName(Input);
        return Graph.Connect(Producer, FromName, Consumer, ToName);
    }

    static bool MakeAndRender(EOperation Operation, float Parameter, TArray<FLinearColor>& OutPixels,
        FIntPoint& OutSize, FString& OutDiagnostic)
    {
        OutPixels.Reset();
        OutSize = FIntPoint::ZeroValue;
        OutDiagnostic.Reset();
        // Use a valid package path for the native output naming and filename checks.
        // RF_Transient prevents fixture assets being saved to project content.
        static int32 FixtureSerial = 0;
        const FString PackagePath = FString::Printf(TEXT("/Game/PrismAutomation/NativeRender_%d"), ++FixtureSerial);
        UPackage* FixturePackage = CreatePackage(*PackagePath);
        UTextureGraph* Asset = NewObject<UTextureGraph>(FixturePackage, TEXT("PrismNativeGraph"), RF_Transient);
        if (!Asset) { OutDiagnostic = TEXT("Unable to allocate TextureGraph"); return false; }
        // Render tasks need this graph alive until all output blobs are finalized.
        Asset->AddToRoot();
        struct FRootScope
        {
            UTextureGraph* Graph;
            ~FRootScope() { if (Graph) Graph->RemoveFromRoot(); }
        } KeepAlive{Asset};
        Asset->Construct(TEXT("Prism70NativeProductionRender"));
        UTG_Graph* Graph = Asset->Graph();
        if (!Graph) { OutDiagnostic = TEXT("Construct returned a null native graph"); return false; }

        UTG_Node* Source = Graph->CreateExpressionNode(UPrismExpression_CoordinateField::StaticClass());
        UTG_Node* Effect = nullptr;
        if (Operation == EOperation::ColorDistance)
            Effect = Graph->CreateExpressionNode(UPrismExpression_ColorDistanceMask::StaticClass());
        else if (Operation == EOperation::Warp)
            Effect = Graph->CreateExpressionNode(UPrismExpression_VectorFieldWarp::StaticClass());
        else if (Operation == EOperation::SlopeBlur)
            Effect = Graph->CreateExpressionNode(UPrismExpression_SlopeBlur::StaticClass());
        else
            Effect = Graph->CreateExpressionNode(UPrismExpression_UnaryMath::StaticClass());
        UTG_Node* Second = Operation == EOperation::ChainedUnary
            ? Graph->CreateExpressionNode(UPrismExpression_UnaryMath::StaticClass()) : nullptr;
        UTG_Node* Output = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
        if (!Source || !Effect || !Output || (Operation == EOperation::ChainedUnary && !Second))
        {
            OutDiagnostic = TEXT("Native CreateExpressionNode failed"); return false;
        }
        // Name the native output explicitly; the engine validates the name when
        // resolving output filenames, even when the graph is test-only.
        if (UTG_Expression_Output* OutputExpression = Cast<UTG_Expression_Output>(Output->GetExpression()))
            OutputExpression->SetTitleName(FName(TEXT("PrismNativeResult")));
        if (!Connect(*Graph, *Source, *Effect, TEXT("Input")) ||
            (Second && !Connect(*Graph, *Effect, *Second, TEXT("Input"))) ||
            !Connect(*Graph, Second ? *Second : *Effect, *Output, TEXT("Source")))
        {
            OutDiagnostic = TEXT("Native Graph::Connect refused the Prism operation chain"); return false;
        }
        if (Operation == EOperation::Warp || Operation == EOperation::SlopeBlur)
        {
            UTG_Node* Field = Graph->CreateExpressionNode(UPrismExpression_CoordinateField::StaticClass());
            if (Field && Operation == EOperation::SlopeBlur)
            {
                if (auto* Height = Cast<UPrismExpression_CoordinateField>(Field->GetExpression()))
                    Height->Mode = EPrismCoordinateMode::Radial;
            }
            if (!Field || !Connect(*Graph, *Field, *Effect, TEXT("InputB")))
            {
                OutDiagnostic = TEXT("Native secondary image edge could not be connected"); return false;
            }
        }

        if (Operation == EOperation::ColorDistance)
        {
            auto* E = Cast<UPrismExpression_ColorDistanceMask>(Effect->GetExpression());
            if (!E) return false;
            E->TargetColor = FLinearColor(0.25f, 0.50f, 0.0f, 1.0f);
            E->Tolerance = FMath::Clamp(Parameter, 0.f, 1.f);
            E->Softness = 0.12f;
        }
        else if (Operation == EOperation::Warp)
        {
            auto* E = Cast<UPrismExpression_VectorFieldWarp>(Effect->GetExpression());
            if (!E) return false;
            E->StrengthPixels = Parameter;
            E->Repeat = false;
        }
        else if (Operation == EOperation::SlopeBlur)
        {
            auto* E = Cast<UPrismExpression_SlopeBlur>(Effect->GetExpression());
            if (!E) return false;
            E->StrengthPixels = Parameter;
            E->Samples = 4;
            // The old UV ramp was sub-texel after finite-precision output
            // quantization. A radial field plus full sensitivity produces a
            // measurable gradient-driven change in the native output.
            E->SlopeSensitivity = 128.f;
        }
        else
        {
            auto* E = Cast<UPrismExpression_UnaryMath>(Effect->GetExpression());
            if (!E) return false;
            E->Mode = EPrismUnaryMode::Absolute;
            auto* Chained = Second ? Cast<UPrismExpression_UnaryMath>(Second->GetExpression()) : nullptr;
            if (!Chained) return false;
            Chained->Mode = EPrismUnaryMode::Power;
            Chained->Parameter = Parameter;
        }

        Asset->Initialize();
        UTG_AsyncRenderTask* Task = UTG_AsyncRenderTask::TG_AsyncRenderTask(Asset);
        if (!Task) { OutDiagnostic = TEXT("Native TextureGraph async render factory returned null"); return false; }
        Task->AddToRoot();
        struct FTaskRootScope
        {
            UTG_AsyncRenderTask* Value;
            ~FTaskRootScope() { if (Value) Value->RemoveFromRoot(); }
        } KeepTask{Task};
        // This is the ENGINE's blocking render/completion API. No editor tick polling,
        // fabricated job results or direct validation-only shader execution.
        const TArray<UTextureRenderTarget2D*>& Targets = Task->ActivateBlocking(JobBatchPtr{});
        if (Targets.IsEmpty())
        {
            OutDiagnostic = TEXT("Native render completed with no output targets"); return false;
        }
        // A constructed TextureGraph can also contain its original default output.
        // Select the actual nonconstant Prism result instead of accidentally verifying
        // that unrelated default output.
        int32 BestRangeIndex = INDEX_NONE;
        float BestRange = -1.f;
        for (int32 I = 0; I < Targets.Num(); ++I)
        {
            UTextureRenderTarget2D* RT = Targets[I];
            if (!RT || RT->SizeX <= 1 || RT->SizeY <= 1) continue;
            FTextureRenderTargetResource* Resource = RT->GameThread_GetRenderTargetResource();
            if (!Resource) continue;
            TArray<FLinearColor> Pixels;
            if (!Resource->ReadLinearColorPixels(Pixels) || Pixels.Num() != RT->SizeX * RT->SizeY) continue;
            float MinR = FLT_MAX, MaxR = -FLT_MAX, MinG = FLT_MAX, MaxG = -FLT_MAX;
            bool bFinite = true;
            for (const FLinearColor& C : Pixels)
            {
                if (!FMath::IsFinite(C.R) || !FMath::IsFinite(C.G) ||
                    !FMath::IsFinite(C.B) || !FMath::IsFinite(C.A)) { bFinite = false; break; }
                MinR = FMath::Min(MinR, C.R); MaxR = FMath::Max(MaxR, C.R);
                MinG = FMath::Min(MinG, C.G); MaxG = FMath::Max(MaxG, C.G);
            }
            if (!bFinite) { OutDiagnostic = TEXT("GPU output contains nonfinite channel values"); return false; }
            const float Range = FMath::Max(MaxR - MinR, MaxG - MinG);
            if (Range > BestRange)
            {
                BestRange = Range;
                BestRangeIndex = I;
                OutPixels = MoveTemp(Pixels);
                OutSize = FIntPoint(RT->SizeX, RT->SizeY);
            }
        }
        if (BestRangeIndex == INDEX_NONE)
        {
            OutDiagnostic = TEXT("No GPU output render target could be read back"); return false;
        }
        if (BestRange < 0.02f)
        {
            OutDiagnostic = FString::Printf(TEXT("Native render returned only constant outputs (max channel range %.6f)"), BestRange);
            return false;
        }
        return true;
    }

    static bool Compare(FAutomationTestBase& Test, EOperation Op, const TCHAR* Name,
        float A, float B, float MinimumDifference)
    {
        TArray<FLinearColor> PixelsA, PixelsB;
        FIntPoint SizeA, SizeB;
        FString Diagnostic;
        if (!MakeAndRender(Op, A, PixelsA, SizeA, Diagnostic))
        {
            Test.AddError(FString::Printf(TEXT("%s initial native render: %s"), Name, *Diagnostic)); return false;
        }
        if (!MakeAndRender(Op, B, PixelsB, SizeB, Diagnostic))
        {
            Test.AddError(FString::Printf(TEXT("%s changed native render: %s"), Name, *Diagnostic)); return false;
        }
        if (SizeA != SizeB || PixelsA.Num() != PixelsB.Num())
        {
            Test.AddError(FString::Printf(TEXT("%s native output size changed: %dx%d vs %dx%d"),
                Name, SizeA.X, SizeA.Y, SizeB.X, SizeB.Y)); return false;
        }
        double Sum = 0.0;
        int32 Changed = 0;
        for (int32 I = 0; I < PixelsA.Num(); ++I)
        {
            const FLinearColor& X = PixelsA[I];
            const FLinearColor& Y = PixelsB[I];
            const float Difference = FMath::Max(FMath::Abs(X.R-Y.R),
                FMath::Max(FMath::Abs(X.G-Y.G), FMath::Abs(X.B-Y.B)));
            Sum += Difference;
            if (Difference > MinimumDifference) ++Changed;
        }
        const double MeanDifference = Sum / FMath::Max(1, PixelsA.Num());
        UE_LOG(LogTemp, Display, TEXT("Prism70 native %s: %dx%d, pixels=%d, changed=%d, mean_difference=%.6f"),
            Name, SizeA.X, SizeA.Y, PixelsA.Num(), Changed, MeanDifference);
        if (Changed == 0)
        {
            Test.AddError(FString::Printf(TEXT("%s native output did not respond to its node parameter (mean diff %.6f)"),
                Name, MeanDifference));
            return false;
        }
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism70NativeColor,
    "Prism.Integration.NativeRender.ColorDistanceOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism70NativeColor::RunTest(const FString&)
{
    return Prism70Native::Compare(*this, Prism70Native::EOperation::ColorDistance,
        TEXT("ColorDistance"), 0.05f, 0.42f, 0.05f);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism70NativeWarp,
    "Prism.Integration.NativeRender.VectorWarpOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism70NativeWarp::RunTest(const FString&)
{
    return Prism70Native::Compare(*this, Prism70Native::EOperation::Warp,
        TEXT("VectorWarp"), 0.f, 60.f, 0.008f);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism70NativeSlope,
    "Prism.Integration.NativeRender.SlopeBlurOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism70NativeSlope::RunTest(const FString&)
{
    return Prism70Native::Compare(*this, Prism70Native::EOperation::SlopeBlur,
        TEXT("SlopeBlur"), 0.f, 128.f, 0.003f);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism70NativeUnary,
    "Prism.Integration.NativeRender.UnaryMathOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism70NativeUnary::RunTest(const FString&)
{
    return Prism70Native::Compare(*this, Prism70Native::EOperation::ChainedUnary,
        TEXT("UnaryMath"), 1.f, 2.f, 0.02f);
}
#endif
