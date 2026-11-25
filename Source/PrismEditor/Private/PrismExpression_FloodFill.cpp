#include "Expressions/PrismExpression_FloodFill.h"
#include "PrismFullImage.h"
#include "TG_Node.h"
#include "TG_Pin.h"
FTG_SignaturePtr UPrismExpression_FloodFill::BuildSignatureDynamically() const
{
    // TextureGraph uses FTG_Argument::MetaDataMap["Alias"] for pin labels.
    // FProperty DisplayName metadata alone does not reach the graph's pin UI.
    FTG_Signature::FInit SignatureInit = GetSignatureInitArgsFromClass();
    for (FTG_Argument& Argument : SignatureInit.Arguments)
    {
        if (Argument.Name == FName(TEXT("bEightConnected")))
        {
            Argument.MetaDataMap.Add(FName(TEXT("Alias")), TEXT("Include Diagonal Neighbors"));
        }
    }
    return MakeShared<FTG_Signature>(SignatureInit);
}

bool UPrismExpression_FloodFill::RepairLegacyConnectivityPin(UTG_Pin* Pin)
{
    if (!Pin || Pin->GetArgumentName() != FName(TEXT("bEightConnected")))
        return false;
    // AliasName is a serialized field. Existing graph pins retain the old value
    // even after signature metadata changes. During graph PostLoad initialization,
    // update just the legacy default; preserve author-customized aliases and the
    // actual argument name so graph values/connections continue to deserialize.
    if (Pin->GetAliasName() != FName(TEXT("bEightConnected")) && !Pin->GetAliasName().IsNone())
        return false;
    Pin->SetAliasName(FName(TEXT("Include Diagonal Neighbors")));
    return true;
}

void UPrismExpression_FloodFill::Initialize()
{
    Super::Initialize();
    if (UTG_Node* Node = GetParentNode())
    {
        RepairLegacyConnectivityPin(Node->GetPin(FName(TEXT("bEightConnected"))));
    }
}

void UPrismExpression_FloodFill::Evaluate(FTG_EvaluationContext* InContext)
{
    Super::Evaluate(InContext);
    if (!Input) { Output = FTG_Texture::GetBlack(); return; }
    FPrismFullImageSettings Settings;
    Settings.Threshold = FMath::Clamp(Threshold, 0.0f, 1.0f);
    Settings.MaskChannel = MaskChannel;
    Settings.bInvertMask = bInvertMask;
    Settings.bEightConnected = bEightConnected;
    Settings.Seed = Seed;
    Settings.MinimumRegionPixels = FMath::Max(1, MinimumRegionPixels);
    Settings.Channel = static_cast<EPrismRegionChannel>(Channel);
    Output = FPrismFullImageTransform::Create(InContext->Cycle, Input, EPrismFullImageOp::FloodFill,
        Settings, InContext->TargetId);
}
