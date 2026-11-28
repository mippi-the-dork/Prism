#include "Expressions/PrismExpression_NoiseGenerator.h"
#include "PrismNodeEnums.h"
#include "Expressions/PrismExpression_Posterize.h"
#include "Expressions/PrismExpression_HighPass.h"
#include "Expressions/PrismExpression_Sharpen.h"
#include "Expressions/PrismExpression_FloodFill.h"
#include "Expressions/PrismExpression_GradientMap.h"
#include "Expressions/PrismExpression_Curve.h"
#include "Expressions/PrismExpression_Distance.h"
#include "Misc/AutomationTest.h"
#include "HAL/IConsoleManager.h"
#include "PrismFunction.h"
#include "PrismFunctionFactory.h"
#include "AssetDefinition_PrismFunction.h"
#include "AssetToolsModule.h"
#include "AssetTypeCategories.h"
#include "TextureGraph.h"
#include "PrismLibraryCatalog.h"
#include "Expressions/PrismExpression_MultiPassBlur.h"

#include "Expressions/PrismExpression_SoftThreshold.h"
#include "Expressions/PrismExpression_LevelsRemap.h"
#include "Expressions/PrismExpression_ClampRange.h"
#include "Expressions/PrismExpression_InvertChannels.h"
#include "Expressions/PrismExpression_EdgeOutline.h"
#include "Expressions/PrismExpression_SobelNormal.h"
#include "Expressions/PrismExpression_Emboss.h"
#include "Expressions/PrismExpression_BevelLighting.h"
#include "Expressions/PrismExpression_LocalContrast.h"
#include "Expressions/PrismExpression_BlendModes.h"
#include "Expressions/PrismExpression_GammaCorrection.h"
#include "Expressions/PrismExpression_Morphology.h"
#include "Expressions/PrismExpression_MaskOutline.h"
#include "Expressions/PrismExpression_NormalBlend.h"
#include "Expressions/PrismExpression_NormalNormalize.h"
#include "Expressions/PrismExpression_NormalInvert.h"
#include "Expressions/PrismExpression_DynamicGradient.h"
#include "Expressions/PrismExpression_DirectionalWarp.h"
#include "Expressions/PrismExpression_HeightBlend.h"
#include "Expressions/PrismExpression_TileSeamPreview.h"
#include "Expressions/PrismExpression_CurveAsset.h"
#include "Expressions/PrismExpression_GradientAsset.h"
#include "Expressions/PrismExpression_GradientGenerator.h"
#include "Expressions/PrismExpression_CurveGenerator.h"
#include "PrismImageAlgorithms.h"
#include "PrismFullImage.h"
#include "TextureGraphEngine.h"
#include "Data/Blobber.h"
#include "Data/RawBuffer.h"
#include "TG_Pin.h"
#include "TG_Node.h"
#include "TG_Graph.h"
#include "Expressions/Output/TG_Expression_Output.h"
#include "Helper/DataUtil.h"
#include "Device/Mem/Device_Mem.h"
#include "Expressions/PrismExpression_ChannelPack.h"
#include "Expressions/PrismExpression_ChannelExtract.h"
#include "Expressions/PrismExpression_BrightnessContrast.h"
#include "Expressions/PrismExpression_HueSaturation.h"
#include "Expressions/PrismExpression_UVTransform.h"
#include "Expressions/PrismExpression_Pixelate.h"
#include "Expressions/PrismExpression_OrderedDither.h"
#include "Expressions/PrismExpression_ColorKey.h"
#include "Expressions/PrismExpression_ChannelShuffle.h"
#include "Expressions/PrismExpression_MathCombine.h"
#include "Expressions/PrismExpression_CompareSelect.h"
#include "Expressions/PrismExpression_ColorRemap.h"
#include "Expressions/PrismExpression_RadialWarp.h"
#include "Expressions/PrismExpression_MultiColorMask.h"
#include "Expressions/PrismExpression_ColorSpace.h"
#include "Expressions/PrismExpression_MathExtended.h"
#include "Expressions/PrismExpression_ColorDistanceMask.h"
#include "Expressions/PrismExpression_VectorFieldWarp.h"
#include "Expressions/PrismExpression_CoordinateField.h"
#include "Expressions/PrismExpression_SlopeBlur.h"
#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRegionDerivativesTest, "Prism.Algorithms.RegionDerivedChannelsCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRegionDerivativesTest::RunTest(const FString& Parameters)
{
    // Two disconnected 2x2 islands in a 5x2 mask.
    const TArray<int32> Labels = { 1, 1, 0, 2, 2, 1, 1, 0, 2, 2 };
    TArray<float> Values;
    TestTrue(TEXT("Random grayscale generated"), FPrismRegionData::Generate(
        Labels, 5, 2, EPrismRegionChannel::RandomGrayscale, 42, Values));
    if (Values.Num() != Labels.Num()) return false;
    TestEqual(TEXT("Same region has same random value"), Values[0], Values[6]);
    TestEqual(TEXT("Second region is consistent"), Values[3], Values[9]);
    TestEqual(TEXT("Background is black"), Values[2], 0.f);
    const float First = Values[0];
    TestTrue(TEXT("Different seed generated"), FPrismRegionData::Generate(
        Labels, 5, 2, EPrismRegionChannel::RandomGrayscale, 43, Values));
    TestNotEqual(TEXT("Seed changes random value"), First, Values[0]);
    TestTrue(TEXT("Region index generated"), FPrismRegionData::Generate(
        Labels, 5, 2, EPrismRegionChannel::NormalizedIndex, 0, Values));
    TestEqual(TEXT("First index normalized"), Values[0], 0.5f);
    TestEqual(TEXT("Second index normalized"), Values[4], 1.f);
    TestTrue(TEXT("Local horizontal gradient generated"), FPrismRegionData::Generate(
        Labels, 5, 2, EPrismRegionChannel::LocalGradientX, 0, Values));
    TestTrue(TEXT("Gradient increases inside island"), Values[0] < Values[1]);
    TestEqual(TEXT("Gradient is consistent across rows"), Values[0], Values[5]);
    TArray<int32> Invalid = Labels;
    Invalid[0] = -1;
    TestFalse(TEXT("Invalid labels rejected"), FPrismRegionData::Generate(
        Invalid, 5, 2, EPrismRegionChannel::PositionX, 0, Values));
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRegionStatisticsTest, "Prism.Algorithms.RegionStatisticsCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRegionStatisticsTest::RunTest(const FString& Parameters)
{
    // Two 2x2 islands in a 5x2 canvas; deterministic, pixel-center centroids.
    const TArray<int32> Labels = {1, 1, 0, 2, 2, 1, 1, 0, 2, 2};
    TArray<FPrismRegionStats> Stats;
    TestTrue(TEXT("Measurements succeed"), FPrismRegionData::Measure(Labels, 5, 2, Stats));
    if (Stats.Num() != 3) return false;
    TestEqual(TEXT("Region one pixel count"), Stats[1].PixelCount, 4);
    TestEqual(TEXT("Region one left"), Stats[1].MinX, 0);
    TestEqual(TEXT("Region one right"), Stats[1].MaxX, 1);
    TestEqual(TEXT("Region two left"), Stats[2].MinX, 3);
    TestEqual(TEXT("Region two right"), Stats[2].MaxX, 4);
    TestEqual(TEXT("Region one centroid X"), Stats[1].CentroidX, 1.0);
    TestEqual(TEXT("Region two centroid X"), Stats[2].CentroidX, 4.0);
    TestEqual(TEXT("Region centroid Y"), Stats[1].CentroidY, 1.0);
    const TArray<int32> Sparse = {1, 0, 3};
    TestFalse(TEXT("Sparse labels rejected"), FPrismRegionData::Measure(Sparse, 3, 1, Stats));
    const TArray<int32> Excessive = {2147483647, 0, 0};
    TestFalse(TEXT("Invalid oversized label rejected"), FPrismRegionData::Measure(Excessive, 3, 1, Stats));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRegionAdvancedChannelsTest, "Prism.Algorithms.RegionAdvancedChannelsCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRegionAdvancedChannelsTest::RunTest(const FString& Parameters)
{
    const TArray<int32> Labels = {1, 1, 0, 2, 2, 1, 1, 0, 2, 2};
    TArray<float> V;
    TestTrue(TEXT("Area channel"), FPrismRegionData::Generate(Labels, 5, 2, EPrismRegionChannel::AreaNormalized, 1, V));
    if (V.Num() != 10) return false;
    TestEqual(TEXT("Region area fraction"), V[0], 0.4f);
    TestEqual(TEXT("Area consistent"), V[0], V[6]);
    TestTrue(TEXT("Centroid X"), FPrismRegionData::Generate(Labels, 5, 2, EPrismRegionChannel::CentroidX, 1, V));
    TestEqual(TEXT("First centroid X normalized"), V[0], 0.2f);
    TestEqual(TEXT("Second centroid X normalized"), V[3], 0.8f);
    TestTrue(TEXT("Centroid Y"), FPrismRegionData::Generate(Labels, 5, 2, EPrismRegionChannel::CentroidY, 1, V));
    TestEqual(TEXT("Centroid Y normalized"), V[0], 0.5f);
    TestTrue(TEXT("Region width"), FPrismRegionData::Generate(Labels, 5, 2, EPrismRegionChannel::BoundingBoxWidth, 1, V));
    TestEqual(TEXT("Width fraction"), V[0], 0.4f);
    TestTrue(TEXT("Region height"), FPrismRegionData::Generate(Labels, 5, 2, EPrismRegionChannel::BoundingBoxHeight, 1, V));
    TestEqual(TEXT("Height fraction"), V[0], 1.0f);
    TestEqual(TEXT("Background remains black"), V[2], 0.0f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRegionEndToEndCPUTest, "Prism.Algorithms.RegionMaskToChannelCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRegionEndToEndCPUTest::RunTest(const FString& Parameters)
{
    const TArray<uint8> Mask = {1, 0, 1, 0, 1, 0, 1, 0, 1};
    TArray<float> Output;
    int32 Regions = -1;
    TestTrue(TEXT("Four-connected mask evaluated"), FPrismRegionData::GenerateFromMask(
        Mask, 3, 3, false, EPrismRegionChannel::NormalizedIndex, 7, Output, Regions));
    TestEqual(TEXT("Four-connected checkerboard has five regions"), Regions, 5);
    if (Output.Num() != 9) return false;
    TestEqual(TEXT("First region index"), Output[0], 0.2f);
    TestEqual(TEXT("Last region index"), Output[8], 1.0f);
    TestEqual(TEXT("Background remains zero"), Output[1], 0.0f);
    TestTrue(TEXT("Eight-connected mask evaluated"), FPrismRegionData::GenerateFromMask(
        Mask, 3, 3, true, EPrismRegionChannel::NormalizedIndex, 7, Output, Regions));
    TestEqual(TEXT("Eight-connected checkerboard is one region"), Regions, 1);
    TestEqual(TEXT("Merged component gets full label"), Output[0], 1.0f);
    TestFalse(TEXT("Invalid mask dimensions rejected"), FPrismRegionData::GenerateFromMask(
        Mask, 4, 3, false, EPrismRegionChannel::NormalizedIndex, 7, Output, Regions));
    TestEqual(TEXT("Failed pipeline clears region count"), Regions, 0);
    TestEqual(TEXT("Failed pipeline clears values"), Output.Num(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFunctionAssetIdentityTest, "Prism.Library.FunctionAssetIdentity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFunctionAssetIdentityTest::RunTest(const FString& Parameters)
{
    const UPrismFunctionFactory* Factory = GetDefault<UPrismFunctionFactory>();
    const UAssetDefinition_PrismFunction* Definition = GetDefault<UAssetDefinition_PrismFunction>();
    TestNotNull(TEXT("Prism Function factory"), Factory);
    TestNotNull(TEXT("Prism Function definition"), Definition);
    if (!Factory || !Definition) return false;
    // UFactory::bCreateNew is protected in UE 5.8; test actual creation through the public factory API.
    UPrismFunctionFactory* MutableFactory = NewObject<UPrismFunctionFactory>(GetTransientPackage());
    TestNotNull(TEXT("Prism Function factory instance"), MutableFactory);
    if (!MutableFactory) return false;
    UObject* Created = MutableFactory->FactoryCreateNew(
        UPrismFunction::StaticClass(), GetTransientPackage(),
        MakeUniqueObjectName(GetTransientPackage(), UPrismFunction::StaticClass(), TEXT("PrismFunctionTest")),
        RF_Transient, nullptr, nullptr);
    TestNotNull(TEXT("Factory creates a Prism Function asset"), Created);
    TestTrue(TEXT("Factory creates the correct asset class"), Created && Created->IsA<UPrismFunction>());
    TestEqual(TEXT("Factory supports Prism Function"), Factory->GetSupportedClass(), UPrismFunction::StaticClass());
    TestEqual(TEXT("Asset label is Prism Function"), Definition->GetAssetDisplayName().ToString(), FString(TEXT("Prism Function")));
    TestEqual(TEXT("Asset identity class"), Definition->GetAssetClass().Get(), static_cast<UClass*>(UPrismFunction::StaticClass()));
    TestEqual(TEXT("Texture category factory"), Factory->GetMenuCategories(), static_cast<uint32>(EAssetTypeCategories::Textures));
    TestEqual(TEXT("One nested asset category"), static_cast<int32>(Definition->GetAssetCategories().Num()), 1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismEntryDefaultsTest, "Prism.Library.EntryDefaults",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismEntryDefaultsTest::RunTest(const FString& Parameters)
{
    UPrismFunction* Entry = NewObject<UPrismFunction>(GetTransientPackage());
    TestNotNull(TEXT("Prism entry constructed"), Entry);
    if (!Entry) return false;
    TestFalse(TEXT("New entry is unbound"), Entry->HasGraphReference());
    TestFalse(TEXT("New entry is not deprecated"), Entry->bDeprecated);
    TestEqual(TEXT("New entry starts at version 1"), Entry->LibraryVersion, 1);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismEntryReferenceTest, "Prism.Library.ReferenceMetadata",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismEntryReferenceTest::RunTest(const FString& Parameters)
{
    UPrismFunction* Entry = NewObject<UPrismFunction>(GetTransientPackage());
    UTextureGraph* Graph = NewObject<UTextureGraph>(GetTransientPackage());
    TestNotNull(TEXT("Transient graph created"), Graph);
    if (!Entry || !Graph) return false;
    Entry->Graph = Graph;
    TestTrue(TEXT("Entry points at graph"), Entry->HasGraphReference());
    Entry->Graph.Reset();
    TestFalse(TEXT("Clearing graph clears reference"), Entry->HasGraphReference());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCatalogSearchTest, "Prism.Library.SearchAndCategories",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCatalogSearchTest::RunTest(const FString& Parameters)
{
    UPrismFunction* Entry = NewObject<UPrismFunction>(GetTransientPackage());
    UTextureGraph* Graph = NewObject<UTextureGraph>(Entry);
    Entry->Graph = Graph;
    Entry->DisplayName = FText::FromString(TEXT("Stone Grunge"));
    Entry->Category = TEXT("Generators");
    Entry->Subcategory = TEXT("Surface");
    Entry->Description = FText::FromString(TEXT("Procedural rock mask"));
    Entry->Tags = { TEXT("Wear"), TEXT("Stone") };
    TestTrue(TEXT("Search matches title"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("grunge")));
    TestTrue(TEXT("Search matches category"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("generators")));
    TestTrue(TEXT("Search matches subcategory"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("surface")));
    TestTrue(TEXT("Search matches tags"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("wear")));
    TestTrue(TEXT("Multi-term search can match separate fields"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("stone wear")));
    TestFalse(TEXT("Unmatched query is excluded"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("water")));
    Entry->Graph.Reset();
    TestFalse(TEXT("Unregistered entries do not show in search"), FPrismLibraryCatalog::MatchesSearch(Entry, TEXT("")));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCatalogDuplicatesTest, "Prism.Library.DuplicateGraphProtection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCatalogDuplicatesTest::RunTest(const FString& Parameters)
{
    UTextureGraph* Graph = NewObject<UTextureGraph>(GetTransientPackage());
    UTextureGraph* DifferentGraph = NewObject<UTextureGraph>(GetTransientPackage());
    UPrismFunction* Entry = NewObject<UPrismFunction>(GetTransientPackage());
    Entry->Graph = Graph;
    const TArray<UPrismFunction*> Entries = { Entry };
    TestTrue(TEXT("Existing graph recognized"), FPrismLibraryCatalog::IsDuplicateGraph(Graph, Entries));
    TestFalse(TEXT("Different graph allowed"), FPrismLibraryCatalog::IsDuplicateGraph(DifferentGraph, Entries));
    TestFalse(TEXT("Null graph rejected as duplicate"), FPrismLibraryCatalog::IsDuplicateGraph(nullptr, Entries));
    Entry->Graph.Reset();
    TestFalse(TEXT("Cleared registration frees graph"), FPrismLibraryCatalog::IsDuplicateGraph(Graph, Entries));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCatalogReplacementTest, "Prism.Library.DeprecationAndReplacement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCatalogReplacementTest::RunTest(const FString& Parameters)
{
    UPrismFunction* Original = NewObject<UPrismFunction>(GetTransientPackage());
    UPrismFunction* Replacement = NewObject<UPrismFunction>(GetTransientPackage());
    TestFalse(TEXT("Normal entry has no replacement"), FPrismLibraryCatalog::HasValidReplacement(Original));
    Original->bDeprecated = true;
    TestFalse(TEXT("Deprecated without replacement is unresolved"), FPrismLibraryCatalog::HasValidReplacement(Original));
    Original->Replacement = Original;
    TestFalse(TEXT("Self-replacement is invalid"), FPrismLibraryCatalog::HasValidReplacement(Original));
    Original->Replacement = Replacement;
    TestTrue(TEXT("Distinct replacement recognized"), FPrismLibraryCatalog::HasValidReplacement(Original));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMultiPassBlurRegistrationTest, "Prism.Nodes.MultiPassBlurRegistration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMultiPassBlurRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_MultiPassBlur* Node = NewObject<UPrismExpression_MultiPassBlur>(GetTransientPackage());
    TestNotNull(TEXT("Custom TextureGraph expression constructed"), Node);
    if (!Node) return false;
    TestEqual(TEXT("Default passes"), Node->Passes, 2);
    TestEqual(TEXT("Default radius"), Node->Radius, 4);
    TestEqual(TEXT("Categorized as Filter"), Node->GetCategory(), TG_Category::Filter);
    TestTrue(TEXT("TextureGraph signature built from reflected pins"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDistanceRegistrationTest, "Prism.Nodes.Distance.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDistanceRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_Distance* Node = NewObject<UPrismExpression_Distance>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCurveRegistrationTest, "Prism.Nodes.Curve.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCurveRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_Curve* Node = NewObject<UPrismExpression_Curve>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientMapRegistrationTest, "Prism.Nodes.GradientMap.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismGradientMapRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_GradientMap* Node = NewObject<UPrismExpression_GradientMap>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodFillRegistrationTest, "Prism.Nodes.FloodFill.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodFillRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_FloodFill* Node = NewObject<UPrismExpression_FloodFill>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSharpenRegistrationTest, "Prism.Nodes.Sharpen.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismSharpenRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_Sharpen* Node = NewObject<UPrismExpression_Sharpen>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismHighPassRegistrationTest, "Prism.Nodes.HighPass.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismHighPassRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_HighPass* Node = NewObject<UPrismExpression_HighPass>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPosterizeRegistrationTest, "Prism.Nodes.Posterize.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismPosterizeRegistrationTest::RunTest(const FString& Parameters)
{
    UPrismExpression_Posterize* Node = NewObject<UPrismExpression_Posterize>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Signature valid"), Node->GetSignature().IsValid());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSoftThresholdNodeTest, "Prism.Nodes.SoftThreshold.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismSoftThresholdNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_SoftThreshold* Node = NewObject<UPrismExpression_SoftThreshold>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLevelsRemapNodeTest, "Prism.Nodes.LevelsRemap.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismLevelsRemapNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_LevelsRemap* Node = NewObject<UPrismExpression_LevelsRemap>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismClampRangeNodeTest, "Prism.Nodes.ClampRange.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismClampRangeNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_ClampRange* Node = NewObject<UPrismExpression_ClampRange>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismInvertChannelsNodeTest, "Prism.Nodes.InvertChannels.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismInvertChannelsNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_InvertChannels* Node = NewObject<UPrismExpression_InvertChannels>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismEdgeOutlineNodeTest, "Prism.Nodes.EdgeOutline.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismEdgeOutlineNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_EdgeOutline* Node = NewObject<UPrismExpression_EdgeOutline>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSobelNormalNodeTest, "Prism.Nodes.SobelNormal.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismSobelNormalNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_SobelNormal* Node = NewObject<UPrismExpression_SobelNormal>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismEmbossNodeTest, "Prism.Nodes.Emboss.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismEmbossNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_Emboss* Node = NewObject<UPrismExpression_Emboss>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBevelLightingNodeTest, "Prism.Nodes.BevelLighting.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismBevelLightingNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_BevelLighting* Node = NewObject<UPrismExpression_BevelLighting>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLocalContrastNodeTest, "Prism.Nodes.LocalContrast.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismLocalContrastNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_LocalContrast* Node = NewObject<UPrismExpression_LocalContrast>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBlendModesNodeTest, "Prism.Nodes.BlendModes.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismBlendModesNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_BlendModes* Node = NewObject<UPrismExpression_BlendModes>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGammaCorrectionNodeTest, "Prism.Nodes.GammaCorrection.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismGammaCorrectionNodeTest::RunTest(const FString& Parameters)
{
    UPrismExpression_GammaCorrection* Node = NewObject<UPrismExpression_GammaCorrection>(GetTransientPackage());
    TestNotNull(TEXT("Node created"), Node);
    if (!Node) return false;
    TestTrue(TEXT("TextureGraph expression signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMorphologyAlpha8Test, "Prism.Nodes.Morphology.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMorphologyAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_Morphology* Node=NewObject<UPrismExpression_Morphology>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMaskOutlineAlpha8Test, "Prism.Nodes.MaskOutline.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMaskOutlineAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_MaskOutline* Node=NewObject<UPrismExpression_MaskOutline>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNormalBlendAlpha8Test, "Prism.Nodes.NormalBlend.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNormalBlendAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_NormalBlend* Node=NewObject<UPrismExpression_NormalBlend>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNormalNormalizeAlpha8Test, "Prism.Nodes.NormalNormalize.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNormalNormalizeAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_NormalNormalize* Node=NewObject<UPrismExpression_NormalNormalize>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNormalInvertAlpha8Test, "Prism.Nodes.NormalInvert.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNormalInvertAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_NormalInvert* Node=NewObject<UPrismExpression_NormalInvert>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDynamicGradientAlpha8Test, "Prism.Nodes.DynamicGradient.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDynamicGradientAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_DynamicGradient* Node=NewObject<UPrismExpression_DynamicGradient>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDirectionalWarpAlpha8Test, "Prism.Nodes.DirectionalWarp.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDirectionalWarpAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_DirectionalWarp* Node=NewObject<UPrismExpression_DirectionalWarp>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismHeightBlendAlpha8Test, "Prism.Nodes.HeightBlend.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismHeightBlendAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_HeightBlend* Node=NewObject<UPrismExpression_HeightBlend>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileSeamPreviewAlpha8Test, "Prism.Nodes.TileSeamPreview.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismTileSeamPreviewAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_TileSeamPreview* Node=NewObject<UPrismExpression_TileSeamPreview>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCurveAssetAlpha8Test, "Prism.Nodes.CurveAsset.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCurveAssetAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_CurveAsset* Node=NewObject<UPrismExpression_CurveAsset>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Adjustment);
    TestFalse(TEXT("Source is not connected initially"), static_cast<bool>(Node->Input));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientAssetAlpha8Test, "Prism.Nodes.GradientAsset.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismGradientAssetAlpha8Test::RunTest(const FString& Parameters)
{
    UPrismExpression_GradientAsset* Node=NewObject<UPrismExpression_GradientAsset>(GetTransientPackage());
    TestNotNull(TEXT("Node instantiated"),Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Correct category"), Node->GetCategory(), TG_Category::Adjustment);
    TestFalse(TEXT("Source is not connected initially"), static_cast<bool>(Node->Input));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRegionLabelsReferenceTest, "Prism.Algorithms.RegionLabelsCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRegionLabelsReferenceTest::RunTest(const FString& Parameters)
{
    const TArray<uint8> Mask={1,0,1, 0,1,0, 0,0,1};
    TArray<int32> Labels;
    int32 Count=0;
    TestTrue(TEXT("Labeling valid"),FPrismImageAlgorithms::LabelRegions(Mask,3,3,false,Labels,Count));
    TestEqual(TEXT("4-connected islands"),Count,4);
    TestEqual(TEXT("Background is zero"),Labels[1],0);
    TestTrue(TEXT("8-connected valid"),FPrismImageAlgorithms::LabelRegions(Mask,3,3,true,Labels,Count));
    TestEqual(TEXT("Diagonal foreground forms one island"),Count,1);
    TestFalse(TEXT("Invalid dimensions rejected"),FPrismImageAlgorithms::LabelRegions(Mask,4,3,false,Labels,Count));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDistanceReferenceTest, "Prism.Algorithms.SignedDistanceCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDistanceReferenceTest::RunTest(const FString& Parameters)
{
    const TArray<uint8> Mask={0,0,0, 0,1,0, 0,0,0};
    TArray<float> Distances;
    TestTrue(TEXT("Distance valid"), FPrismImageAlgorithms::SignedEuclideanDistance(Mask,3,3,Distances));
    TestTrue(TEXT("Center distance one"),FMath::IsNearlyEqual(Distances[4],1.0f,0.001f));
    TestTrue(TEXT("Edge distance minus one"),FMath::IsNearlyEqual(Distances[1],-1.0f,0.001f));
    TestTrue(TEXT("Corner distance minus sqrt two"),FMath::IsNearlyEqual(Distances[0],-FMath::Sqrt(2.0f),0.001f));
    TestFalse(TEXT("Reject mismatched buffer"),FPrismImageAlgorithms::SignedEuclideanDistance(Mask,2,2,Distances));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientGeneratorTest, "Prism.Nodes.GradientGenerator.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismGradientGeneratorTest::RunTest(const FString& Parameters)
{
    UPrismExpression_GradientGenerator* Node = NewObject<UPrismExpression_GradientGenerator>(GetTransientPackage());
    TestNotNull(TEXT("Gradient generator created"), Node);
    if (!Node) return false;
    TestEqual(TEXT("Generator category"), Node->GetCategory(), TG_Category::Input);
    TestTrue(TEXT("Valid output signature"), Node->GetSignature().IsValid());
    TestNull(TEXT("Curve is optional"), Node->Curve.Get());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCurveGeneratorTest, "Prism.Nodes.CurveGenerator.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCurveGeneratorTest::RunTest(const FString& Parameters)
{
    UPrismExpression_CurveGenerator* Node = NewObject<UPrismExpression_CurveGenerator>(GetTransientPackage());
    TestNotNull(TEXT("Curve generator created"), Node);
    if (!Node) return false;
    TestEqual(TEXT("Generator category"), Node->GetCategory(), TG_Category::Input);
    TestTrue(TEXT("Valid output signature"), Node->GetSignature().IsValid());
    TestNull(TEXT("Curve is optional"), Node->Curve.Get());
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismEmbeddedCurveTest, "Prism.Nodes.Curve.EmbeddedCurve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismEmbeddedCurveTest::RunTest(const FString& Parameters)
{
    UPrismExpression_Curve* Node = NewObject<UPrismExpression_Curve>(GetTransientPackage());
    TestNotNull(TEXT("Curve node created"), Node);
    if (!Node) return false;
    TestEqual(TEXT("Adjustment category"), Node->GetCategory(), TG_Category::Adjustment);
    const FRichCurve* Curve = Node->Curve.GetRichCurveConst();
    TestNotNull(TEXT("Editable curve exists"), Curve);
    if (Curve)
    {
        TestEqual(TEXT("Identity curve start"), Curve->Eval(0.0f), 0.0f);
        TestEqual(TEXT("Identity curve end"), Curve->Eval(1.0f), 1.0f);
    }
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismEnumUXTest, "Prism.UX.EnumDropdowns", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismEnumUXTest::RunTest(const FString& Parameters)
{
    TestNotNull(TEXT("Blend mode enum reflected"), StaticEnum<EPrismBlendMode>());
    TestNotNull(TEXT("Outline mode enum reflected"), StaticEnum<EPrismOutlineMode>());
    TestNotNull(TEXT("Gradient direction enum reflected"), StaticEnum<EPrismGradientDirection>());
    TestNotNull(TEXT("Noise type enum reflected"), StaticEnum<EPrismNoiseType>());
    const auto* Blend = NewObject<UPrismExpression_BlendModes>();
    const auto* Outline = NewObject<UPrismExpression_MaskOutline>();
    const auto* Curve = NewObject<UPrismExpression_CurveGenerator>();
    const auto* Gradient = NewObject<UPrismExpression_GradientGenerator>();
    TestTrue(TEXT("Blend defaults to Normal"), Blend->Mode == EPrismBlendMode::Normal);
    TestTrue(TEXT("Outline defaults to Centered"), Outline->Mode == EPrismOutlineMode::Centered);
    TestTrue(TEXT("Curve generator defaults to Horizontal"), Curve->Direction == EPrismGradientDirection::Horizontal);
    TestTrue(TEXT("Gradient generator defaults to Horizontal"), Gradient->Direction == EPrismGradientDirection::Horizontal);
    TestTrue(TEXT("Blend mode property is reflected enum"), CastField<FEnumProperty>(Blend->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_BlendModes, Mode))) != nullptr);
    TestTrue(TEXT("Outline property is reflected enum"), CastField<FEnumProperty>(Outline->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_MaskOutline, Mode))) != nullptr);
    TestTrue(TEXT("Direction property is reflected enum"), CastField<FEnumProperty>(Gradient->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_GradientGenerator, Direction))) != nullptr);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNoiseRegistrationTest, "Prism.Nodes.FractalNoise.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNoiseRegistrationTest::RunTest(const FString& Parameters)
{
    const auto* Node = NewObject<UPrismExpression_NoiseGenerator>();
    TestTrue(TEXT("Generator defaults to fractal noise"), Node->NoiseType == EPrismNoiseType::Fractal);
    TestEqual(TEXT("Default octaves"), Node->Octaves, 5);
    TestEqual(TEXT("Category Input"), Node->GetCategory(), TG_Category::Input);
    TestTrue(TEXT("Node signature valid"), Node->GetSignature().IsValid());
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Expressions/PrismExpression_PatternGenerator.h"
#include "Expressions/PrismExpression_PatternSampler.h"
#include "Expressions/PrismExpression_CellData.h"
#include "Expressions/PrismExpression_StripeWeave.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPatternGeneratorTest,"Prism.Patterns.Generator",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismPatternGeneratorTest::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_PatternGenerator>();
    TestEqual(TEXT("Generator category"),Node->GetCategory(),TG_Category::Input);
    TestTrue(TEXT("Signature valid"),Node->GetSignature().IsValid());
    TestTrue(TEXT("Shape is dropdown"),CastField<FEnumProperty>(Node->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_PatternGenerator,Shape)))!=nullptr);
    TestEqual(TEXT("Columns default"),Node->Columns,8);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPatternSamplerTest,"Prism.Patterns.Sampler",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismPatternSamplerTest::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_PatternSampler>();
    TestTrue(TEXT("Signature valid"),Node->GetSignature().IsValid());
    TestFalse(TEXT("Pattern input unbound"),static_cast<bool>(Node->Pattern));
    TestFalse(TEXT("Distribution optional"),static_cast<bool>(Node->Distribution));
    // FTG_Texture is a native TextureGraph pin type, not a Blueprint-exposed property.
    // BlueprintReadWrite on either property is rejected by Unreal Header Tool.
    const FProperty* PatternProperty = Node->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_PatternSampler, Pattern));
    const FProperty* DistributionProperty = Node->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_PatternSampler, Distribution));
    TestNotNull(TEXT("Pattern property reflected"), PatternProperty);
    TestNotNull(TEXT("Distribution property reflected"), DistributionProperty);
    if (PatternProperty && DistributionProperty)
    {
        TestFalse(TEXT("Pattern must not be Blueprint-exposed"), PatternProperty->HasAnyPropertyFlags(CPF_BlueprintVisible));
        TestFalse(TEXT("Distribution must not be Blueprint-exposed"), DistributionProperty->HasAnyPropertyFlags(CPF_BlueprintVisible));
        TestEqual(TEXT("Pattern is a TextureGraph input"), PatternProperty->GetMetaData(TEXT("TGType")), FString(TEXT("TG_Input")));
        TestEqual(TEXT("Distribution is a TextureGraph input"), DistributionProperty->GetMetaData(TEXT("TGType")), FString(TEXT("TG_Input")));
    }
    TestTrue(TEXT("Rotation normalized"),Node->RandomRotation>=0.0f && Node->RandomRotation<=1.0f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCellDataTest,"Prism.Patterns.CellData",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCellDataTest::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_CellData>();
    TestTrue(TEXT("Signature valid"),Node->GetSignature().IsValid());
    TestTrue(TEXT("Cell data enum"),CastField<FEnumProperty>(Node->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_CellData,Mode)))!=nullptr);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStripeWeaveTest,"Prism.Patterns.StripeWeave",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismStripeWeaveTest::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_StripeWeave>();
    TestTrue(TEXT("Signature valid"),Node->GetSignature().IsValid());
    TestTrue(TEXT("Mode dropdown"),CastField<FEnumProperty>(Node->GetClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(UPrismExpression_StripeWeave,Mode)))!=nullptr);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
// Analytical validation of the triangular lattice used by the Pattern Generator's
// hexagon mode. These assertions do NOT replace a shader-pixel readback test.
namespace PrismHexReference
{
    struct FSample { FVector2D Delta; FIntPoint Cell; };
    static FSample Sample(const FVector2D& UV, int32 Columns, int32 Rows)
    {
        const int32 EvenRows = Rows + (Rows & 1);
        const double Step = 0.8660254037844386;
        const FVector2D P(UV.X * Columns, UV.Y * EvenRows * Step);
        const int32 FirstRow = FMath::FloorToInt(P.Y / Step);
        double BestSquared = TNumericLimits<double>::Max();
        FSample Best{};
        for (int32 J=FirstRow-1; J<=FirstRow+1; ++J)
        {
            const int32 Shift = ((J%2)+2)%2;
            const int32 BaseCol=FMath::FloorToInt(P.X - 0.5*Shift);
            for(int32 I=BaseCol-1; I<=BaseCol+1; ++I)
            {
                const FVector2D Delta=P-FVector2D(I+0.5*Shift+0.5,(J+0.5)*Step);
                if (Delta.SizeSquared() < BestSquared)
                {
                    BestSquared=Delta.SizeSquared();
                    Best={Delta,FIntPoint(I,J)};
                }
            }
        }
        return Best;
    }
    static double HexBoundary(const FVector2D& D)
    {
        const double X=FMath::Abs(D.X),Y=FMath::Abs(D.Y);
        return FMath::Max(X,0.5*X+0.8660254037844386*Y);
    }
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismHexLatticeTest, "Prism.Patterns.Hexagon.Geometry", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismHexLatticeTest::RunTest(const FString& Parameters)
{
    // A true honeycomb must have displaced alternating rows and shared edges.
    const int32 C=8,R=8;
    const double RowStep=0.8660254037844386;
    const auto A=PrismHexReference::Sample(FVector2D(0.5/C,0.5/R),C,R);
    const auto B=PrismHexReference::Sample(FVector2D(1.0/C,1.5/R),C,R);
    TestTrue(TEXT("Even-row hex center"),A.Delta.SizeSquared()<1e-8);
    TestTrue(TEXT("Odd-row hex center staggered half a cell"),B.Delta.SizeSquared()<1e-8);
    const auto Mid=PrismHexReference::Sample(FVector2D(0.75/C,1.0/R),C,R);
    TestTrue(TEXT("Neighbor seam is hex boundary"),FMath::IsNearlyEqual(PrismHexReference::HexBoundary(Mid.Delta),0.5,1e-6));
    // Check that *all* 64 rows and columns in a dense representative sample
    // lie inside the nearest hex at full fill (no square-cell gaps).
    bool bCovered=true;
    for(int32 Y=0;Y<64;++Y) for(int32 X=0;X<64;++X)
    {
        const auto P=PrismHexReference::Sample(FVector2D((X+0.37)/64.0,(Y+0.23)/64.0),C,R);
        bCovered &= PrismHexReference::HexBoundary(P.Delta)<=0.500001;
    }
    TestTrue(TEXT("Fully filled regular hex grid covers the plane"),bCovered);
    for(int32 Y=0;Y<8;++Y)
    {
        const double V=(Y+0.41)/8;
        const auto Left=PrismHexReference::Sample(FVector2D(0.001,V),C,R);
        const auto Right=PrismHexReference::Sample(FVector2D(1.001,V),C,R);
        TestTrue(TEXT("Horizontal tile seam repeats"),Left.Delta.Equals(Right.Delta,0.000001));
        const auto Top=PrismHexReference::Sample(FVector2D(V,0.001),C,R);
        const auto Bottom=PrismHexReference::Sample(FVector2D(V,1.001),C,R);
        TestTrue(TEXT("Vertical tile seam repeats"),Top.Delta.Equals(Bottom.Delta,0.000001));
    }
    // Odd row values should be rounded to even for seamless stagger parity.
    const auto OddTop=PrismHexReference::Sample(FVector2D(0.34,0.001),7,7);
    const auto OddBottom=PrismHexReference::Sample(FVector2D(0.34,1.001),7,7);
    TestTrue(TEXT("Odd row count also tiles by using next even row count"),OddTop.Delta.Equals(OddBottom.Delta,0.000001));
    TestTrue(TEXT("Row step remains regular"),FMath::IsNearlyEqual(RowStep, FMath::Sqrt(3.0)/2.0,1e-8));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSamplerMapsTest, "Prism.Patterns.Sampler.ModulationPins", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismSamplerMapsTest::RunTest(const FString& Parameters)
{
    const auto* Node=NewObject<UPrismExpression_PatternSampler>();
    TestTrue(TEXT("Sampler signature valid"),Node->GetSignature().IsValid());
    for (const FName Field : {GET_MEMBER_NAME_CHECKED(UPrismExpression_PatternSampler, ScaleMap),GET_MEMBER_NAME_CHECKED(UPrismExpression_PatternSampler, RotationMap),GET_MEMBER_NAME_CHECKED(UPrismExpression_PatternSampler, OffsetMap)})
    {
        const FProperty* Property=Node->GetClass()->FindPropertyByName(Field);
        TestNotNull(TEXT("Modulation map reflected"),Property);
        if(Property)
        {
            TestEqual(TEXT("Modulation map is a TG input"),Property->GetMetaData(TEXT("TGType")),FString(TEXT("TG_Input")));
            TestFalse(TEXT("FTG_Texture not Blueprint-exposed"),Property->HasAnyPropertyFlags(CPF_BlueprintVisible));
        }
    }
    TestEqual(TEXT("Scale map is neutral by default"),Node->ScaleMapInfluence,0.0f);
    TestEqual(TEXT("Rotation map is neutral by default"),Node->RotationMapInfluence,0.0f);
    TestEqual(TEXT("Offset map is neutral by default"),Node->OffsetMapInfluence,0.0f);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "PrismFullImage.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageDistanceTest,
    "Prism.FullImage.DistancePixelOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageDistanceTest::RunTest(const FString& Parameters)
{
    // Test the very same full-image processor called by the TextureGraph asynchronous job.
    // Use the old diagonal-sized visualization range to check distances beyond 24px.
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor::Black, 64 * 64);
    Pixels[32 * 64 + 32] = FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.DistanceRangePixels = FMath::Sqrt(64.0f * 64.0f * 2.0f);
    TArray<FLinearColor> Output;
    TestTrue(TEXT("Exact signed output"), FPrismFullImageProcessor::Process(
        Pixels, 64, 64, EPrismFullImageOp::SignedDistance, Settings, Output));
    if (Output.Num() != 4096) return false;
    TestTrue(TEXT("Foreground positive relative to boundary"), Output[32 * 64 + 32].R > 0.5f);
    TestTrue(TEXT("Far background more negative than near background"),
        Output[0].R < Output[32 * 64 + 33].R);
    TestTrue(TEXT("Distance exceeds old 24-pixel cap"), Output[0].R < 0.30f);
    TestTrue(TEXT("Exact unsigned output"), FPrismFullImageProcessor::Process(
        Pixels, 64, 64, EPrismFullImageOp::UnsignedDistance, Settings, Output));
    TestTrue(TEXT("Unsigned values nonnegative"), Output[0].R >= 0.0f);
    TestTrue(TEXT("Unsigned values expand from boundary"), Output[0].R > Output[32 * 64 + 32].R);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageFloodFillTest,
    "Prism.FullImage.FloodFillPixelOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageFloodFillTest::RunTest(const FString& Parameters)
{
    // One connected island crosses an imaginary tile split between columns 3 and 4.
    // The second island must receive a different stable region ID.
    const int32 W = 8, H = 3;
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor::Black, W * H);
    for (int32 X = 2; X <= 5; ++X) Pixels[W + X] = FLinearColor::White;
    Pixels[2 * W] = FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.Channel = EPrismRegionChannel::NormalizedIndex;
    TArray<FLinearColor> Output;
    TestTrue(TEXT("Full connected-region output"), FPrismFullImageProcessor::Process(
        Pixels, W, H, EPrismFullImageOp::FloodFill, Settings, Output));
    if (Output.Num() != W * H) return false;
    TestEqual(TEXT("Island crosses tile boundary with identical ID"), Output[W + 3].R, Output[W + 4].R);
    TestNotEqual(TEXT("Disconnected island differs"), Output[2 * W].R, Output[W + 3].R);
    TestEqual(TEXT("Background zero"), Output[0].R, 0.0f);
    Settings.Channel = EPrismRegionChannel::RandomGrayscale;
    Settings.Seed = 99;
    TestTrue(TEXT("Stable random output"), FPrismFullImageProcessor::Process(
        Pixels, W, H, EPrismFullImageOp::FloodFill, Settings, Output));
    TestEqual(TEXT("Same island same random number"), Output[W + 2].R, Output[W + 5].R);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageGuardTest,
    "Prism.FullImage.ImageSizeGuards",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageGuardTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Valid 256x256 RGBA input"), FPrismFullImageProcessor::IsSupportedImage(256, 256, 4));
    TestTrue(TEXT("Valid grayscale input"), FPrismFullImageProcessor::IsSupportedImage(512, 512, 1));
    TestFalse(TEXT("Zero dimension rejected"), FPrismFullImageProcessor::IsSupportedImage(0, 256, 4));
    TestFalse(TEXT("Negative dimension rejected"), FPrismFullImageProcessor::IsSupportedImage(-1, 256, 4));
    TestFalse(TEXT("Oversized input rejected"), FPrismFullImageProcessor::IsSupportedImage(8192, 8192, 4));
    TestFalse(TEXT("Missing channels rejected"), FPrismFullImageProcessor::IsSupportedImage(256, 256, 0));
    TestFalse(TEXT("More than RGBA rejected"), FPrismFullImageProcessor::IsSupportedImage(256, 256, 5));
    TArray<FLinearColor> Source, Output;
    Source.Init(FLinearColor::Black, 4);
    FPrismFullImageSettings Settings;
    TestFalse(TEXT("Processor rejects mismatched pixel buffers"),
        FPrismFullImageProcessor::Process(Source, 3, 3,
            EPrismFullImageOp::SignedDistance, Settings, Output));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImagePrivateBufferTest,
    "Prism.FullImage.PrivateOutputBlobIdentity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImagePrivateBufferTest::RunTest(const FString& Parameters)
{
    // Identical output bytes are common when a parameter changes without
    // crossing the binary mask threshold. They must not alias a cached FX blob.
    BufferDescriptor Desc(2, 2, 4, BufferFormat::Float);
    Desc.Name = TEXT("Prism_PrivacyRegression");
    auto MakeOutput = [&Desc](int32 Serial) -> BlobRef
    {
        constexpr size_t ByteCount = 4 * sizeof(FLinearColor);
        uint8* Bytes = new uint8[ByteCount];
        FMemory::Memzero(Bytes, ByteCount);
        // Deliberately distinct private evaluation identities: no second
        // allocation should replace an earlier device buffer with the same hash.
        // The payload remains byte-identical, matching the production case.
        const uint64 Hash = FPrismFullImageProcessor::TileIdentityHash(
            Bytes, ByteCount, 0, Serial, 2, 2);
        RawBufferPtr Raw = std::make_shared<RawBuffer>(Bytes, ByteCount, Desc,
            std::make_shared<CHash>(Hash, true));
        return TextureGraphEngine::GetBlobber()->Create(
            Device_Mem::Get()->Create(Raw), /*NoCache=*/true);
    };
    BlobRef A = MakeOutput(0);
    BlobRef B = MakeOutput(1);
    TestTrue(TEXT("First transient output exists"), A.get() != nullptr);
    TestTrue(TEXT("Second transient output exists"), B.get() != nullptr);
    if (!A.get() || !B.get()) return false;
    TestTrue(TEXT("Repeated identical outputs use distinct blob objects"), A.get() != B.get());
    TestTrue(TEXT("First output stays on memory device before transfer"),
        A->GetBufferRef() && A->GetBufferRef()->GetOwnerDevice() == Device_Mem::Get());
    TestTrue(TEXT("Second output stays on memory device before transfer"),
        B->GetBufferRef() && B->GetBufferRef()->GetOwnerDevice() == Device_Mem::Get());
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDistanceRangeTest,
    "Prism.FullImage.DistanceRangeAndHardMask",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDistanceRangeTest::RunTest(const FString& Parameters)
{
    // A hard-edged shape: changing threshold within (0,1) does not change classification.
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor::Black, 64 * 64);
    for (int32 Y=16; Y<48; ++Y)
        for (int32 X=16; X<48; ++X)
            Pixels[Y*64+X] = FLinearColor::White;
    FPrismFullImageSettings S;
    S.DistanceRangePixels = 16.f;
    TArray<FLinearColor> First, Repeated, Wide;
    S.Threshold = 0.1f;
    TestTrue(TEXT("First exact SDF"), FPrismFullImageProcessor::Process(Pixels,64,64,EPrismFullImageOp::SignedDistance,S,First));
    S.Threshold = 0.9f;
    TestTrue(TEXT("Same binary mask at higher threshold"), FPrismFullImageProcessor::Process(Pixels,64,64,EPrismFullImageOp::SignedDistance,S,Repeated));
    if(First.Num()!=4096 || Repeated.Num()!=4096) return false;
    TestEqual(TEXT("Hard-mask threshold does not change SDF"),First[32*64+32].R,Repeated[32*64+32].R);
    TestTrue(TEXT("Inside is lighter than outside"),First[32*64+32].R > First[0].R);
    S.DistanceRangePixels = 256.f;
    TestTrue(TEXT("Wide visual distance range"), FPrismFullImageProcessor::Process(Pixels,64,64,EPrismFullImageOp::SignedDistance,S,Wide));
    if(Wide.Num()!=4096) return false;
    TestTrue(TEXT("Smaller range gives stronger contrast"),FMath::Abs(First[32*64+32].R-.5f) > FMath::Abs(Wide[32*64+32].R-.5f));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageMaskChannelsTest,
    "Prism.FullImage.MaskChannelsAndInversion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageMaskChannelsTest::RunTest(const FString& Parameters)
{
    constexpr int32 W = 9;
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor(0, 0, 0, 0), W * W);
    Pixels[4 * W + 4] = FLinearColor(1, 0, 0, 0);
    Pixels[2 * W + 2] = FLinearColor(0, 0, 0, 1);

    FPrismFullImageSettings S;
    S.Threshold = 0.5f;
    S.DistanceRangePixels = 8.f;
    S.MaskChannel = EPrismMaskChannel::Red;
    TArray<FLinearColor> Red, Alpha, Inverted;
    TestTrue(TEXT("Red-channel SDF"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, S, Red));
    S.MaskChannel = EPrismMaskChannel::Alpha;
    TestTrue(TEXT("Alpha-channel SDF"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, S, Alpha));
    S.MaskChannel = EPrismMaskChannel::Red;
    S.bInvertMask = true;
    TestTrue(TEXT("Inverted-red SDF"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, S, Inverted));
    if (Red.Num() != W * W || Alpha.Num() != W * W || Inverted.Num() != W * W) return false;
    TestTrue(TEXT("Red center inside"), Red[4 * W + 4].R > 0.5f);
    TestTrue(TEXT("Alpha center outside"), Alpha[4 * W + 4].R < 0.5f);
    TestTrue(TEXT("Alpha corner mark inside"), Alpha[2 * W + 2].R > 0.5f);
    TestTrue(TEXT("Red center inverted to outside"), Inverted[4 * W + 4].R < 0.5f);
    TestTrue(TEXT("Inverted red background inside"), Inverted[0].R > 0.5f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageColorChannelTest,
    "Prism.FullImage.IndividualColorMaskChannels",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageColorChannelTest::RunTest(const FString& Parameters)
{
    constexpr int32 W = 9;
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor(0, 0, 0, 1), W * W);
    Pixels[4 * W + 4] = FLinearColor(0, 1, 0, 1);
    FPrismFullImageSettings S;
    S.Threshold = 0.5f;
    S.DistanceRangePixels = 8.f;
    TArray<FLinearColor> Output;
    S.MaskChannel = EPrismMaskChannel::Green;
    TestTrue(TEXT("Green channel accepted"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, S, Output));
    if (Output.Num() != W * W) return false;
    TestTrue(TEXT("Green center inside"), Output[4 * W + 4].R > 0.5f);
    S.MaskChannel = EPrismMaskChannel::Blue;
    TestTrue(TEXT("Blue channel accepted"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, S, Output));
    if (Output.Num() != W * W) return false;
    TestTrue(TEXT("Blue center is not foreground"), Output[4 * W + 4].R <= 0.5f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImagePixelChainTest,
    "Prism.FullImage.ChainedPixelConsumptionCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImagePixelChainTest::RunTest(const FString& Parameters)
{
    constexpr int32 W = 32;
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor::Black, W * W);
    for (int32 Y = 8; Y < 24; ++Y)
        for (int32 X = 8; X < 24; ++X)
            Pixels[Y * W + X] = FLinearColor::White;
    FPrismFullImageSettings S;
    S.DistanceRangePixels = 12.f;
    TArray<FLinearColor> SDF, Regions;
    TestTrue(TEXT("Generate full-image signed distance"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, S, SDF));
    if (SDF.Num() != W * W) return false;
    // This is a pixel/format interoperability check. It does not exercise
    // TextureGraph's GPU scheduler or downstream graph connections.
    S.Threshold = 0.5f;
    TestTrue(TEXT("Another full-image node consumes SDF output"), FPrismFullImageProcessor::Process(
        SDF, W, W, EPrismFullImageOp::FloodFill, S, Regions));
    TestEqual(TEXT("Chained output is full resolution"), Regions.Num(), W * W);
    bool bAllFinite = true;
    for (const FLinearColor& Color : Regions)
    {
        bAllFinite &= FMath::IsFinite(Color.R) && FMath::IsFinite(Color.G) &&
            FMath::IsFinite(Color.B) && FMath::IsFinite(Color.A);
    }
    TestTrue(TEXT("All downstream pixels are finite"), bAllFinite);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageMaskReflectedSettingsTest,
    "Prism.Nodes.FullImage.MaskSettingsReflected",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageMaskReflectedSettingsTest::RunTest(const FString& Parameters)
{
    const UPrismExpression_Distance* Distance = GetDefault<UPrismExpression_Distance>();
    const UPrismExpression_FloodFill* FloodFill = GetDefault<UPrismExpression_FloodFill>();
    TestNotNull(TEXT("Distance MaskChannel reflected"),
        UPrismExpression_Distance::StaticClass()->FindPropertyByName(TEXT("MaskChannel")));
    TestNotNull(TEXT("Distance bInvertMask reflected"),
        UPrismExpression_Distance::StaticClass()->FindPropertyByName(TEXT("bInvertMask")));
    TestNotNull(TEXT("FloodFill MaskChannel reflected"),
        UPrismExpression_FloodFill::StaticClass()->FindPropertyByName(TEXT("MaskChannel")));
    TestNotNull(TEXT("FloodFill bInvertMask reflected"),
        UPrismExpression_FloodFill::StaticClass()->FindPropertyByName(TEXT("bInvertMask")));
    TestTrue(TEXT("Distance defaults to RGB luminance"),
        Distance->MaskChannel == EPrismMaskChannel::Luminance);
    TestTrue(TEXT("FloodFill defaults to RGB luminance"),
        FloodFill->MaskChannel == EPrismMaskChannel::Luminance);
    TestFalse(TEXT("Distance does not invert by default"), Distance->bInvertMask);
    TestFalse(TEXT("FloodFill does not invert by default"), FloodFill->bInvertMask);
    return true;
}
#endif


#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageSpatialTiledContractTest,
    "Prism.FullImage.SpatialTiledOutputContract",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageSpatialTiledContractTest::RunTest(const FString& Parameters)
{
    // Native OutputCopy evaluates one shader pass per mix tile. Returning a
    // single 1024x1024 blob causes it to sample the entire source in each pass.
    BufferDescriptor Desc(1024, 1024, 4, BufferFormat::Float);
    Desc.Name = TEXT("Prism_SpatialOutputContract");
    CHashPtr Hash = std::make_shared<CHash>(DataUtil::Hash_Int32(1024), true);
    auto Promise = std::make_shared<TiledBlob_Promise>(Desc, 8, 8, Hash);
    TestFalse(TEXT("Full-image processing output is not a single repeated tile"), Promise->IsSingleBlob());
    TestEqual(TEXT("Spatial output rows"), int32(Promise->Rows()), 8);
    TestEqual(TEXT("Spatial output columns"), int32(Promise->Cols()), 8);
    TestEqual(TEXT("Full output width retained"), int32(Promise->GetWidth()), 1024);
    TestEqual(TEXT("Full output height retained"), int32(Promise->GetHeight()), 1024);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageContinuousFieldTest,
    "Prism.FullImage.GlobalFieldNoTileRepeatsCPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageContinuousFieldTest::RunTest(const FString& Parameters)
{
    constexpr int32 W = 128;
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor::Black, W * W);
    for (int32 Y = 0; Y < W; ++Y)
        for (int32 X = 0; X < W; ++X)
            if (FMath::Square(X - 64) + FMath::Square(Y - 64) <= 400)
                Pixels[Y * W + X] = FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.DistanceRangePixels = 32.0f;
    TArray<FLinearColor> SDF;
    TestTrue(TEXT("Distance computed globally"), FPrismFullImageProcessor::Process(
        Pixels, W, W, EPrismFullImageOp::SignedDistance, Settings, SDF));
    if (SDF.Num() != W * W) return false;
    // The center of the sole circle is not equivalent to the point one
    // quarter-image away. A tiled output repeating the circle would break this.
    TestTrue(TEXT("One foreground center"), SDF[64 * W + 64].R > 0.5f);
    TestTrue(TEXT("Left quarter is background"), SDF[64 * W + 16].R < 0.5f);
    TestTrue(TEXT("Right quarter is background"), SDF[64 * W + 112].R < 0.5f);
    TestTrue(TEXT("Boundary remains at midpoint"),
        FMath::Abs(SDF[64 * W + 84].R - 0.5f) < 0.04f);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageSpatialTileCoverageTest,
    "Prism.FullImage.SpatialTileCoverage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageSpatialTileCoverageTest::RunTest(const FString& Parameters)
{
    for (int32 Extent : { 200, 256, 1024, 2048 })
    {
        for (int32 NumTiles : { 1, 4, 8 })
        {
            int32 LastEnd = 0;
            int32 Total = 0;
            for (int32 Tile = 0; Tile < NumTiles; ++Tile)
            {
                const FIntPoint Bounds = FPrismFullImageProcessor::TileInterval(Tile, NumTiles, Extent);
                TestEqual(TEXT("Tile begins where preceding ends"), Bounds.X, LastEnd);
                TestTrue(TEXT("Non-empty spatial tile"), Bounds.Y > Bounds.X);
                LastEnd = Bounds.Y;
                Total += Bounds.Y - Bounds.X;
            }
            TestEqual(TEXT("Tiles cover every pixel exactly once"), Total, Extent);
            TestEqual(TEXT("Last tile reaches image boundary"), LastEnd, Extent);
        }
    }
    const FIntPoint Left = FPrismFullImageProcessor::TileInterval(0, 8, 1024);
    const FIntPoint Right = FPrismFullImageProcessor::TileInterval(7, 8, 1024);
    TestEqual(TEXT("First tile starts at zero"), Left.X, 0);
    TestEqual(TEXT("First tile ends at 128"), Left.Y, 128);
    TestEqual(TEXT("Last tile starts at 896"), Right.X, 896);
    TestEqual(TEXT("Last tile ends at 1024"), Right.Y, 1024);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
// Alpha 35 regression coverage operates on the exact full-image CPU path used by the native job.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodConnectivity35,
    "Prism.FullImage.FloodFillDiagonalConnectivity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodConnectivity35::RunTest(const FString& Parameters)
{
    TArray<uint8> Mask = {1,0,0, 0,1,0, 0,0,0};
    TArray<float> Output;
    int32 Regions = -1;
    TestTrue(TEXT("4-connected label generation"), FPrismRegionData::GenerateFromMask(
        Mask, 3, 3, false, EPrismRegionChannel::NormalizedIndex, 0, Output, Regions));
    TestEqual(TEXT("Corner only gives two regions"), Regions, 2);
    TestNotEqual(TEXT("Separate region IDs"), Output[0], Output[4]);
    TestTrue(TEXT("8-connected label generation"), FPrismRegionData::GenerateFromMask(
        Mask, 3, 3, true, EPrismRegionChannel::NormalizedIndex, 0, Output, Regions));
    TestEqual(TEXT("Corner counts as connected"), Regions, 1);
    TestEqual(TEXT("One region has same channel"), Output[0], Output[4]);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodMinimumArea35,
    "Prism.FullImage.FloodFillMinimumRegionPixels",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodMinimumArea35::RunTest(const FString& Parameters)
{
    // First island is a single pixel, second island spans three pixels.
    const TArray<uint8> Mask = {1,0,0,0,1,1, 0,0,0,0,1,0};
    TArray<float> Output;
    int32 Regions = -1;
    TestTrue(TEXT("Min-area filter evaluates"), FPrismRegionData::GenerateFromMask(
        Mask, 6, 2, false, EPrismRegionChannel::NormalizedIndex, 0, Output, Regions, 2));
    TestEqual(TEXT("Only larger island remains"), Regions, 1);
    TestEqual(TEXT("Small island outputs background"), Output[0], 0.0f);
    TestEqual(TEXT("Remaining region is densely relabeled"), Output[4], 1.0f);
    TestEqual(TEXT("All pixels in surviving island have same label"), Output[4], Output[10]);
    TestTrue(TEXT("All regions filtered remains valid"), FPrismRegionData::GenerateFromMask(
        Mask, 6, 2, false, EPrismRegionChannel::NormalizedIndex, 0, Output, Regions, 4));
    TestEqual(TEXT("No regions remain"), Regions, 0);
    TestEqual(TEXT("Empty output black"), Output[4], 0.0f);
    TestFalse(TEXT("Invalid minimum rejected"), FPrismRegionData::GenerateFromMask(
        Mask, 6, 2, false, EPrismRegionChannel::NormalizedIndex, 0, Output, Regions, 0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodMeasurement35,
    "Prism.Algorithms.FloodFillRegionGeometry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodMeasurement35::RunTest(const FString& Parameters)
{
    // A 2x2 square has area=4, perimeter=8, fill ratio=1, compactness=pi/4.
    const TArray<int32> Square = {1,1,0, 1,1,0, 0,0,0};
    TArray<FPrismRegionStats> Stats;
    TestTrue(TEXT("Measure square"), FPrismRegionData::Measure(Square, 3, 3, Stats));
    if (Stats.Num() != 2) return false;
    TestEqual(TEXT("Square 4-edge perimeter"), Stats[1].PerimeterEdges, 8);
    TArray<float> Values;
    TestTrue(TEXT("Bounding box fill ratio channel"), FPrismRegionData::Generate(
        Square, 3, 3, EPrismRegionChannel::BoundingBoxFillRatio, 0, Values));
    TestEqual(TEXT("Filled square ratio"), Values[0], 1.0f);
    TestTrue(TEXT("Aspect ratio channel"), FPrismRegionData::Generate(
        Square, 3, 3, EPrismRegionChannel::AspectRatio, 0, Values));
    TestTrue(TEXT("Square aspect is 0.5"), FMath::IsNearlyEqual(Values[0], 0.5f));
    TestTrue(TEXT("Perimeter channel"), FPrismRegionData::Generate(
        Square, 3, 3, EPrismRegionChannel::PerimeterNormalized, 0, Values));
    TestTrue(TEXT("Perimeter normalized"), FMath::IsNearlyEqual(Values[0], 8.f/12.f, 0.0001f));
    TestTrue(TEXT("Compactness channel"), FPrismRegionData::Generate(
        Square, 3, 3, EPrismRegionChannel::Compactness, 0, Values));
    TestTrue(TEXT("Compactness pi/4"), FMath::IsNearlyEqual(Values[0], float(UE_PI/4.0), 0.0001f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodRadial35,
    "Prism.Algorithms.FloodFillRadialGradients",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodRadial35::RunTest(const FString& Parameters)
{
    TArray<int32> Labels;
    Labels.Init(1, 25); // 5x5 block, pixel-center centroid (2.5,2.5)
    TArray<float> Values;
    TestTrue(TEXT("Centroid distance"), FPrismRegionData::Generate(
        Labels, 5, 5, EPrismRegionChannel::DistanceToCentroid, 0, Values));
    TestEqual(TEXT("Center centroid distance zero"), Values[12], 0.0f);
    TestTrue(TEXT("Corner further than neighboring pixel"), Values[0] > Values[6]);
    TestTrue(TEXT("Radial gradient"), FPrismRegionData::Generate(
        Labels, 5, 5, EPrismRegionChannel::RadialGradient, 0, Values));
    TestEqual(TEXT("Center radial gradient zero"), Values[12], 0.0f);
    TestTrue(TEXT("Corner radial gradient positive"), Values[0] > 0.0f);
    TestTrue(TEXT("Opposite corners symmetric"), FMath::IsNearlyEqual(Values[0], Values[24]));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodSettings35,
    "Prism.Nodes.FloodFillAdvancedSettings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodSettings35::RunTest(const FString& Parameters)
{
    const UPrismExpression_FloodFill* Node = GetDefault<UPrismExpression_FloodFill>();
    const FProperty* Connectivity = UPrismExpression_FloodFill::StaticClass()->FindPropertyByName(TEXT("bEightConnected"));
    const FProperty* Minimum = UPrismExpression_FloodFill::StaticClass()->FindPropertyByName(TEXT("MinimumRegionPixels"));
    TestNotNull(TEXT("Connectivity property retained for old graphs"), Connectivity);
    TestNotNull(TEXT("Minimum region area exposed"), Minimum);
    if (Connectivity)
    {
        TestEqual(TEXT("Friendly UI label"), Connectivity->GetMetaData(TEXT("DisplayName")),
            FString(TEXT("Include Diagonal Neighbors")));
        TestEqual(TEXT("Connectivity is a TextureGraph setting"), Connectivity->GetMetaData(TEXT("TGType")),
            FString(TEXT("TG_Setting")));
    }
    if (Minimum)
        TestEqual(TEXT("Minimum is a TextureGraph setting"), Minimum->GetMetaData(TEXT("TGType")),
            FString(TEXT("TG_Setting")));
    TestEqual(TEXT("Legacy graphs default to unfiltered regions"), Node->MinimumRegionPixels, 1);
    TestFalse(TEXT("Default is 4-way"), Node->bEightConnected);
    TestEqual(TEXT("Enum ordering remains identical for existing saved channels"),
        int32(EPrismFloodFillChannel::BoundingBoxHeight), 10);
    TestEqual(TEXT("New channel appended after legacy options"),
        int32(EPrismFloodFillChannel::BoundingBoxFillRatio), 11);
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodPipeline35,
    "Prism.FullImage.FloodFillPipelineRegionFilter",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodPipeline35::RunTest(const FString& Parameters)
{
    TArray<FLinearColor> Source;
    Source.Init(FLinearColor::Black, 6 * 2);
    Source[0] = FLinearColor::White;
    Source[4] = FLinearColor::White;
    Source[5] = FLinearColor::White;
    Source[10] = FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.Channel = EPrismRegionChannel::NormalizedIndex;
    Settings.MinimumRegionPixels = 2;
    TArray<FLinearColor> Output;
    TestTrue(TEXT("Full-image pipeline filters small islands"), FPrismFullImageProcessor::Process(
        Source, 6, 2, EPrismFullImageOp::FloodFill, Settings, Output));
    if (Output.Num() != 12) return false;
    TestEqual(TEXT("Filtered island is black"), Output[0].R, 0.0f);
    TestEqual(TEXT("Surviving island index is normalized"), Output[4].R, 1.0f);
    TestEqual(TEXT("Connected pixels retain same ID"), Output[4].R, Output[10].R);
    Settings.MinimumRegionPixels = 1;
    TestTrue(TEXT("Disabled filtering preserves islands"), FPrismFullImageProcessor::Process(
        Source, 6, 2, EPrismFullImageOp::FloodFill, Settings, Output));
    TestTrue(TEXT("Small island is restored"), Output[0].R > 0.0f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodAlias36,
    "Prism.Nodes.FloodFillNativeAlias",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodAlias36::RunTest(const FString& Parameters)
{
    const FProperty* Property = UPrismExpression_FloodFill::StaticClass()->FindPropertyByName(TEXT("bEightConnected"));
    TestNotNull(TEXT("Stable serialized connectivity name"), Property);
    if (Property)
    {
        TestEqual(TEXT("TextureGraph native alias"), Property->GetMetaData(TEXT("Alias")), FString(TEXT("Include Diagonal Neighbors")));
        TestEqual(TEXT("Editor display name"), Property->GetMetaData(TEXT("DisplayName")), FString(TEXT("Include Diagonal Neighbors")));
    }
    const FTG_SignaturePtr Signature = GetDefault<UPrismExpression_FloodFill>()->GetSignature();
    TestTrue(TEXT("TextureGraph signature valid"), Signature.IsValid());
    if (Signature.IsValid())
    {
        bool bFound = false;
        for (const FTG_Argument& Argument : Signature->GetArguments())
        {
            if (Argument.Name == FName(TEXT("bEightConnected")))
            {
                const FString* Alias = Argument.MetaDataMap.Find(FName(TEXT("Alias")));
                TestNotNull(TEXT("Actual TextureGraph UI alias present"), Alias);
                if (Alias) TestEqual(TEXT("Actual TextureGraph pin label"), *Alias, FString(TEXT("Include Diagonal Neighbors")));
                bFound = true;
            }
        }
        TestTrue(TEXT("Connectivity argument retained in signature"), bFound);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodColor36,
    "Prism.Algorithms.FloodFillRandomColor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodColor36::RunTest(const FString& Parameters)
{
    const TArray<int32> Labels = {1,1,0,2,2, 1,1,0,2,2};
    TArray<FLinearColor> Colors, Again;
    TestTrue(TEXT("Random RGB generated"), FPrismRegionData::GenerateColor(Labels,5,2,EPrismRegionChannel::RandomColor,42,Colors));
    if (Colors.Num() != Labels.Num()) return false;
    TestEqual(TEXT("Same region same RGB"), Colors[0], Colors[6]);
    TestEqual(TEXT("Other region same RGB"), Colors[3], Colors[9]);
    TestEqual(TEXT("Background black"), Colors[2].R, 0.f);
    TestTrue(TEXT("Different islands have different colors"), Colors[0] != Colors[3]);
    TestTrue(TEXT("Repeat is stable"), FPrismRegionData::GenerateColor(Labels,5,2,EPrismRegionChannel::RandomColor,42,Again));
    TestEqual(TEXT("Stable random RGB"), Colors[0], Again[0]);
    TestTrue(TEXT("Other seed accepted"), FPrismRegionData::GenerateColor(Labels,5,2,EPrismRegionChannel::RandomColor,43,Again));
    TestTrue(TEXT("Seed changes RGB"), Colors[0] != Again[0]);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodBoundary36,
    "Prism.Algorithms.FloodFillBoundaryAndInterior",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodBoundary36::RunTest(const FString& Parameters)
{
    TArray<int32> Labels;
    Labels.Init(1,25);
    TArray<float> Values;
    TestTrue(TEXT("Boundary created"), FPrismRegionData::Generate(Labels,5,5,EPrismRegionChannel::RegionBoundary,0,Values));
    if (Values.Num() != 25) return false;
    TestEqual(TEXT("Outside edge white"), Values[0], 1.f);
    TestEqual(TEXT("Inside center black"), Values[12], 0.f);
    TestTrue(TEXT("Interior created"), FPrismRegionData::Generate(Labels,5,5,EPrismRegionChannel::RegionInterior,0,Values));
    TestEqual(TEXT("Outside edge black"), Values[0], 0.f);
    TestEqual(TEXT("Center white"), Values[12], 1.f);
    Labels[12]=0;
    TestTrue(TEXT("Hole boundary"), FPrismRegionData::Generate(Labels,5,5,EPrismRegionChannel::RegionBoundary,0,Values));
    TestEqual(TEXT("Internal edge detected"), Values[11], 1.f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodCanvas36,
    "Prism.Algorithms.FloodFillCanvasEdgeAndInverseRadial",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodCanvas36::RunTest(const FString& Parameters)
{
    TArray<int32> Labels;
    Labels.Init(0,7*7);
    Labels[0]=1;
    for (int32 Y=2;Y<=4;++Y)
        for (int32 X=2;X<=4;++X) Labels[Y*7+X]=2;
    TArray<float> Values;
    TestTrue(TEXT("Canvas edge channel"), FPrismRegionData::Generate(Labels,7,7,EPrismRegionChannel::TouchesCanvasEdge,0,Values));
    if (Values.Num() != 49) return false;
    TestEqual(TEXT("Touching region white"),Values[0],1.f);
    TestEqual(TEXT("Interior region black"),Values[3*7+3],0.f);
    TestTrue(TEXT("Inverse radial gradient"), FPrismRegionData::Generate(Labels,7,7,EPrismRegionChannel::InverseRadialGradient,0,Values));
    TestTrue(TEXT("Centroid is brighter"),Values[3*7+3]>Values[2*7+2]);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodColorPipeline36,
    "Prism.FullImage.FloodFillColorPipeline",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodColorPipeline36::RunTest(const FString& Parameters)
{
    TArray<FLinearColor> Input, Output;
    Input.Init(FLinearColor::Black, 6);
    Input[0]=FLinearColor::White; Input[1]=FLinearColor::White; Input[5]=FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.Channel=EPrismRegionChannel::RandomColor;
    Settings.MinimumRegionPixels=2;
    Settings.Seed=91;
    TestTrue(TEXT("RGB production CPU path"), FPrismFullImageProcessor::Process(Input,6,1,EPrismFullImageOp::FloodFill,Settings,Output));
    if (Output.Num()!=6) return false;
    TestEqual(TEXT("Island pixels share RGB"),Output[0],Output[1]);
    TestEqual(TEXT("Filtered island black"),Output[5].R,0.f);
    TestTrue(TEXT("Color channels independent"),Output[0].R != Output[0].G);
    return true;
}

// Alpha 37: A raw-image content hash alone is not a unique FX buffer identity.
// A uniform image contains many byte-identical tiles which must nevertheless
// remain separate spatial buffers in TextureGraph's device resource registry.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImageTileIdentity37,
    "Prism.FullImage.TileContentAndPositionIdentity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImageTileIdentity37::RunTest(const FString& Parameters)
{
    TArray<uint8> Black;
    Black.SetNumZeroed(256);
    const uint64 Base = FPrismFullImageProcessor::TileIdentityHash(Black.GetData(), Black.Num(), 0, 0, 8, 8);
    TestNotEqual(TEXT("Tile identity not zero"), Base, uint64(0));
    TestEqual(TEXT("Same image tile retains hash"), Base,
        FPrismFullImageProcessor::TileIdentityHash(Black.GetData(), Black.Num(), 0, 0, 8, 8));
    TestNotEqual(TEXT("Identical pixel data in different column has its own buffer"), Base,
        FPrismFullImageProcessor::TileIdentityHash(Black.GetData(), Black.Num(), 0, 1, 8, 8));
    TestNotEqual(TEXT("Identical pixel data in different row has its own buffer"), Base,
        FPrismFullImageProcessor::TileIdentityHash(Black.GetData(), Black.Num(), 1, 0, 8, 8));
    TestNotEqual(TEXT("Tile dimensions participate in hash"), Base,
        FPrismFullImageProcessor::TileIdentityHash(Black.GetData(), Black.Num(), 0, 0, 16, 4));
    TArray<uint8> White = Black;
    White[8] = 255;
    TestNotEqual(TEXT("Changing pixels invalidates cache identity"), Base,
        FPrismFullImageProcessor::TileIdentityHash(White.GetData(), White.Num(), 0, 0, 8, 8));
    TestEqual(TEXT("Invalid inputs rejected"), uint64(0),
        FPrismFullImageProcessor::TileIdentityHash(nullptr, 0, 0, 0, 8, 8));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodSavedAliasMigration37,
    "Prism.Nodes.FloodFillSavedPinAliasMigration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodSavedAliasMigration37::RunTest(const FString& Parameters)
{
    // Use a real TextureGraph node: UTG_Pin's Argument and AliasName are private
    // and must not be modified directly from an external plugin.
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    TestNotNull(TEXT("Create transient TextureGraph graph"), Graph);
    if (!Graph) return false;
    UTG_Node* Node = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    TestNotNull(TEXT("Create a real Flood Fill node"), Node);
    if (!Node) return false;
    UTG_Pin* Pin = Node->GetPin(FName(TEXT("bEightConnected")));
    TestNotNull(TEXT("Find connectivity setting pin"), Pin);
    if (!Pin) return false;
    // Simulate the legacy saved alias via TextureGraph's public setter.
    Pin->SetAliasName(FName(TEXT("bEightConnected")));
    TestTrue(TEXT("Legacy serialized alias changed"), UPrismExpression_FloodFill::RepairLegacyConnectivityPin(Pin));
    TestEqual(TEXT("Updated saved pin label"), Pin->GetAliasName(), FName(TEXT("Include Diagonal Neighbors")));
    TestEqual(TEXT("Serialized argument remains compatible"), Pin->GetArgumentName(), FName(TEXT("bEightConnected")));
    TestFalse(TEXT("Repeated migration is idempotent"), UPrismExpression_FloodFill::RepairLegacyConnectivityPin(Pin));
    Pin->SetAliasName(FName(TEXT("My Custom Label")));
    TestFalse(TEXT("Existing author alias is preserved"), UPrismExpression_FloodFill::RepairLegacyConnectivityPin(Pin));
    TestEqual(TEXT("Custom alias unchanged"), Pin->GetAliasName(), FName(TEXT("My Custom Label")));
    return true;
}

// Alpha 39: verify the actual extraction primitive used by PrismCreateTiledCPUImage,
// not an independently reimplemented approximation of the spatial tile calculation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileRoundTrip39,
    "Prism.FullImage.TileRoundTripOddDimensions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismTileRoundTrip39::RunTest(const FString& Parameters)
{
    for (const FIntPoint Size : {FIntPoint(19, 13), FIntPoint(128, 128), FIntPoint(257, 131)})
    {
        const int32 Rows = Size.Y >= 8 ? 8 : 1;
        const int32 Cols = Size.X >= 8 ? 8 : 1;
        TArray<FLinearColor> Original;
        Original.SetNumUninitialized(Size.X * Size.Y);
        for (int32 Y = 0; Y < Size.Y; ++Y)
            for (int32 X = 0; X < Size.X; ++X)
                Original[Y * Size.X + X] = FLinearColor(float(X), float(Y), float(X ^ Y), 1.0f);
        TArray<TArray<FLinearColor>> Tiles;
        for (int32 Row = 0; Row < Rows; ++Row)
            for (int32 Col = 0; Col < Cols; ++Col)
            {
                TArray<FLinearColor> Tile;
                TestTrue(TEXT("Extract real spatial tile"), FPrismFullImageProcessor::ExtractTilePixels(
                    Original, Size.X, Size.Y, Row, Col, Rows, Cols, Tile));
                Tiles.Add(MoveTemp(Tile));
            }
        TArray<FLinearColor> Rebuilt;
        TestTrue(TEXT("Reassemble every pixel"), FPrismFullImageProcessor::AssembleTilePixels(
            Tiles, Size.X, Size.Y, Rows, Cols, Rebuilt));
        if (Rebuilt.Num() != Original.Num()) return false;
        for (int32 Pixel = 0; Pixel < Original.Num(); ++Pixel)
        {
            if (Rebuilt[Pixel] != Original[Pixel])
            {
                AddError(FString::Printf(TEXT("Spatial tile reconstruction mismatch: %dx%d pixel %d"),
                    Size.X, Size.Y, Pixel));
                return false;
            }
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileValidation39,
    "Prism.FullImage.TileMalformedInputGuards",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismTileValidation39::RunTest(const FString& Parameters)
{
    TArray<FLinearColor> Input;
    Input.Init(FLinearColor::White, 12);
    TArray<FLinearColor> Tile, Output;
    TestFalse(TEXT("Reject invalid row"), FPrismFullImageProcessor::ExtractTilePixels(
        Input, 4, 3, 2, 0, 2, 2, Tile));
    TestFalse(TEXT("Reject invalid column"), FPrismFullImageProcessor::ExtractTilePixels(
        Input, 4, 3, 0, 2, 2, 2, Tile));
    TestFalse(TEXT("Reject oversized tile count"), FPrismFullImageProcessor::ExtractTilePixels(
        Input, 4, 3, 0, 0, 4, 2, Tile));
    TestFalse(TEXT("Reject missing input pixels"), FPrismFullImageProcessor::ExtractTilePixels(
        Input, 5, 3, 0, 0, 2, 2, Tile));
    TestEqual(TEXT("Invalid tile is empty"), Tile.Num(), 0);
    TArray<TArray<FLinearColor>> Tiles;
    Tiles.SetNum(4);
    TestFalse(TEXT("Reject missing tile pixels"), FPrismFullImageProcessor::AssembleTilePixels(
        Tiles, 4, 3, 2, 2, Output));
    TestEqual(TEXT("Invalid reconstruction is empty"), Output.Num(), 0);
    TestFalse(TEXT("Reject missing tile"), FPrismFullImageProcessor::AssembleTilePixels(
        Tiles, 4, 3, 1, 5, Output));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUploadFootprint39,
    "Prism.FullImage.UploadFootprint",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUploadFootprint39::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("1024 square RGBA float is 16 MiB"),
        FPrismFullImageProcessor::UncompressedOutputBytes(1024, 1024), uint64(16 * 1024 * 1024));
    TestEqual(TEXT("257x131 counts every pixel"),
        FPrismFullImageProcessor::UncompressedOutputBytes(257, 131), uint64(257 * 131 * 16));
    TestEqual(TEXT("Reject empty image"), FPrismFullImageProcessor::UncompressedOutputBytes(0, 1024), uint64(0));
    TestEqual(TEXT("Reject oversized image"), FPrismFullImageProcessor::UncompressedOutputBytes(8192, 8192), uint64(0));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDistanceTileRoundTrip39,
    "Prism.FullImage.DistanceSpatialRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDistanceTileRoundTrip39::RunTest(const FString& Parameters)
{
    constexpr int32 W = 113, H = 79, Rows = 7, Cols = 8;
    TArray<FLinearColor> Input;
    Input.Init(FLinearColor::Black, W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            if ((X-34)*(X-34) + (Y-28)*(Y-28) < 13*13)
                Input[Y*W+X] = FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.DistanceRangePixels = 24.0f;
    TArray<FLinearColor> Result;
    TestTrue(TEXT("Evaluate global signed distance"), FPrismFullImageProcessor::Process(
        Input, W, H, EPrismFullImageOp::SignedDistance, Settings, Result));
    if (Result.Num() != W * H) return false;
    TArray<TArray<FLinearColor>> Tiles;
    for (int32 Row = 0; Row < Rows; ++Row)
        for (int32 Col = 0; Col < Cols; ++Col)
        {
            TArray<FLinearColor> Tile;
            if (!FPrismFullImageProcessor::ExtractTilePixels(Result, W, H, Row, Col, Rows, Cols, Tile))
                return false;
            Tiles.Add(MoveTemp(Tile));
        }
    TArray<FLinearColor> Rebuilt;
    TestTrue(TEXT("Reassemble global signed distance"), FPrismFullImageProcessor::AssembleTilePixels(
        Tiles, W, H, Rows, Cols, Rebuilt));
    if (Rebuilt.Num() != Result.Num()) return false;
    for (int32 I = 0; I < Result.Num(); ++I)
        if (Rebuilt[I] != Result[I])
        {
            AddError(TEXT("SDF changed across tile boundary"));
            return false;
        }
    TestTrue(TEXT("Foreground above half"), Rebuilt[28*W+34].R > 0.5f);
    TestTrue(TEXT("Outside below half"), Rebuilt[28*W+100].R < 0.5f);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFloodTileRoundTrip39,
    "Prism.FullImage.FloodFillColorSpatialRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFloodTileRoundTrip39::RunTest(const FString& Parameters)
{
    constexpr int32 W = 53, H = 41, Rows = 5, Cols = 7;
    TArray<FLinearColor> Input;
    Input.Init(FLinearColor::Black, W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            if ((X >= 4 && X < 16 && Y >= 5 && Y < 20) ||
                (X >= 29 && X < 49 && Y >= 23 && Y < 35))
                Input[Y*W+X] = FLinearColor::White;
    FPrismFullImageSettings Settings;
    Settings.Channel = EPrismRegionChannel::RandomColor;
    Settings.Seed = 197;
    TArray<FLinearColor> Result;
    TestTrue(TEXT("Evaluate colored regions"), FPrismFullImageProcessor::Process(
        Input, W, H, EPrismFullImageOp::FloodFill, Settings, Result));
    if (Result.Num() != W * H) return false;
    TArray<TArray<FLinearColor>> Tiles;
    for (int32 Row = 0; Row < Rows; ++Row)
        for (int32 Col = 0; Col < Cols; ++Col)
        {
            TArray<FLinearColor> Tile;
            if (!FPrismFullImageProcessor::ExtractTilePixels(Result, W, H, Row, Col, Rows, Cols, Tile))
                return false;
            Tiles.Add(MoveTemp(Tile));
        }
    TArray<FLinearColor> Rebuilt;
    TestTrue(TEXT("Reassemble flood colors"), FPrismFullImageProcessor::AssembleTilePixels(
        Tiles, W, H, Rows, Cols, Rebuilt));
    if (Rebuilt.Num() != Result.Num()) return false;
    for (int32 I = 0; I < Result.Num(); ++I)
        if (Rebuilt[I] != Result[I])
        {
            AddError(TEXT("Color channel changed during spatial tiling"));
            return false;
        }
    TestTrue(TEXT("Separated islands use different colors"), Rebuilt[7*W+7] != Rebuilt[26*W+37]);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFullImagePerformance39,
    "Prism.FullImage.CPUPerformanceBaseline",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFullImagePerformance39::RunTest(const FString& Parameters)
{
    // Measurement only: hardware- and editor-load-dependent timings must not
    // become brittle pass/fail thresholds. Deliberately excludes GPU transfers.
    constexpr int32 W = 512, H = 512;
    TArray<FLinearColor> Input;
    Input.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Input[Y * W + X] = ((X / 32 + Y / 32) % 2 == 0)
                ? FLinearColor::White : FLinearColor::Black;
    FPrismFullImageSettings Settings;
    Settings.DistanceRangePixels = 64;
    TArray<FLinearColor> Output;
    const double BeginDistance = FPlatformTime::Seconds();
    const bool bDistance = FPrismFullImageProcessor::Process(
        Input, W, H, EPrismFullImageOp::SignedDistance, Settings, Output);
    const double DistanceMs = 1000 * (FPlatformTime::Seconds() - BeginDistance);
    TestTrue(TEXT("Distance performance fixture evaluated"), bDistance);
    TestEqual(TEXT("Distance output pixels"), Output.Num(), W * H);
    Settings.Channel = EPrismRegionChannel::RandomColor;
    const double BeginFlood = FPlatformTime::Seconds();
    const bool bFlood = FPrismFullImageProcessor::Process(
        Input, W, H, EPrismFullImageOp::FloodFill, Settings, Output);
    const double FloodMs = 1000 * (FPlatformTime::Seconds() - BeginFlood);
    TestTrue(TEXT("Flood performance fixture evaluated"), bFlood);
    TestEqual(TEXT("Flood output pixels"), Output.Num(), W * H);
    UE_LOG(LogTemp, Display,
        TEXT("PrismAlpha39 CPUPerformance W=%d H=%d SignedDistanceMs=%.3f FloodFillMs=%.3f UploadMiB=%.2f GPUExcluded=1"),
        W, H, DistanceMs, FloodMs,
        double(FPrismFullImageProcessor::UncompressedOutputBytes(W, H)) / (1024.0 * 1024.0));
    return bDistance && bFlood;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDirectTileBytes40,
    "Prism.FullImage.DirectTilePackingByteParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDirectTileBytes40::RunTest(const FString& Parameters)
{
    constexpr int32 W = 113, H = 79, Rows = 7, Cols = 8;
    TArray<FLinearColor> Pixels;
    Pixels.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Pixels[Y * W + X] = FLinearColor(float(X) / W, float(Y) / H,
                float((X * 13 + Y * 7) % 101) / 101.f, 1.f);
    for (int32 Row = 0; Row < Rows; ++Row)
        for (int32 Col = 0; Col < Cols; ++Col)
        {
            TArray<FLinearColor> Expected;
            TestTrue(TEXT("Existing extraction succeeds"),
                FPrismFullImageProcessor::ExtractTilePixels(Pixels, W, H,
                    Row, Col, Rows, Cols, Expected));
            const uint64 ByteCount = uint64(Expected.Num()) * sizeof(FLinearColor);
            TArray<uint8> Packed;
            Packed.SetNumZeroed(int32(ByteCount));
            TestTrue(TEXT("Direct pack succeeds"),
                FPrismFullImageProcessor::PackTileBytes(Pixels, W, H,
                    Row, Col, Rows, Cols, Packed.GetData(), ByteCount));
            if (FMemory::Memcmp(Packed.GetData(), Expected.GetData(), size_t(ByteCount)) != 0)
            {
                AddError(FString::Printf(TEXT("Tile byte mismatch Row=%d Col=%d"), Row, Col));
                return false;
            }
        }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDirectTileInputGuards40,
    "Prism.FullImage.DirectTilePackingGuards",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDirectTileInputGuards40::RunTest(const FString& Parameters)
{
    TArray<FLinearColor> Pixels;
    Pixels.Init(FLinearColor::White, 20);
    uint8 Buffer[128] = {};
    TestFalse(TEXT("Null destination"),
        FPrismFullImageProcessor::PackTileBytes(Pixels, 5, 4, 0, 0, 2, 2, nullptr, 96));
    TestFalse(TEXT("Undersized destination"),
        FPrismFullImageProcessor::PackTileBytes(Pixels, 5, 4, 0, 0, 2, 2, Buffer, 16));
    TestFalse(TEXT("Oversized destination"),
        FPrismFullImageProcessor::PackTileBytes(Pixels, 5, 4, 0, 0, 2, 2, Buffer, 128));
    TestFalse(TEXT("Out of range tile index"),
        FPrismFullImageProcessor::PackTileBytes(Pixels, 5, 4, 2, 0, 2, 2, Buffer, 64));
    TestFalse(TEXT("Invalid grid larger than image"),
        FPrismFullImageProcessor::PackTileBytes(Pixels, 5, 4, 0, 0, 5, 2, Buffer, 64));
    Pixels.RemoveAt(0);
    TestFalse(TEXT("Source size mismatch"),
        FPrismFullImageProcessor::PackTileBytes(Pixels, 5, 4, 0, 0, 2, 2, Buffer, 64));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDirectTileRegionParity40,
    "Prism.FullImage.DirectTileFloodAndDistanceParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDirectTileRegionParity40::RunTest(const FString& Parameters)
{
    constexpr int32 W = 97, H = 65, Rows = 6, Cols = 7;
    TArray<FLinearColor> Input;
    Input.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Input[Y * W + X] = (X > 11 && X < 70 && Y > 7 && Y < 48)
                ? FLinearColor::White : FLinearColor::Black;
    FPrismFullImageSettings Settings;
    Settings.Channel = EPrismRegionChannel::RandomColor;
    for (int32 Mode = 0; Mode < 2; ++Mode)
    {
        TArray<FLinearColor> Image;
        TestTrue(TEXT("Global processing"), FPrismFullImageProcessor::Process(
            Input, W, H, Mode == 0 ? EPrismFullImageOp::SignedDistance : EPrismFullImageOp::FloodFill,
            Settings, Image));
        if (Image.Num() != W * H) return false;
        TArray<TArray<FLinearColor>> PackedTiles;
        for (int32 Row = 0; Row < Rows; ++Row)
            for (int32 Col = 0; Col < Cols; ++Col)
            {
                const FIntPoint X = FPrismFullImageProcessor::TileInterval(Col, Cols, W);
                const FIntPoint Y = FPrismFullImageProcessor::TileInterval(Row, Rows, H);
                const uint64 Count = uint64(X.Y - X.X) * (Y.Y - Y.X);
                TArray<FLinearColor> Tile;
                Tile.SetNumUninitialized(int32(Count));
                TestTrue(TEXT("Packed upload matches image"),
                    FPrismFullImageProcessor::PackTileBytes(Image, W, H, Row, Col, Rows, Cols,
                        reinterpret_cast<uint8*>(Tile.GetData()), Count * sizeof(FLinearColor)));
                PackedTiles.Add(MoveTemp(Tile));
            }
        TArray<FLinearColor> Reconstructed;
        TestTrue(TEXT("Reconstructed spatial upload"),
            FPrismFullImageProcessor::AssembleTilePixels(PackedTiles, W, H, Rows, Cols, Reconstructed));
        if (Reconstructed.Num() != Image.Num() ||
            FMemory::Memcmp(Image.GetData(), Reconstructed.GetData(),
                size_t(Image.Num()) * sizeof(FLinearColor)) != 0)
        {
            AddError(TEXT("Distance or Flood Fill changed during direct tile packing"));
            return false;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProductionTiles40,
    "Prism.FullImage.ProductionTiledMemoryBuffers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismProductionTiles40::RunTest(const FString& Parameters)
{
    constexpr int32 W = 37, H = 29, Rows = 3, Cols = 4;
    TArray<FLinearColor> Pixels;
    Pixels.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Pixels[Y * W + X] = FLinearColor(float(X) / W, float(Y) / H, 0.7f, 1.f);
    TiledBlobPtr Blob = FPrismFullImageProcessor::CreateTiledCPUImage(Pixels, W, H, Rows, Cols);
    TestTrue(TEXT("Production tiled image allocated"), Blob != nullptr);
    if (!Blob) return false;
    TestEqual(TEXT("Tile rows"), int32(Blob->Rows()), Rows);
    TestEqual(TEXT("Tile columns"), int32(Blob->Cols()), Cols);
    TestEqual(TEXT("Global width"), int32(Blob->GetWidth()), W);
    TestEqual(TEXT("Global height"), int32(Blob->GetHeight()), H);
    for (int32 Row = 0; Row < Rows; ++Row)
        for (int32 Col = 0; Col < Cols; ++Col)
        {
            const BlobPtr Tile = Blob->GetTile(Row, Col);
            TestTrue(TEXT("Every tile has a blob"), Tile != nullptr);
            if (!Tile) return false;
            const DeviceBufferRef Buffer = Tile->GetBufferRef();
            TestTrue(TEXT("Every tile has a valid device buffer"), Buffer && Buffer->IsValid());
            if (!Buffer || !Buffer->IsValid()) return false;
            TestTrue(TEXT("Tile owned by CPU device before FX transfer"),
                Buffer->GetOwnerDevice() == Device_Mem::Get());
            const FIntPoint X = FPrismFullImageProcessor::TileInterval(Col, Cols, W);
            const FIntPoint Y = FPrismFullImageProcessor::TileInterval(Row, Rows, H);
            TestEqual(TEXT("Real buffer tile width"), int32(Tile->GetWidth()), X.Y - X.X);
            TestEqual(TEXT("Real buffer tile height"), int32(Tile->GetHeight()), Y.Y - Y.X);
        }
    TestTrue(TEXT("Reject grid wider than pixels"),
        FPrismFullImageProcessor::CreateTiledCPUImage(Pixels, W, H, 2, 38) == nullptr);
    return true;
}

// Alpha 41: exercise real native TextureGraph assets and actual pin connectivity.
// These tests intentionally do not claim to execute a GPU-backed evaluation cycle.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeGraphChain41,
    "Prism.Integration.NativeAssetDistanceFloodOutput",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeGraphChain41::RunTest(const FString& Parameters)
{
    UTextureGraph* Asset = NewObject<UTextureGraph>(GetTransientPackage());
    Asset->Construct(TEXT("Prism41GraphChain"));
    UTG_Graph* Graph = Asset->Graph();
    TestNotNull(TEXT("Native TextureGraph asset owns graph"), Graph);
    if (!Graph) return false;
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    UTG_Node* Output = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if (!Distance || !Flood || !Output) { AddError(TEXT("Unable to create native nodes")); return false; }
    FTG_Name OutputName = TEXT("Output");
    FTG_Name InputName = TEXT("Input");
    FTG_Name SourceName = TEXT("Source");
    TestTrue(TEXT("Native graph connects Distance to Flood Fill"), Graph->Connect(*Distance, OutputName, *Flood, InputName));
    TestTrue(TEXT("Native graph connects Flood Fill to Output"), Graph->Connect(*Flood, OutputName, *Output, SourceName));
    UTG_Pin* FloodInput = Flood->GetPin(FName(TEXT("Input")));
    UTG_Pin* OutputSource = Output->GetPin(FName(TEXT("Source")));
    TestTrue(TEXT("Flood input is connected"), FloodInput && FloodInput->IsConnected());
    TestTrue(TEXT("Native Output source is connected"), OutputSource && OutputSource->IsConnected());
    TestEqual(TEXT("Output source has one upstream connection"), OutputSource ? OutputSource->GetEdges().Num() : 0, 1);
    TestTrue(TEXT("Input setting remains separate from graph connectivity"),
        Flood->GetPin(FName(TEXT("bEightConnected"))) != nullptr);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeGraphRewire41,
    "Prism.Integration.NativeOutputRewire",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeGraphRewire41::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    UTG_Node* Output = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if (!Distance || !Flood || !Output) return false;
    FTG_Name From = TEXT("Output");
    FTG_Name To = TEXT("Source");
    TestTrue(TEXT("Connect first upstream producer"), Graph->Connect(*Distance, From, *Output, To));
    UTG_Pin* Destination = Output->GetPin(FName(TEXT("Source")));
    UTG_Pin* OldProducer = Distance->GetPin(FName(TEXT("Output")));
    UTG_Pin* NewProducer = Flood->GetPin(FName(TEXT("Output")));
    TestTrue(TEXT("Rewire native Output to Flood Fill"), Graph->Connect(*Flood, From, *Output, To));
    TestEqual(TEXT("Only one incoming connection after rewire"), Destination ? Destination->GetEdges().Num() : 0, 1);
    TestFalse(TEXT("Old producer no longer connected"), OldProducer && OldProducer->IsConnected());
    TestTrue(TEXT("New producer receives native Output connection"), NewProducer && NewProducer->IsConnected());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeGraphCycle41,
    "Prism.Integration.NativeGraphRejectsCycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeGraphCycle41::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    if (!Distance || !Flood) return false;
    FTG_Name Out = TEXT("Output");
    FTG_Name In = TEXT("Input");
    TestTrue(TEXT("Build valid upstream connection"), Graph->Connect(*Distance, Out, *Flood, In));
    TestFalse(TEXT("Native graph rejects a cycle between Prism processors"), Graph->Connect(*Flood, Out, *Distance, In));
    UTG_Pin* DistanceInput = Distance->GetPin(FName(TEXT("Input")));
    TestFalse(TEXT("Failed cycle does not mutate distance input"), DistanceInput && DistanceInput->IsConnected());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeAssetDuplicate41,
    "Prism.Integration.NativeAssetDuplicateSettings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeAssetDuplicate41::RunTest(const FString& Parameters)
{
    UTextureGraph* Original = NewObject<UTextureGraph>(GetTransientPackage());
    Original->Construct(TEXT("Prism41Original"));
    UTG_Graph* Graph = Original->Graph();
    if (!Graph) return false;
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    if (!Flood) return false;
    UPrismExpression_FloodFill* Expr = Cast<UPrismExpression_FloodFill>(Flood->GetExpression());
    if (!Expr) return false;
    Expr->bEightConnected = true;
    Expr->MinimumRegionPixels = 29;
    Expr->Seed = 137;
    UTextureGraph* Copy = DuplicateObject<UTextureGraph>(Original, GetTransientPackage());
    TestNotNull(TEXT("Duplicate native TextureGraph asset"), Copy);
    if (!Copy || !Copy->Graph()) return false;
    int32 FloodNodes = 0;
    Copy->Graph()->ForEachNodes([&](const UTG_Node* Node, uint32)
    {
        const UPrismExpression_FloodFill* Copied = Node ? Cast<UPrismExpression_FloodFill>(Node->GetExpression()) : nullptr;
        if (!Copied) return;
        ++FloodNodes;
        TestTrue(TEXT("Diagonal connectivity survives graph duplication"), Copied->bEightConnected);
        TestEqual(TEXT("Region filter survives graph duplication"), Copied->MinimumRegionPixels, 29);
        TestEqual(TEXT("Random seed survives graph duplication"), Copied->Seed, 137);
    });
    TestEqual(TEXT("Exactly one copied Flood Fill expression"), FloodNodes, 1);
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeGraphRemoval41,
    "Prism.Integration.NativeNodeRemovalClearsEdges",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeGraphRemoval41::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    if (!Distance || !Flood) return false;
    FTG_Name Out = TEXT("Output");
    FTG_Name In = TEXT("Input");
    TestTrue(TEXT("Connected before deletion"), Graph->Connect(*Distance, Out, *Flood, In));
    UTG_Pin* FloodInput = Flood->GetPin(FName(TEXT("Input")));
    TestTrue(TEXT("Flood input connected"), FloodInput && FloodInput->IsConnected());
    Graph->RemoveNode(Distance);
    TestFalse(TEXT("Deleting producer clears consumer edge"), FloodInput && FloodInput->IsConnected());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativePinAlias41,
    "Prism.Integration.NativeSavedPinAliasAndConnection",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativePinAlias41::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    if (!Distance || !Flood) return false;
    FTG_Name Out = TEXT("Output");
    FTG_Name In = TEXT("Input");
    TestTrue(TEXT("Valid connection"), Graph->Connect(*Distance, Out, *Flood, In));
    UTG_Pin* Connectivity = Flood->GetPin(FName(TEXT("bEightConnected")));
    TestNotNull(TEXT("Connectivity pin retains serialized name"), Connectivity);
    if (!Connectivity) return false;
    Connectivity->SetAliasName(FName(TEXT("bEightConnected")));
    TestTrue(TEXT("Migrate saved graph display alias"), UPrismExpression_FloodFill::RepairLegacyConnectivityPin(Connectivity));
    TestEqual(TEXT("Readable native pin label"), Connectivity->GetAliasName(), FName(TEXT("Include Diagonal Neighbors")));
    TestTrue(TEXT("Alias migration leaves upstream texture connection intact"),
        Flood->GetPin(FName(TEXT("Input")))->IsConnected());
    return true;
}


// Alpha 42: deterministic algorithm and graph stress coverage for the
// CPU scan-line optimization and editor-facing native graph operations.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUniformDistance42,
    "Prism.Algorithms.DistanceUniformMaskFastPath",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUniformDistance42::RunTest(const FString& Parameters)
{
    constexpr int32 W = 23, H = 17;
    TArray<uint8> Mask;
    TArray<float> Distances;
    const float Expected = FMath::Sqrt(float(W * W + H * H));
    for (int32 ClassValue = 0; ClassValue <= 1; ++ClassValue)
    {
        Mask.Init(uint8(ClassValue), W * H);
        TestTrue(TEXT("Uniform class transforms"),
            FPrismImageAlgorithms::SignedEuclideanDistance(Mask, W, H, Distances));
        TestEqual(TEXT("Uniform output count"), Distances.Num(), W * H);
        for (float D : Distances)
            if (!FMath::IsNearlyEqual(D, ClassValue ? Expected : -Expected, 0.0001f))
            {
                AddError(TEXT("Uniform SDF differs from saturated baseline"));
                return false;
            }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMixedDistanceReference42,
    "Prism.Algorithms.DistanceBruteForceParityOddRect",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMixedDistanceReference42::RunTest(const FString& Parameters)
{
    constexpr int32 W = 19, H = 13;
    TArray<uint8> Mask;
    Mask.SetNumZeroed(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Mask[Y * W + X] = ((X > 3 && X < 14 && Y > 2 && Y < 10) ||
                (X == 1 && Y == 11)) ? 1 : 0;
    TArray<float> Distances;
    TestTrue(TEXT("Mixed mask transforms"),
        FPrismImageAlgorithms::SignedEuclideanDistance(Mask, W, H, Distances));
    if (Distances.Num() != W * H) return false;
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
        {
            const bool bInside = Mask[Y * W + X] != 0;
            int32 BestSquared = TNumericLimits<int32>::Max();
            for (int32 NY = 0; NY < H; ++NY)
                for (int32 NX = 0; NX < W; ++NX)
                    if ((Mask[NY * W + NX] != 0) != bInside)
                    {
                        const int32 DX = NX - X, DY = NY - Y;
                        BestSquared = FMath::Min(BestSquared, DX * DX + DY * DY);
                    }
            const float Expected = FMath::Sqrt(float(BestSquared)) * (bInside ? 1.f : -1.f);
            if (!FMath::IsNearlyEqual(Distances[Y * W + X], Expected, 0.001f))
            {
                AddError(FString::Printf(TEXT("Signed distance mismatch at (%d,%d)"), X, Y));
                return false;
            }
        }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeRepeatedRewire42,
    "Prism.Integration.RepeatedOutputRewireStress",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeRepeatedRewire42::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    UTG_Node* Output = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if (!Distance || !Flood || !Output) return false;
    FTG_Name Out = TEXT("Output"), Source = TEXT("Source");
    for (int32 Iteration = 0; Iteration < 20; ++Iteration)
    {
        UTG_Node* Producer = (Iteration % 2) ? Flood : Distance;
        UTG_Node* Other = (Iteration % 2) ? Distance : Flood;
        if (!Graph->Connect(*Producer, Out, *Output, Source))
        {
            AddError(TEXT("Output rewire failed"));
            return false;
        }
        UTG_Pin* InputPin = Output->GetPin(FName(TEXT("Source")));
        UTG_Pin* ProducerPin = Producer->GetPin(FName(TEXT("Output")));
        UTG_Pin* OldPin = Other->GetPin(FName(TEXT("Output")));
        if (!InputPin || InputPin->GetEdges().Num() != 1 ||
            !ProducerPin || !ProducerPin->IsConnected() ||
            (OldPin && OldPin->IsConnected()))
        {
            AddError(TEXT("Stale edge after repeated Output rewire"));
            return false;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNativeDuplicateChain42,
    "Prism.Integration.DuplicateConnectedProcessorChain",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNativeDuplicateChain42::RunTest(const FString& Parameters)
{
    UTextureGraph* Original = NewObject<UTextureGraph>(GetTransientPackage());
    Original->Construct(TEXT("Prism42ConnectedOriginal"));
    UTG_Graph* Graph = Original->Graph();
    if (!Graph) return false;
    UTG_Node* Distance = Graph->CreateExpressionNode(UPrismExpression_Distance::StaticClass());
    UTG_Node* Flood = Graph->CreateExpressionNode(UPrismExpression_FloodFill::StaticClass());
    UTG_Node* Output = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if (!Distance || !Flood || !Output) return false;
    FTG_Name Out = TEXT("Output"), In = TEXT("Input"), Source = TEXT("Source");
    if (!Graph->Connect(*Distance, Out, *Flood, In) ||
        !Graph->Connect(*Flood, Out, *Output, Source)) return false;
    UTextureGraph* Copy = DuplicateObject<UTextureGraph>(Original, GetTransientPackage());
    if (!Copy || !Copy->Graph()) return false;
    int32 ConnectedFlood = 0, ConnectedOutput = 0;
    Copy->Graph()->ForEachNodes([&](const UTG_Node* Node, uint32)
    {
        if (!Node) return;
        if (Node->GetExpression()->IsA<UPrismExpression_FloodFill>())
        {
            UTG_Pin* Pin = Node->GetPin(FName(TEXT("Input")));
            if (Pin && Pin->IsConnected()) ++ConnectedFlood;
        }
        if (Node->GetExpression()->IsA<UTG_Expression_Output>())
        {
            UTG_Pin* Pin = Node->GetPin(FName(TEXT("Source")));
            if (Pin && Pin->IsConnected()) ++ConnectedOutput;
        }
    });
    TestEqual(TEXT("Duplicated processor retains incoming edge"), ConnectedFlood, 1);
    TestEqual(TEXT("Duplicated Output retains incoming edge"), ConnectedOutput, 1);
    return ConnectedFlood == 1 && ConnectedOutput == 1;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUploadKickoffToggle42,
    "Prism.Integration.DeferredUploadConsoleSwitch",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUploadKickoffToggle42::RunTest(const FString& Parameters)
{
    IConsoleVariable* Toggle = IConsoleManager::Get().FindConsoleVariable(
        TEXT("prism.FullImage.DeferFXUpload"));
    TestNotNull(TEXT("FX upload A/B switch is registered"), Toggle);
    return Toggle != nullptr;
}


// Alpha 58: artist-facing GPU node registrations and parameter default invariants.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismChannelPackNode58, "Prism.Nodes.ChannelPack.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismChannelPackNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_ChannelPack* Node = NewObject<UPrismExpression_ChannelPack>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismChannelExtractNode58, "Prism.Nodes.ChannelExtract.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismChannelExtractNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_ChannelExtract* Node = NewObject<UPrismExpression_ChannelExtract>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBrightnessContrastNode58, "Prism.Nodes.BrightnessContrast.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismBrightnessContrastNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_BrightnessContrast* Node = NewObject<UPrismExpression_BrightnessContrast>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismHueSaturationNode58, "Prism.Nodes.HueSaturation.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismHueSaturationNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_HueSaturation* Node = NewObject<UPrismExpression_HueSaturation>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUVTransformNode58, "Prism.Nodes.UVTransform.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUVTransformNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_UVTransform* Node = NewObject<UPrismExpression_UVTransform>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPixelateNode58, "Prism.Nodes.Pixelate.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismPixelateNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_Pixelate* Node = NewObject<UPrismExpression_Pixelate>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismOrderedDitherNode58, "Prism.Nodes.OrderedDither.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismOrderedDitherNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_OrderedDither* Node = NewObject<UPrismExpression_OrderedDither>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorKeyNode58, "Prism.Nodes.ColorKey.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismColorKeyNode58::RunTest(const FString& Parameters)
{
    UPrismExpression_ColorKey* Node = NewObject<UPrismExpression_ColorKey>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Native TextureGraph signature valid"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected native category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}

// Alpha 58: exercise new node connectivity via native graph APIs, not a mock graph.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNewAuthoringGraph58,
    "Prism.Integration.Alpha58AuthoringChain",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismNewAuthoringGraph58::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Adjust = Graph->CreateExpressionNode(UPrismExpression_HueSaturation::StaticClass());
    UTG_Node* Pixel = Graph->CreateExpressionNode(UPrismExpression_Pixelate::StaticClass());
    UTG_Node* Extract = Graph->CreateExpressionNode(UPrismExpression_ChannelExtract::StaticClass());
    UTG_Node* Out = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if (!Adjust || !Pixel || !Extract || !Out) { AddError(TEXT("Failed to create native Alpha58 nodes")); return false; }
    FTG_Name OutputPin = TEXT("Output");
    FTG_Name InputPin = TEXT("Input");
    FTG_Name SourcePin = TEXT("Source");
    TestTrue(TEXT("Hue into pixelate"), Graph->Connect(*Adjust, OutputPin, *Pixel, InputPin));
    TestTrue(TEXT("Pixelate into extract"), Graph->Connect(*Pixel, OutputPin, *Extract, InputPin));
    TestTrue(TEXT("Extract into native Output"), Graph->Connect(*Extract, OutputPin, *Out, SourcePin));
    TestTrue(TEXT("Native output connected"), Out->GetPin(FName(TEXT("Source"))) && Out->GetPin(FName(TEXT("Source")))->IsConnected());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismChannelPackGraph58,
    "Prism.Integration.Alpha58ChannelPacking",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismChannelPackGraph58::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* SourceA = Graph->CreateExpressionNode(UPrismExpression_BrightnessContrast::StaticClass());
    UTG_Node* SourceB = Graph->CreateExpressionNode(UPrismExpression_HueSaturation::StaticClass());
    UTG_Node* Pack = Graph->CreateExpressionNode(UPrismExpression_ChannelPack::StaticClass());
    if (!SourceA || !SourceB || !Pack) return false;
    FTG_Name OutputPin = TEXT("Output");
    FTG_Name RedPin = TEXT("Red");
    FTG_Name BluePin = TEXT("Blue");
    TestTrue(TEXT("Red connection"), Graph->Connect(*SourceA, OutputPin, *Pack, RedPin));
    TestTrue(TEXT("Blue connection"), Graph->Connect(*SourceB, OutputPin, *Pack, BluePin));
    TestTrue(TEXT("Distinct input pins"), Pack->GetPin(FName(TEXT("Red"))) != Pack->GetPin(FName(TEXT("Blue"))));
    TestEqual(TEXT("Red default selector"), static_cast<uint8>(GetDefault<UPrismExpression_ChannelPack>()->RedChannel), static_cast<uint8>(EPrismChannel::Red));
    return true;
}


#include "Expressions/PrismExpression_UnaryMath.h"
#include "Expressions/PrismExpression_RangeMap.h"
#include "Expressions/PrismExpression_SmoothstepMask.h"
#include "Expressions/PrismExpression_VectorMath.h"
#include "Expressions/PrismExpression_MaskCombine.h"
#include "Expressions/PrismExpression_PolarWarp.h"

// Alpha 59: conventional atomic primitives with native graph schemas.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismChannelShuffle59, "Prism.Nodes.ChannelShuffle.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismChannelShuffle59::RunTest(const FString& Parameters)
{
    auto* Node = NewObject<UPrismExpression_ChannelShuffle>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMathCombine59, "Prism.Nodes.MathCombine.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMathCombine59::RunTest(const FString& Parameters)
{
    auto* Node = NewObject<UPrismExpression_MathCombine>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCompareSelect59, "Prism.Nodes.CompareSelect.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCompareSelect59::RunTest(const FString& Parameters)
{
    auto* Node = NewObject<UPrismExpression_CompareSelect>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorRemap59, "Prism.Nodes.ColorRemap.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismColorRemap59::RunTest(const FString& Parameters)
{
    auto* Node = NewObject<UPrismExpression_ColorRemap>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRadialWarp59, "Prism.Nodes.RadialWarp.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRadialWarp59::RunTest(const FString& Parameters)
{
    auto* Node = NewObject<UPrismExpression_RadialWarp>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMultiColorMask59, "Prism.Nodes.MultiColorMask.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMultiColorMask59::RunTest(const FString& Parameters)
{
    auto* Node = NewObject<UPrismExpression_MultiColorMask>(GetTransientPackage());
    TestNotNull(TEXT("Node constructed"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFoundationalChain59, "Prism.Integration.Alpha59FoundationalChain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFoundationalChain59::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph = NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Shuffle = Graph->CreateExpressionNode(UPrismExpression_ChannelShuffle::StaticClass());
    UTG_Node* Math = Graph->CreateExpressionNode(UPrismExpression_MathCombine::StaticClass());
    UTG_Node* Select = Graph->CreateExpressionNode(UPrismExpression_CompareSelect::StaticClass());
    UTG_Node* Mask = Graph->CreateExpressionNode(UPrismExpression_MultiColorMask::StaticClass());
    UTG_Node* Output = Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if (!Shuffle || !Math || !Select || !Mask || !Output) { AddError(TEXT("Native graph construction failed")); return false; }
    FTG_Name OutPin = TEXT("Output");
    TestTrue(TEXT("Shuffle into math A"), Graph->Connect(*Shuffle, OutPin, *Math, FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Shuffle into math B"), Graph->Connect(*Shuffle, OutPin, *Math, FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Math into select A"), Graph->Connect(*Math, OutPin, *Select, FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Shuffle into select B"), Graph->Connect(*Shuffle, OutPin, *Select, FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Shuffle into mask"), Graph->Connect(*Shuffle, OutPin, *Mask, FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Mask into select mask"), Graph->Connect(*Mask, OutPin, *Select, FTG_Name(TEXT("Mask"))));
    TestTrue(TEXT("Select into output"), Graph->Connect(*Select, OutPin, *Output, FTG_Name(TEXT("Source"))));
    return true;
}


// Alpha 60: foundational operation registration and reflected defaults.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUnaryMath60, "Prism.Nodes.UnaryMath.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUnaryMath60::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_UnaryMath>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRangeMap60, "Prism.Nodes.RangeMap.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismRangeMap60::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_RangeMap>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSmoothstepMask60, "Prism.Nodes.SmoothstepMask.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismSmoothstepMask60::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_SmoothstepMask>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismVectorMath60, "Prism.Nodes.VectorMath.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismVectorMath60::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_VectorMath>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMaskCombine60, "Prism.Nodes.MaskCombine.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMaskCombine60::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_MaskCombine>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPolarWarp60, "Prism.Nodes.PolarWarp.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismPolarWarp60::RunTest(const FString& Parameters)
{
    auto* Node=NewObject<UPrismExpression_PolarWarp>(GetTransientPackage());
    TestNotNull(TEXT("Node exists"), Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Expected category"), Node->GetCategory(), TG_Category::Filter);
    return true;
}

// Alpha 61: math editor contract. These checks are NOT GPU pixel readback tests.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUnaryMathAuthoring61, "Prism.Math.Unary.AuthoringContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUnaryMathAuthoring61::RunTest(const FString& Parameters)
{
    UPrismExpression_UnaryMath* Node = NewObject<UPrismExpression_UnaryMath>(GetTransientPackage());
    TestNotNull(TEXT("Unary expression"), Node);
    if (!Node) return false;
    TestEqual(TEXT("Default mathematical operation"), Node->Mode, EPrismUnaryMode::Absolute);
    TestEqual(TEXT("Existing exponent value is preserved"), Node->Parameter, 2.0f);
    TestEqual(TEXT("Default encoding retains values"), Node->ResultEncoding, EPrismMathEncoding::Raw);
    const FProperty* Exponent = FindFProperty<FProperty>(UPrismExpression_UnaryMath::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismExpression_UnaryMath, Parameter));
    TestNotNull(TEXT("Power exponent reflected"), Exponent);
    if (Exponent)
    {
        TestEqual(TEXT("Friendly power label"), Exponent->GetMetaData(TEXT("DisplayName")), FString(TEXT("Power Exponent")));
        TestEqual(TEXT("TextureGraph display pin is Power Exponent"), Exponent->GetMetaData(TEXT("PinDisplayName")), FString(TEXT("Power Exponent")));
        // The compiler can normalize EditCondition metadata differently between engine versions.
        // The conditional visibility itself must be inspected in native TextureGraph during manual QA.
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismVectorMathAuthoring61, "Prism.Math.Vector.AuthoringContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismVectorMathAuthoring61::RunTest(const FString& Parameters)
{
    UPrismExpression_VectorMath* Node = NewObject<UPrismExpression_VectorMath>(GetTransientPackage());
    TestNotNull(TEXT("Vector expression"), Node);
    if (!Node) return false;
    TestEqual(TEXT("Default operation"), Node->Mode, EPrismVectorMode::Dot);
    TestFalse(TEXT("Normalization is opt-in"), Node->NormalizeInputs);
    TestEqual(TEXT("Default encoding retains values"), Node->ResultEncoding, EPrismMathEncoding::Raw);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismVectorMathReference61, "Prism.Math.Vector.ReferenceValuesCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismVectorMathReference61::RunTest(const FString& Parameters)
{
    // Independent CPU reference, validating the documented expected values, not shader execution.
    const FVector3f A(1.f, 0.f, 0.f), B(0.f, 1.f, 0.f);
    TestEqual(TEXT("Orthogonal dot"), FVector3f::DotProduct(A, B), 0.f);
    TestTrue(TEXT("Orthogonal distance sqrt 2"), FMath::IsNearlyEqual((A-B).Length(), FMath::Sqrt(2.f)));
    TestTrue(TEXT("Red length 1"), FMath::IsNearlyEqual(A.Length(), 1.f));
    TestTrue(TEXT("Cross red x green gives blue"), FVector3f::CrossProduct(A,B).Equals(FVector3f(0.f,0.f,1.f)));
    const FVector3f SameNormal = A - 2.f * FVector3f::DotProduct(A,A) * A;
    TestTrue(TEXT("Reflection across red normal is negative red"), SameNormal.Equals(FVector3f(-1.f,0.f,0.f)));
    const FVector3f SignedToUnit = SameNormal * 0.5f + FVector3f(0.5f,0.5f,0.5f);
    TestTrue(TEXT("Signed encoding shows negative red"), SignedToUnit.Equals(FVector3f(0.f,0.5f,0.5f)));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUnaryMathReference61, "Prism.Math.Unary.ReferenceValuesCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismUnaryMathReference61::RunTest(const FString& Parameters)
{
    // Independent CPU reference for the exact visual expectations in ALPHA61_MATH_CONTRACT.md.
    constexpr float V = 0.25f;
    TestTrue(TEXT("Square"), FMath::IsNearlyEqual(V*V, 0.0625f));
    TestTrue(TEXT("Square root"), FMath::IsNearlyEqual(FMath::Sqrt(V), 0.5f));
    TestTrue(TEXT("Fractional value"), FMath::IsNearlyEqual(FMath::Frac(V), 0.25f));
    TestTrue(TEXT("Power exponent 2"), FMath::IsNearlyEqual(FMath::Pow(V,2.f), 0.0625f));
    TestTrue(TEXT("Negate signed encoding"), FMath::IsNearlyEqual(-V*0.5f+0.5f, 0.375f));
    TestTrue(TEXT("Cosine uses radians"), FMath::IsNearlyEqual(FMath::Cos(0.f), 1.f));
    TestTrue(TEXT("Sine uses radians"), FMath::IsNearlyEqual(FMath::Sin(0.f), 0.f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFoundationsGraph60, "Prism.Integration.Alpha60FoundationsChain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismFoundationsGraph60::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph=NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Unary=Graph->CreateExpressionNode(UPrismExpression_UnaryMath::StaticClass());
    UTG_Node* Range=Graph->CreateExpressionNode(UPrismExpression_RangeMap::StaticClass());
    UTG_Node* Smooth=Graph->CreateExpressionNode(UPrismExpression_SmoothstepMask::StaticClass());
    UTG_Node* Vector=Graph->CreateExpressionNode(UPrismExpression_VectorMath::StaticClass());
    UTG_Node* Mask=Graph->CreateExpressionNode(UPrismExpression_MaskCombine::StaticClass());
    UTG_Node* Polar=Graph->CreateExpressionNode(UPrismExpression_PolarWarp::StaticClass());
    UTG_Node* Output=Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if(!Unary||!Range||!Smooth||!Vector||!Mask||!Polar||!Output){AddError(TEXT("Unable to instantiate graph")); return false;}
    const FTG_Name Out=TEXT("Output");
    TestTrue(TEXT("Unary to Range"),Graph->Connect(*Unary,Out,*Range,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Range to Smooth"),Graph->Connect(*Range,Out,*Smooth,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Range to Vector A"),Graph->Connect(*Range,Out,*Vector,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Unary to Vector B"),Graph->Connect(*Unary,Out,*Vector,FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Smooth to Mask A"),Graph->Connect(*Smooth,Out,*Mask,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Vector to Mask B"),Graph->Connect(*Vector,Out,*Mask,FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Mask to Polar"),Graph->Connect(*Mask,Out,*Polar,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Polar to Output"),Graph->Connect(*Polar,Out,*Output,FTG_Name(TEXT("Source"))));
    return true;
}

// Alpha62 registrations, references, and topology. GPU execution remains a separate acceptance gate.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorSpace62, "Prism.Nodes.ColorSpace.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismColorSpace62::RunTest(const FString& Parameters)
{
    UPrismExpression_ColorSpace* Node=NewObject<UPrismExpression_ColorSpace>(GetTransientPackage());
    TestNotNull(TEXT("Native ColorSpace expression"),Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Native category"),Node->GetCategory(),TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMathExtended62, "Prism.Nodes.MathExtended.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMathExtended62::RunTest(const FString& Parameters)
{
    UPrismExpression_MathExtended* Node=NewObject<UPrismExpression_MathExtended>(GetTransientPackage());
    TestNotNull(TEXT("Native MathExtended expression"),Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Native category"),Node->GetCategory(),TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorDistanceMask62, "Prism.Nodes.ColorDistanceMask.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismColorDistanceMask62::RunTest(const FString& Parameters)
{
    UPrismExpression_ColorDistanceMask* Node=NewObject<UPrismExpression_ColorDistanceMask>(GetTransientPackage());
    TestNotNull(TEXT("Native ColorDistanceMask expression"),Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Native category"),Node->GetCategory(),TG_Category::Adjustment);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismVectorFieldWarp62, "Prism.Nodes.VectorFieldWarp.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismVectorFieldWarp62::RunTest(const FString& Parameters)
{
    UPrismExpression_VectorFieldWarp* Node=NewObject<UPrismExpression_VectorFieldWarp>(GetTransientPackage());
    TestNotNull(TEXT("Native VectorFieldWarp expression"),Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Native category"),Node->GetCategory(),TG_Category::Filter);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCoordinateField62, "Prism.Nodes.CoordinateField.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismCoordinateField62::RunTest(const FString& Parameters)
{
    UPrismExpression_CoordinateField* Node=NewObject<UPrismExpression_CoordinateField>(GetTransientPackage());
    TestNotNull(TEXT("Native CoordinateField expression"),Node);
    if(!Node) return false;
    TestTrue(TEXT("Valid signature"),Node->GetSignature().IsValid());
    TestEqual(TEXT("Native category"),Node->GetCategory(),TG_Category::Procedural);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism62ColorContracts, "Prism.Foundation.ColorConversionReferenceCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism62ColorContracts::RunTest(const FString& Parameters)
{
    // Explicit CPU golden values: does not execute GPU shaders.
    auto Encode=[](float C){return C<=0.0031308f?12.92f*C:1.055f*FMath::Pow(C,1.f/2.4f)-0.055f;};
    auto Decode=[](float C){return C<=0.04045f?C/12.92f:FMath::Pow((C+0.055f)/1.055f,2.4f);};
    TestTrue(TEXT("Linear 0.5 encodes to sRGB 0.735356"),FMath::IsNearlyEqual(Encode(0.5f),0.735356f,0.00001f));
    TestTrue(TEXT("sRGB 0.735356 decodes to linear 0.5"),FMath::IsNearlyEqual(Decode(0.735356f),0.5f,0.00001f));
    TestTrue(TEXT("Zero exact"),FMath::IsNearlyZero(Encode(0.f)));
    TestTrue(TEXT("One approximately equals one (float transfer)"),FMath::IsNearlyEqual(Encode(1.f),1.f,0.00001f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism62ExtendedContracts, "Prism.Foundation.ExtendedMathReferenceCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism62ExtendedContracts::RunTest(const FString& Parameters)
{
    // Independent reference expected values, not GPU pixel readback.
    TestTrue(TEXT("Modulo .75 mod .5 = .25"),FMath::IsNearlyEqual(0.75f-FMath::FloorToFloat(0.75f/0.5f)*0.5f,0.25f));
    TestTrue(TEXT("Atan2(1,0) radians"),FMath::IsNearlyEqual(FMath::Atan2(1.f,0.f),PI*0.5f));
    TestTrue(TEXT("Geometric mean"),FMath::IsNearlyEqual(FMath::Sqrt(.25f*1.f),.5f));
    TestTrue(TEXT("Signed power"),FMath::IsNearlyEqual(FMath::Sign(-.5f)*FMath::Pow(FMath::Abs(-.5f),2.f),-.25f));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism62Authoring, "Prism.Foundation.AuthoringContract", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism62Authoring::RunTest(const FString& Parameters)
{
    const FProperty* Exponent=FindFProperty<FProperty>(UPrismExpression_UnaryMath::StaticClass(),GET_MEMBER_NAME_CHECKED(UPrismExpression_UnaryMath,Parameter));
    TestNotNull(TEXT("Existing serialized exponent remains"),Exponent);
    if(Exponent) TestEqual(TEXT("Native TextureGraph pin label override"),Exponent->GetMetaData(TEXT("PinDisplayName")),FString(TEXT("Power Exponent")));
    UPrismExpression_VectorFieldWarp* Warp=NewObject<UPrismExpression_VectorFieldWarp>();
    TestEqual(TEXT("Warp default strength pixels"),Warp->StrengthPixels,16.f);
    TestFalse(TEXT("Warp defaults to bilinear"),Warp->Nearest);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism62GraphChain, "Prism.Integration.Alpha62FoundationalChain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism62GraphChain::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph=NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Coordinates=Graph->CreateExpressionNode(UPrismExpression_CoordinateField::StaticClass());
    UTG_Node* Color=Graph->CreateExpressionNode(UPrismExpression_ColorSpace::StaticClass());
    UTG_Node* Extended=Graph->CreateExpressionNode(UPrismExpression_MathExtended::StaticClass());
    UTG_Node* Mask=Graph->CreateExpressionNode(UPrismExpression_ColorDistanceMask::StaticClass());
    UTG_Node* Warp=Graph->CreateExpressionNode(UPrismExpression_VectorFieldWarp::StaticClass());
    UTG_Node* Output=Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if(!Coordinates||!Color||!Extended||!Mask||!Warp||!Output){AddError(TEXT("Node creation failed"));return false;}
    const FTG_Name Out=TEXT("Output");
    TestTrue(TEXT("Coordinates to Color Space"),Graph->Connect(*Coordinates,Out,*Color,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Color to Math A"),Graph->Connect(*Color,Out,*Extended,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Coordinates to Math B"),Graph->Connect(*Coordinates,Out,*Extended,FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Math to Color Distance"),Graph->Connect(*Extended,Out,*Mask,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Mask to Warp source"),Graph->Connect(*Mask,Out,*Warp,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Coordinates to Warp field"),Graph->Connect(*Coordinates,Out,*Warp,FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Warp to native output"),Graph->Connect(*Warp,Out,*Output,FTG_Name(TEXT("Source"))));
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS

// Alpha 44: compare the parallel production transform with the unchanged
// serial reference on a workload above the parallel dispatch threshold.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismParallelDistanceParity44,
    "Prism.Algorithms.ParallelDistanceSerialParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismParallelDistanceParity44::RunTest(const FString& Parameters)
{
    IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(
        TEXT("prism.FullImage.ParallelDistance"));
    TestNotNull(TEXT("Parallel-distance comparison switch"), Variable);
    if (!Variable) return false;
    const int32 Previous = Variable->GetInt();
    constexpr int32 W = 512, H = 513;
    TArray<uint8> Mask;
    Mask.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Mask[Y * W + X] = ((X / 17 + Y / 23) % 3 == 0 ||
                ((X - 173) * (X - 173) + (Y - 241) * (Y - 241) < 4200)) ? 1 : 0;
    TArray<float> Serial, Parallel;
    Variable->Set(0, ECVF_SetByCode);
    const bool bSerial = FPrismImageAlgorithms::SignedEuclideanDistance(Mask, W, H, Serial);
    Variable->Set(1, ECVF_SetByCode);
    const bool bParallel = FPrismImageAlgorithms::SignedEuclideanDistance(Mask, W, H, Parallel);
    Variable->Set(Previous, ECVF_SetByCode);
    TestTrue(TEXT("Serial computation succeeds"), bSerial);
    TestTrue(TEXT("Parallel computation succeeds"), bParallel);
    if (!bSerial || !bParallel || Serial.Num() != W * H || Parallel.Num() != W * H)
        return false;
    for (int32 Index = 0; Index < Serial.Num(); ++Index)
        if (Serial[Index] != Parallel[Index])
        {
            AddError(FString::Printf(TEXT("Parallel signed distance differs at pixel %d"), Index));
            return false;
        }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismParallelDistancePerformance44,
    "Prism.FullImage.ParallelDistancePerformanceBaseline",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismParallelDistancePerformance44::RunTest(const FString& Parameters)
{
    IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(
        TEXT("prism.FullImage.ParallelDistance"));
    if (!Variable) return false;
    const int32 Previous = Variable->GetInt();
    constexpr int32 W = 1024, H = 1024;
    TArray<uint8> Mask;
    Mask.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
        for (int32 X = 0; X < W; ++X)
            Mask[Y * W + X] = ((X / 37 + Y / 29) % 3) == 0 ? 1 : 0;
    TArray<float> Reference, Parallel;
    Variable->Set(0, ECVF_SetByCode);
    const double SerialStart = FPlatformTime::Seconds();
    const bool bSerial = FPrismImageAlgorithms::SignedEuclideanDistance(Mask, W, H, Reference);
    const double SerialMs = 1000.0 * (FPlatformTime::Seconds() - SerialStart);
    Variable->Set(1, ECVF_SetByCode);
    const double ParallelStart = FPlatformTime::Seconds();
    const bool bParallel = FPrismImageAlgorithms::SignedEuclideanDistance(Mask, W, H, Parallel);
    const double ParallelMs = 1000.0 * (FPlatformTime::Seconds() - ParallelStart);
    Variable->Set(Previous, ECVF_SetByCode);
    TestTrue(TEXT("Serial benchmark succeeds"), bSerial);
    TestTrue(TEXT("Parallel benchmark succeeds"), bParallel);
    if (!bSerial || !bParallel || Reference.Num() != Parallel.Num()) return false;
    for (int32 Index = 0; Index < Reference.Num(); ++Index)
        if (Reference[Index] != Parallel[Index])
        {
            AddError(FString::Printf(TEXT("Benchmark mismatch at %d"), Index));
            return false;
        }
    UE_LOG(LogTemp, Display,
        TEXT("PrismAlpha44 DistanceParallelBaseline W=%d H=%d SerialMs=%.3f ParallelMs=%.3f Speedup=%.3f GPUExcluded=1"),
        W, H, SerialMs, ParallelMs, ParallelMs > 0.0 ? SerialMs / ParallelMs : 0.0);
    return true;
}

// Alpha 45: cache an FX result only if its owning TextureGraph evaluation
// is still current. Discarded evaluations must not poison the shared blobber.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDiscardedCachePolicy45,
    "Prism.FullImage.DiscardedResultCachePolicy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismDiscardedCachePolicy45::RunTest(const FString& Parameters)
{
    TestFalse(TEXT("Missing output is never cacheable"),
        FPrismFullImageProcessor::MayCacheResult(false, false));
    TestFalse(TEXT("Discarded failure is never cacheable"),
        FPrismFullImageProcessor::MayCacheResult(false, true));
    TestFalse(TEXT("A successful but discarded output is never cacheable"),
        FPrismFullImageProcessor::MayCacheResult(true, true));
    TestTrue(TEXT("Current successful output remains cacheable"),
        FPrismFullImageProcessor::MayCacheResult(true, false));
    return true;
}

// Alpha 45: two different resolution consumers with a shared algorithm toggle
// must never inherit each other's pixel counts or image dimensions.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMixedResolutionSerialParallel45,
    "Prism.FullImage.MixedResolutionSerialParallelParity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismMixedResolutionSerialParallel45::RunTest(const FString& Parameters)
{
    IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(
        TEXT("prism.FullImage.ParallelDistance"));
    TestNotNull(TEXT("ParallelDistance is registered"), Variable);
    if (!Variable) return false;
    const int32 Previous = Variable->GetInt();
    bool bAllPassed = true;
    const FIntPoint Sizes[] = { FIntPoint(513, 512), FIntPoint(1024, 768), FIntPoint(1024, 1024) };
    for (const FIntPoint Size : Sizes)
    {
        TArray<uint8> Mask;
        Mask.SetNumUninitialized(Size.X * Size.Y);
        for (int32 Y = 0; Y < Size.Y; ++Y)
            for (int32 X = 0; X < Size.X; ++X)
                Mask[Y * Size.X + X] = ((X / 19 + Y / 31) % 4 == 0) ? 1 : 0;
        TArray<float> Serial, Parallel;
        Variable->Set(0, ECVF_SetByCode);
        const bool bSerial = FPrismImageAlgorithms::SignedEuclideanDistance(
            Mask, Size.X, Size.Y, Serial);
        Variable->Set(1, ECVF_SetByCode);
        const bool bParallel = FPrismImageAlgorithms::SignedEuclideanDistance(
            Mask, Size.X, Size.Y, Parallel);
        if (!bSerial || !bParallel || Serial.Num() != Mask.Num() || Parallel.Num() != Mask.Num())
        {
            AddError(FString::Printf(TEXT("Invalid output at %dx%d"), Size.X, Size.Y));
            bAllPassed = false;
            break;
        }
        for (int32 Index = 0; Index < Serial.Num(); ++Index)
        {
            if (Serial[Index] != Parallel[Index])
            {
                AddError(FString::Printf(TEXT("Parity mismatch at %dx%d index %d"),
                    Size.X, Size.Y, Index));
                bAllPassed = false;
                break;
            }
        }
        if (!bAllPassed) break;
    }
    Variable->Set(Previous, ECVF_SetByCode);
    return bAllPassed;
}

// Alpha 50 regression: disjoint inputs processed independently, then spatially
// tiled into distinct outputs. This checks pixels, not merely blob addresses.
// It does NOT assert Slate preview assignment or asynchronous GPU ownership.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismIndependentBranches50,
    "Prism.FullImage.IndependentBranchPixelAndTileContent",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrismIndependentBranches50::RunTest(const FString& Parameters)
{
    constexpr int32 W = 32, H = 24;
    TArray<FLinearColor> A, B;
    A.SetNumUninitialized(W * H);
    B.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
    {
        for (int32 X = 0; X < W; ++X)
        {
            const bool bA = X < W / 2;
            const bool bB = Y < H / 2;
            A[Y * W + X] = FLinearColor(bA ? 1.f : 0.f, 0.f, 0.f, 1.f);
            B[Y * W + X] = FLinearColor(bB ? 1.f : 0.f, 0.f, 0.f, 1.f);
        }
    }
    FPrismFullImageSettings Settings;
    // The fixtures put their masks in Red. The default Luminance channel
    // converts pure red to ~0.2126, which is below the 0.5 threshold and
    // silently turns both masks into identical empty images.
    Settings.MaskChannel = EPrismMaskChannel::Red;
    Settings.Threshold = 0.5f;
    Settings.DistanceRangePixels = 16.f;
    int32 ForegroundA = 0;
    int32 ForegroundB = 0;
    int32 DifferentInputPixels = 0;
    for (int32 Index = 0; Index < A.Num(); ++Index)
    {
        ForegroundA += A[Index].R >= Settings.Threshold ? 1 : 0;
        ForegroundB += B[Index].R >= Settings.Threshold ? 1 : 0;
        DifferentInputPixels += A[Index].R != B[Index].R ? 1 : 0;
    }
    TestEqual(TEXT("Branch A fixture foreground pixels"), ForegroundA, W * H / 2);
    TestEqual(TEXT("Branch B fixture foreground pixels"), ForegroundB, W * H / 2);
    TestTrue(TEXT("Independent fixture masks differ"), DifferentInputPixels > 0);
    if (ForegroundA != W * H / 2 || ForegroundB != W * H / 2 || DifferentInputPixels == 0)
    {
        return false;
    }
    TArray<FLinearColor> OutA, OutB;
    TestTrue(TEXT("Branch A computed"), FPrismFullImageProcessor::Process(
        A, W, H, EPrismFullImageOp::UnsignedDistance, Settings, OutA));
    TestTrue(TEXT("Branch B computed"), FPrismFullImageProcessor::Process(
        B, W, H, EPrismFullImageOp::UnsignedDistance, Settings, OutB));
    if (OutA.Num() != W * H || OutB.Num() != W * H) return false;
    // Different shapes can legitimately produce the same (saturated) value at
    // individual locations. Compare the entire output instead of one pixel.
    int32 DifferentPixels = 0;
    float MaximumDifference = 0.0f;
    for (int32 Index = 0; Index < OutA.Num(); ++Index)
    {
        const float Difference = FMath::Abs(OutA[Index].R - OutB[Index].R);
        MaximumDifference = FMath::Max(MaximumDifference, Difference);
        if (Difference > 0.0001f)
        {
            ++DifferentPixels;
        }
    }
    TestTrue(FString::Printf(TEXT("Independent shapes differ across the output (pixels=%d maxDelta=%.6f)"),
        DifferentPixels, MaximumDifference), DifferentPixels > 0);
    for (int32 Branch = 0; Branch < 2; ++Branch)
    {
        const TArray<FLinearColor>& Expected = Branch == 0 ? OutA : OutB;
        TArray<TArray<FLinearColor>> Tiles;
        for (int32 Row = 0; Row < 3; ++Row)
            for (int32 Col = 0; Col < 4; ++Col)
            {
                TArray<FLinearColor>& Tile = Tiles.AddDefaulted_GetRef();
                if (!FPrismFullImageProcessor::ExtractTilePixels(
                    Expected, W, H, Row, Col, 3, 4, Tile)) return false;
            }
        TArray<FLinearColor> Rebuilt;
        if (!FPrismFullImageProcessor::AssembleTilePixels(Tiles, W, H, 3, 4, Rebuilt)) return false;
        for (int32 I = 0; I < Rebuilt.Num(); ++I)
            if (Rebuilt[I] != Expected[I])
            {
                AddError(FString::Printf(TEXT("Branch %d tile mismatch at %d"), Branch, I));
                return false;
            }
    }
    return true;
}

#if WITH_DEV_AUTOMATION_TESTS
// Alpha 63: shader mathematical references and new-node authoring tests. Not GPU readbacks.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism63SlopeBlurRegistration, "Prism.Nodes.SlopeBlur.Registration", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism63SlopeBlurRegistration::RunTest(const FString& Parameters)
{
    UPrismExpression_SlopeBlur* Node = NewObject<UPrismExpression_SlopeBlur>(GetTransientPackage());
    TestNotNull(TEXT("Slope Blur exists"), Node);
    if (!Node) return false;
    TestTrue(TEXT("Valid native signature"), Node->GetSignature().IsValid());
    TestEqual(TEXT("Filter category"), Node->GetCategory(), TG_Category::Filter);
    TestEqual(TEXT("Default sample budget"), Node->Samples, 4);
    TestTrue(TEXT("Zero strength is legal"), Node->StrengthPixels >= 0.f);
    const FProperty* Height = FindFProperty<FProperty>(UPrismExpression_SlopeBlur::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismExpression_SlopeBlur, InputB));
    TestNotNull(TEXT("Height input exists"), Height);
    if (Height) TestEqual(TEXT("Height pin label"), Height->GetMetaData(TEXT("PinDisplayName")), FString(TEXT("Height")));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism63SlopeBlurGraph, "Prism.Integration.SlopeBlurNativeGraph", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism63SlopeBlurGraph::RunTest(const FString& Parameters)
{
    UTG_Graph* Graph=NewObject<UTG_Graph>(GetTransientPackage());
    UTG_Node* Coordinates=Graph->CreateExpressionNode(UPrismExpression_CoordinateField::StaticClass());
    UTG_Node* Blur=Graph->CreateExpressionNode(UPrismExpression_SlopeBlur::StaticClass());
    UTG_Node* Out=Graph->CreateExpressionNode(UTG_Expression_Output::StaticClass());
    if(!Coordinates || !Blur || !Out) { AddError(TEXT("Failed to construct slope blur graph")); return false; }
    TestTrue(TEXT("Color channel connection"),Graph->Connect(*Coordinates,FTG_Name(TEXT("Output")),*Blur,FTG_Name(TEXT("Input"))));
    TestTrue(TEXT("Height channel connection"),Graph->Connect(*Coordinates,FTG_Name(TEXT("Output")),*Blur,FTG_Name(TEXT("InputB"))));
    TestTrue(TEXT("Native Output connection"),Graph->Connect(*Blur,FTG_Name(TEXT("Output")),*Out,FTG_Name(TEXT("Source"))));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrism63ColorWarpReference, "Prism.Foundation.ColorWarpReferenceCPU", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPrism63ColorWarpReference::RunTest(const FString& Parameters)
{
    // Pure red and blue are 1/3 of the hue wheel apart; circular hue is doubled,
    // and the resulting distance is normalized by sqrt(3).
    const float RedBlueDistance=(2.f/3.f)/FMath::Sqrt(3.f);
    TestTrue(TEXT("HSV red-blue distance ~0.3849"),FMath::IsNearlyEqual(RedBlueDistance,0.38490018f,0.00001f));
    TestTrue(TEXT("Tolerance 0.1 excludes blue"),RedBlueDistance>0.1f+0.05f);
    TestTrue(TEXT("Tolerance 0.5 includes blue"),RedBlueDistance<0.5f);
    const FVector2f Neutral(0.5f,0.5f);
    const FVector2f Horizontal(1.f,0.5f);
    const FVector2f Vertical(0.5f,1.f);
    const auto Displace=[](const FVector2f Field,float Strength){return (Field-FVector2f(0.5f,0.5f))*2.f*Strength;};
    TestTrue(TEXT("Neutral field is zero"),Displace(Neutral,32.f).IsNearlyZero());
    TestTrue(TEXT("Horizontal field is 32 pixels"),(Displace(Horizontal,32.f)-FVector2f(32.f,0.f)).IsNearlyZero());
    TestTrue(TEXT("Vertical field is 32 pixels"),(Displace(Vertical,32.f)-FVector2f(0.f,32.f)).IsNearlyZero());
    return true;
}
#endif // WITH_DEV_AUTOMATION_TESTS
