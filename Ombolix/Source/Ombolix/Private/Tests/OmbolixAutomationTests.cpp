#include "Misc/AutomationTest.h"
#include "OmbolixActionExecutor.h"
#include "OmbolixAssetAuditor.h"
#include "OmbolixBenchmarkTracker.h"
#include "OmbolixBlueprintAnalyzer.h"
#include "OmbolixLevelAuditor.h"
#include "OmbolixPackagingAuditor.h"
#include "OmbolixReferenceGraph.h"
#include "OmbolixReportExporter.h"
#include "OmbolixRulesConfig.h"
#include "OmbolixRuntimeProfiler.h"
#include "OmbolixSettings.h"
#include "OmbolixViewportCapture.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "Components/PointLightComponent.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixSettingsDefaultsTest,
	"Ombolix.Settings.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	TestNotNull(TEXT("UOmbolixSettings CDO must be valid"), Settings);
	if (!Settings)
	{
		return false;
	}

	TestEqual(TEXT("Container must be Project"), Settings->GetContainerName(), FName(TEXT("Project")));
	TestEqual(TEXT("Category must be Plugins"), Settings->GetCategoryName(), FName(TEXT("Plugins")));
	TestEqual(TEXT("Section must be Ombolix"), Settings->GetSectionName(), FName(TEXT("Ombolix")));
	TestTrue(TEXT("bAutoStartBackend must default to true"), Settings->bAutoStartBackend);
	TestFalse(TEXT("PythonExecutable must be non-empty"), Settings->PythonExecutable.IsEmpty());
	TestEqual(TEXT("PreferredProvider must default to Auto"), Settings->PreferredProvider, EOmbolixProvider::Auto);
	TestEqual(TEXT("RoutingPolicy must default to Auto"), Settings->RoutingPolicy, EOmbolixRoutingPolicy::Auto);
	TestTrue(TEXT("RequestTimeoutSeconds must be within [5, 300]"),
		Settings->RequestTimeoutSeconds >= 5.0f && Settings->RequestTimeoutSeconds <= 300.0f);
	TestTrue(TEXT("HardReferenceThreshold must be >= 1"), Settings->HardReferenceThreshold >= 1);
	TestTrue(TEXT("GetChatEndpointUrl must end with /api/v1/chat"),
		Settings->GetChatEndpointUrl().EndsWith(TEXT("/api/v1/chat")));
	TestTrue(TEXT("GetHealthEndpointUrl must end with /health"),
		Settings->GetHealthEndpointUrl().EndsWith(TEXT("/health")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixActionExecutorInvalidJsonTest,
	"Ombolix.ActionExecutor.InvalidJsonRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixActionExecutorInvalidJsonTest::RunTest(const FString& Parameters)
{
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(TEXT(""));
		TestFalse(TEXT("Empty JSON must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(TEXT("{not-valid-json"));
		TestFalse(TEXT("Malformed JSON must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(TEXT("{}"));
		TestFalse(TEXT("Missing 'action' field must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(TEXT("{\"action\":\"delete_everything\"}"));
		TestFalse(TEXT("Unknown action must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"spawn_actor\",\"params\":{\"type\":\"InvalidActorType\"}}"));
		TestFalse(TEXT("Unsupported spawn_actor type must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"transform_selected_actors\",\"params\":{\"scale\":{\"x\":-1,\"y\":1,\"z\":1}}}"));
		TestFalse(TEXT("Non-positive scale must be rejected"), Res.bSuccess);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixActionExecutorStudioGuardsTest,
	"Ombolix.ActionExecutor.StudioActionGuards",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixActionExecutorStudioGuardsTest::RunTest(const FString& Parameters)
{
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"duplicate_selected_actors\",\"params\":{\"count\":25,\"offset\":{\"x\":100,\"y\":0,\"z\":0}}}"));
		TestFalse(TEXT("duplicate_selected_actors count > 20 must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"duplicate_selected_actors\",\"params\":{\"count\":0}}"));
		TestFalse(TEXT("duplicate_selected_actors count < 1 must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"set_light_properties\",\"params\":{\"intensity\":-50}}"));
		TestFalse(TEXT("set_light_properties negative intensity must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"set_light_properties\",\"params\":{\"temperature\":500}}"));
		TestFalse(TEXT("set_light_properties out-of-range temperature must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"set_light_properties\",\"params\":{}}"));
		TestFalse(TEXT("set_light_properties with no properties must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"rename_selected_actors\",\"params\":{\"prefix\":\"   \"}}"));
		TestFalse(TEXT("rename_selected_actors with empty prefix must be rejected"), Res.bSuccess);
	}
	{
		const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
			TEXT("{\"action\":\"rename_selected_actors\",\"params\":{\"prefix\":\"Torch\",\"start_index\":-1}}"));
		TestFalse(TEXT("rename_selected_actors with negative start_index must be rejected"), Res.bSuccess);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixActionExecutorSceneSummarySafetyTest,
	"Ombolix.ActionExecutor.SceneSummarySafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixActionExecutorSceneSummarySafetyTest::RunTest(const FString& Parameters)
{
	const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(TEXT("{\"action\":\"get_scene_summary\"}"));
	const bool bHasEditorWorld = (GEditor != nullptr && GEditor->GetEditorWorldContext().World() != nullptr);

	if (bHasEditorWorld)
	{
		TestTrue(TEXT("get_scene_summary must succeed when Editor world is available"), Res.bSuccess);
		TestTrue(TEXT("DataJson must contain level_name"), Res.DataJson.Contains(TEXT("level_name")));
		TestTrue(TEXT("DataJson must contain total_actors"), Res.DataJson.Contains(TEXT("total_actors")));
	}
	else
	{
		TestFalse(TEXT("get_scene_summary must fail safely when Editor world is unavailable"), Res.bSuccess);
		TestFalse(TEXT("Failure message must be non-empty"), Res.Message.IsEmpty());
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixAssetAuditorSafetyTest,
	"Ombolix.Audit.AssetAuditorSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixAssetAuditorSafetyTest::RunTest(const FString& Parameters)
{
	const TArray<FOmbolixAuditFinding> Findings = FOmbolixAssetAuditor::ScanProjectAssets(300);
	const FString SummaryJson = FOmbolixAssetAuditor::FormatAuditSummaryJson(Findings);

	TestTrue(TEXT("SummaryJson must contain total_findings"), SummaryJson.Contains(TEXT("total_findings")));
	TestTrue(TEXT("SummaryJson must contain estimated_total_vram_savings_mb"), SummaryJson.Contains(TEXT("estimated_total_vram_savings_mb")));

	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	float TotalSavingsMB = 0.0f;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++WarningCount; }
		TotalSavingsMB += F.EstimatedSavingsMB;
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_ASSET_AUDIT_SUMMARY: Total=%d Critical=%d Warning=%d EstimatedSavingsMB=%.2f"),
		Findings.Num(), CriticalCount, WarningCount, TotalSavingsMB));

	for (int32 i = 0; i < FMath::Min(5, Findings.Num()); ++i)
	{
		const FOmbolixAuditFinding& Item = Findings[i];
		AddInfo(FString::Printf(
			TEXT("OMBOLIX_ASSET_FINDING_%d: [%s|%s] %s"),
			i + 1, *FOmbolixAssetAuditor::SeverityToString(Item.Severity), *Item.Category, *Item.Summary));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixBlueprintAnalyzerSafetyTest,
	"Ombolix.Audit.BlueprintAnalyzerSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixBlueprintAnalyzerSafetyTest::RunTest(const FString& Parameters)
{
	const TArray<FOmbolixAuditFinding> Findings = FOmbolixBlueprintAnalyzer::ScanProjectBlueprints(200);
	const FString SummaryJson = FOmbolixAssetAuditor::FormatAuditSummaryJson(Findings);

	TestTrue(TEXT("Blueprint SummaryJson must contain total_findings"), SummaryJson.Contains(TEXT("total_findings")));

	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++WarningCount; }
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_BP_AUDIT_SUMMARY: Total=%d Critical=%d Warning=%d"),
		Findings.Num(), CriticalCount, WarningCount));

	for (int32 i = 0; i < FMath::Min(5, Findings.Num()); ++i)
	{
		const FOmbolixAuditFinding& Item = Findings[i];
		AddInfo(FString::Printf(
			TEXT("OMBOLIX_BP_FINDING_%d: [%s|%s] %s"),
			i + 1, *FOmbolixAssetAuditor::SeverityToString(Item.Severity), *Item.Category, *Item.Summary));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixSyntheticTextureOptimizeTest,
	"Ombolix.Audit.SyntheticTextureOptimize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixSyntheticTextureOptimizeTest::RunTest(const FString& Parameters)
{
	UTexture2D* SyntheticTex = NewObject<UTexture2D>(GetTransientPackage(), NAME_None, RF_Transient);
	TestNotNull(TEXT("Transient UTexture2D must be created"), SyntheticTex);
	if (!SyntheticTex)
	{
		return false;
	}

	SyntheticTex->Source.Init(4096, 4096, 1, 1, TSF_BGRA8);
	SyntheticTex->LODGroup = TEXTUREGROUP_World;
	SyntheticTex->MaxTextureSize = 0;

	const FOmbolixTextureOptimizeResult OptRes = FOmbolixAssetAuditor::OptimizeTextureMaxSize(SyntheticTex, 1024);
	TestTrue(TEXT("OptimizeTextureMaxSize must succeed on 4096x4096 synthetic texture"), OptRes.bSuccess);
	TestEqual(TEXT("MaxTextureSize must be updated to 1024"), SyntheticTex->MaxTextureSize, 1024);
	TestEqual(TEXT("LODGroup must remain TEXTUREGROUP_World"), SyntheticTex->LODGroup.GetValue(), TEXTUREGROUP_World);
	TestTrue(TEXT("EstimatedSavingsMB must be > 0"), OptRes.EstimatedSavingsMB > 0.0f);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_SYNTHETIC_4K_OPT: Old=%d New=%d EstimatedSavingsMB=%.2f"),
		OptRes.OldEffectiveMaxSize, OptRes.NewMaxTextureSize, OptRes.EstimatedSavingsMB));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixMaterialAuditSafetyTest,
	"Ombolix.Audit.MaterialAuditSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixMaterialAuditSafetyTest::RunTest(const FString& Parameters)
{
	const TArray<FOmbolixAuditFinding> Findings = FOmbolixAssetAuditor::AuditMaterials(200);
	const FString SummaryJson = FOmbolixAssetAuditor::FormatAuditSummaryJson(Findings);
	TestTrue(TEXT("Material SummaryJson must contain total_findings"), SummaryJson.Contains(TEXT("total_findings")));

	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++WarningCount; }
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_MATERIAL_AUDIT_SUMMARY: Total=%d Critical=%d Warning=%d"),
		Findings.Num(), CriticalCount, WarningCount));

	for (int32 i = 0; i < FMath::Min(5, Findings.Num()); ++i)
	{
		const FOmbolixAuditFinding& Item = Findings[i];
		AddInfo(FString::Printf(
			TEXT("OMBOLIX_MATERIAL_FINDING_%d: [%s|%s] %s"),
			i + 1, *FOmbolixAssetAuditor::SeverityToString(Item.Severity), *Item.Category, *Item.Summary));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixReportFilesCreatedTest,
	"Ombolix.Export.ReportFilesCreated",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixReportFilesCreatedTest::RunTest(const FString& Parameters)
{
	TArray<FOmbolixAuditFinding> SampleFindings;
	FOmbolixAuditFinding Sample;
	Sample.Severity = EOmbolixAuditSeverity::Warning;
	Sample.Category = TEXT("Texture VRAM");
	Sample.AssetPath = TEXT("/Game/Test/T_Synthetic.T_Synthetic");
	Sample.PackageName = FName(TEXT("/Game/Test/T_Synthetic"));
	Sample.Summary = TEXT("Synthetic test finding for report export verification.");
	Sample.EstimatedSavingsMB = 12.5f;
	Sample.RecommendedFix = TEXT("Clamp MaxTextureSize to 1024.");
	SampleFindings.Add(Sample);

	const FOmbolixReportExportResult ExportRes = FOmbolixReportExporter::ExportAuditReport(SampleFindings, TEXT("OmbolixAutoTest"));
	TestTrue(TEXT("ExportAuditReport must succeed"), ExportRes.bSuccess);
	TestTrue(TEXT("Markdown report file must exist"), IFileManager::Get().FileExists(*ExportRes.MarkdownPath));
	TestTrue(TEXT("HTML report file must exist"), IFileManager::Get().FileExists(*ExportRes.HtmlPath));
	TestTrue(TEXT("Markdown report must be non-empty"), IFileManager::Get().FileSize(*ExportRes.MarkdownPath) > 0);
	TestTrue(TEXT("HTML report must be non-empty"), IFileManager::Get().FileSize(*ExportRes.HtmlPath) > 0);

	// Clean up temporary test report files
	IFileManager::Get().Delete(*ExportRes.MarkdownPath, false, true, true);
	IFileManager::Get().Delete(*ExportRes.HtmlPath, false, true, true);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixSyntheticJpegEncodeTest,
	"Ombolix.Vision.SyntheticJpegEncode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixSyntheticJpegEncodeTest::RunTest(const FString& Parameters)
{
	constexpr int32 Width = 64;
	constexpr int32 Height = 64;
	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(Width * Height);
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			Pixels[Y * Width + X] = FColor(
				static_cast<uint8>((X * 4) & 0xFF),
				static_cast<uint8>((Y * 4) & 0xFF),
				128,
				255);
		}
	}

	FString Base64Jpeg;
	const bool bEncoded = FOmbolixViewportCapture::EncodeRgbaBufferToBase64Jpeg(Pixels, Width, Height, Base64Jpeg, 75);
	TestTrue(TEXT("64x64 synthetic RGBA buffer must encode to JPEG Base64"), bEncoded);
	TestFalse(TEXT("Encoded Base64 string must be non-empty"), Base64Jpeg.IsEmpty());
	TestTrue(TEXT("Encoded Base64 length must respect MaxBase64Length (<= 2MB)"),
		Base64Jpeg.Len() <= FOmbolixViewportCapture::MaxBase64Length);

	// Guard: empty buffer must fail safely
	TArray<FColor> EmptyPixels;
	FString EmptyOut;
	TestFalse(TEXT("Empty pixel buffer must be rejected safely"),
		FOmbolixViewportCapture::EncodeRgbaBufferToBase64Jpeg(EmptyPixels, 0, 0, EmptyOut, 75));

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_VISION_SYNTHETIC_JPEG: 64x64 Base64Len=%d MaxCap=%d"),
		Base64Jpeg.Len(), FOmbolixViewportCapture::MaxBase64Length));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixReferenceGraphSafetyTest,
	"Ombolix.Audit.ReferenceGraphSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixReferenceGraphSafetyTest::RunTest(const FString& Parameters)
{
	const TArray<FOmbolixRefChainReport> Reports = FOmbolixReferenceGraph::AnalyzeTopHeavyChains(10, 400);
	const FString SummaryJson = FOmbolixReferenceGraph::FormatGraphSummaryJson(Reports);

	TestTrue(TEXT("ReferenceGraph JSON must contain heaviest_chains"), SummaryJson.Contains(TEXT("heaviest_chains")));
	TestTrue(TEXT("ReferenceGraph must return at most 10 chains"), Reports.Num() <= 10);

	AddInfo(FString::Printf(TEXT("OMBOLIX_REFGRAPH_SUMMARY: ChainCount=%d"), Reports.Num()));
	for (int32 i = 0; i < FMath::Min(5, Reports.Num()); ++i)
	{
		const FOmbolixRefChainReport& R = Reports[i];
		AddInfo(FString::Printf(
			TEXT("OMBOLIX_REFGRAPH_CHAIN_%d: Root=%s | TransitiveRefs=%d | Depth=%d | WeightMB=%.2f | Chain=%s"),
			i + 1,
			*R.RootPackage.ToString(),
			R.TransitiveHardRefCount,
			R.MaxDepth,
			R.EstimatedTotalWeightMB,
			*FOmbolixReferenceGraph::FormatChainPath(R.DeepestChain)));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixOutlinerGuardTest,
	"Ombolix.ActionExecutor.OutlinerGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixOutlinerGuardTest::RunTest(const FString& Parameters)
{
	const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(
		TEXT("{\"action\":\"organize_scene_outliner\"}"));
	const bool bHasEditorWorld = (GEditor != nullptr && GEditor->GetEditorWorldContext().World() != nullptr);

	if (bHasEditorWorld)
	{
		TestTrue(TEXT("organize_scene_outliner must succeed when Editor world is available"), Res.bSuccess);
		TestTrue(TEXT("DataJson must contain organized_count"), Res.DataJson.Contains(TEXT("organized_count")));
	}
	else
	{
		TestFalse(TEXT("organize_scene_outliner must fail safely when Editor world is unavailable"), Res.bSuccess);
		TestFalse(TEXT("Failure message must be non-empty"), Res.Message.IsEmpty());
	}

	AddInfo(FString::Printf(TEXT("OMBOLIX_OUTLINER_GUARD: bHasWorld=%d bSuccess=%d Msg=%s"),
		bHasEditorWorld ? 1 : 0, Res.bSuccess ? 1 : 0, *Res.Message));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixLevelAuditorTickFixTest,
	"Ombolix.Audit.LevelAuditorTickFix",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixLevelAuditorTickFixTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	TestNotNull(TEXT("Editor World must be available for LevelAuditorTickFix test"), World);
	if (!World)
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags = RF_Transient;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AStaticMeshActor* TestActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Transient AStaticMeshActor must spawn"), TestActor);
	if (!TestActor)
	{
		return false;
	}

	TestActor->PrimaryActorTick.bCanEverTick = true;

	const TArray<FOmbolixAuditFinding> FindingsBefore = FOmbolixLevelAuditor::AuditWorld(World);
	bool bDetectedTickIssue = false;
	for (const FOmbolixAuditFinding& F : FindingsBefore)
	{
		if (F.Category.Equals(TEXT("Performance")) && F.AssetPath.Equals(TestActor->GetPathName()))
		{
			bDetectedTickIssue = true;
			break;
		}
	}
	TestTrue(TEXT("LevelAuditor must detect unnecessary bCanEverTick on AStaticMeshActor"), bDetectedTickIssue);

	const int32 FixedCount = FOmbolixLevelAuditor::DisableUnnecessaryStaticMeshTicks(World);
	TestTrue(TEXT("DisableUnnecessaryStaticMeshTicks must fix at least 1 actor"), FixedCount >= 1);
	TestFalse(TEXT("TestActor bCanEverTick must be false after fix"), TestActor->PrimaryActorTick.bCanEverTick);

	AddInfo(FString::Printf(TEXT("OMBOLIX_LEVEL_TICK_FIX: Detected=%d FixedCount=%d"), bDetectedTickIssue ? 1 : 0, FixedCount));

	TestActor->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixLevelAuditorShadowOverlapTest,
	"Ombolix.Audit.LevelAuditorShadowOverlap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixLevelAuditorShadowOverlapTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	TestNotNull(TEXT("Editor World must be available for LevelAuditorShadowOverlap test"), World);
	if (!World)
	{
		return false;
	}

	TArray<APointLight*> SpawnedLights;
	const FVector ClusterOrigin(15000.0, 15000.0, 500.0);

	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags = RF_Transient;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < 4; ++i)
	{
		APointLight* Light = World->SpawnActor<APointLight>(
			APointLight::StaticClass(),
			ClusterOrigin + FVector(i * 10.0, 0.0, 0.0),
			FRotator::ZeroRotator,
			SpawnParams);
		if (Light && Light->PointLightComponent)
		{
			Light->PointLightComponent->SetMobility(EComponentMobility::Movable);
			Light->PointLightComponent->SetCastShadows(true);
			Light->PointLightComponent->SetAttenuationRadius(1000.0f);
			SpawnedLights.Add(Light);
		}
	}

	TestEqual(TEXT("4 transient Movable shadow-casting PointLights must spawn"), SpawnedLights.Num(), 4);

	const TArray<FOmbolixAuditFinding> Findings = FOmbolixLevelAuditor::AuditWorld(World);
	int32 LightingOverlapFindings = 0;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Category.Equals(TEXT("Lighting")))
		{
			++LightingOverlapFindings;
		}
	}

	TestTrue(TEXT("LevelAuditor must detect overlapping Movable shadow-casting lights (>= 1 Lighting finding)"),
		LightingOverlapFindings >= 1);

	AddInfo(FString::Printf(TEXT("OMBOLIX_LEVEL_SHADOW_OVERLAP: SpawnedLights=%d LightingFindings=%d"),
		SpawnedLights.Num(), LightingOverlapFindings));

	for (APointLight* Light : SpawnedLights)
	{
		if (IsValid(Light))
		{
			Light->Destroy();
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixBenchmarkScoreAndDeltaTest,
	"Ombolix.Benchmark.ScoreAndDelta",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixBenchmarkScoreAndDeltaTest::RunTest(const FString& Parameters)
{
	TArray<FOmbolixAuditFinding> BeforeFindings;
	for (int32 i = 0; i < 2; ++i)
	{
		FOmbolixAuditFinding Crit;
		Crit.Severity = EOmbolixAuditSeverity::Critical;
		Crit.Category = TEXT("Texture VRAM");
		Crit.EstimatedSavingsMB = 20.0f;
		BeforeFindings.Add(Crit);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		FOmbolixAuditFinding Warn;
		Warn.Severity = EOmbolixAuditSeverity::Warning;
		Warn.Category = TEXT("Material");
		Warn.EstimatedSavingsMB = (i == 0) ? 10.0f : 0.0f;
		BeforeFindings.Add(Warn);
	}

	TArray<FOmbolixAuditFinding> AfterFindings;
	{
		FOmbolixAuditFinding Warn;
		Warn.Severity = EOmbolixAuditSeverity::Warning;
		Warn.Category = TEXT("Material");
		Warn.EstimatedSavingsMB = 10.0f;
		AfterFindings.Add(Warn);
	}

	const FOmbolixBenchmarkSnapshot BeforeSnap = FOmbolixBenchmarkTracker::BuildSnapshot(BeforeFindings);
	const FOmbolixBenchmarkSnapshot AfterSnap = FOmbolixBenchmarkTracker::BuildSnapshot(AfterFindings);
	const FOmbolixBenchmarkDelta Delta = FOmbolixBenchmarkTracker::CompareSnapshots(BeforeSnap, AfterSnap);

	TestTrue(TEXT("Before HealthScore (2 Crit + 3 Warn) must be strictly lower than After HealthScore (1 Warn)"),
		BeforeSnap.HealthScore < AfterSnap.HealthScore);
	TestTrue(TEXT("Before HealthScore must reflect calibrated penalty in [75, 90]"),
		BeforeSnap.HealthScore >= 75 && BeforeSnap.HealthScore <= 90);
	TestTrue(TEXT("After HealthScore (1 Warn) must be >= 95"), AfterSnap.HealthScore >= 95);
	TestTrue(TEXT("ScoreDelta must be positive after fixing 2 Criticals and 2 Warnings"), Delta.ScoreDelta > 0);
	TestEqual(TEXT("CriticalDelta must be -2"), Delta.CriticalDelta, -2);
	TestEqual(TEXT("WarningDelta must be -2"), Delta.WarningDelta, -2);
	TestTrue(TEXT("SavedVramMB must be ~40.0 MB"), FMath::IsNearlyEqual(Delta.SavedVramMB, 40.0f, 0.01f));
	TestEqual(TEXT("Extreme raw load lower clamp must reach 0"), FOmbolixBenchmarkTracker::CalculateHealthScore(100, 0), 0);

	// Verify per-category saturation (single category flood cannot drop score below ~63)
	TArray<FOmbolixAuditFinding> SingleCategoryFlood;
	for (int32 i = 0; i < 10; ++i)
	{
		FOmbolixAuditFinding Crit;
		Crit.Severity = EOmbolixAuditSeverity::Critical;
		Crit.Category = TEXT("Reference Graph");
		SingleCategoryFlood.Add(Crit);
	}
	const int32 CappedScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(SingleCategoryFlood);
	TestTrue(TEXT("Single category flood must saturate above 60 due to MaxPenaltyPerCategory = 35"),
		CappedScore >= 60 && CappedScore <= 85);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_BENCHMARK_DELTA: Before=%d/100 After=%d/100 Delta=%+d SavedVRAM=%.2fMB SingleCatFloodScore=%d/100"),
		BeforeSnap.HealthScore, AfterSnap.HealthScore, Delta.ScoreDelta, Delta.SavedVramMB, CappedScore));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressTextureOptimizeAndUndoTest,
	"Ombolix.Stress.TextureOptimizeAndUndo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressTextureOptimizeAndUndoTest::RunTest(const FString& Parameters)
{
	UTexture2D* Tex = NewObject<UTexture2D>(GetTransientPackage(), NAME_None, RF_Transient | RF_Transactional);
	TestNotNull(TEXT("Transient transactional UTexture2D must be created"), Tex);
	if (!Tex)
	{
		return false;
	}

	Tex->Source.Init(4096, 4096, 1, 1, TSF_BGRA8);
	Tex->LODGroup = TEXTUREGROUP_World;
	Tex->MipGenSettings = TMGS_NoMipmaps;
	Tex->MaxTextureSize = 0;

	// 1. Positive detection: must catch BOTH 4K VRAM (Critical) AND NoMipmaps (Warning)
	TArray<FOmbolixAuditFinding> Findings;
	FOmbolixAssetAuditor::AuditTextureObject(Tex, Findings);

	bool bCaughtVramCritical = false;
	bool bCaughtNoMipmaps = false;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Category.Equals(TEXT("Texture VRAM")) && F.Severity == EOmbolixAuditSeverity::Critical)
		{
			bCaughtVramCritical = true;
		}
		if (F.Category.Equals(TEXT("Texture Mipmaps")) && F.Severity == EOmbolixAuditSeverity::Warning)
		{
			bCaughtNoMipmaps = true;
		}
	}

	TestTrue(TEXT("Auditor must catch 4096x4096 VRAM Critical finding"), bCaughtVramCritical);
	TestTrue(TEXT("Auditor must catch TMGS_NoMipmaps Warning finding"), bCaughtNoMipmaps);

	// 2. Batch optimize to 1024 inside single FScopedTransaction
	const FOmbolixBatchOptimizeResult BatchRes = FOmbolixAssetAuditor::BatchOptimizeTextureObjects({ Tex }, 1024);
	TestTrue(TEXT("BatchOptimizeTextureObjects must succeed"), BatchRes.bSuccess);
	TestEqual(TEXT("BatchOptimizeTextureObjects must optimize 1 texture"), BatchRes.OptimizedCount, 1);
	TestEqual(TEXT("MaxTextureSize must be 1024 after BatchOptimize"), Tex->MaxTextureSize, 1024);

	// 3. Real UndoTransaction verification
	const bool bHasEditorTrans = (GEditor != nullptr && GEditor->Trans != nullptr);
	bool bUndoReturned = false;
	if (bHasEditorTrans)
	{
		bUndoReturned = GEditor->UndoTransaction(false);
		TestTrue(TEXT("GEditor->UndoTransaction must succeed when Trans buffer is active"), bUndoReturned);
		TestEqual(TEXT("MaxTextureSize must revert to 0 after UndoTransaction"), Tex->MaxTextureSize, 0);
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_STRESS_TEX_UNDO: VramCrit=%d NoMipWarn=%d OptMaxSize=1024 HasTrans=%d UndoOk=%d AfterUndoMaxSize=%d"),
		bCaughtVramCritical ? 1 : 0, bCaughtNoMipmaps ? 1 : 0, bHasEditorTrans ? 1 : 0, bUndoReturned ? 1 : 0, Tex->MaxTextureSize));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressBlueprintTickAntiPatternTest,
	"Ombolix.Stress.BlueprintTickAntiPatternDetection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressBlueprintTickAntiPatternTest::RunTest(const FString& Parameters)
{
	UBlueprint* BP = NewObject<UBlueprint>(GetTransientPackage(), NAME_None, RF_Transient);
	UEdGraph* EventGraph = NewObject<UEdGraph>(BP, FName(TEXT("EventGraph")), RF_Transient);
	TestNotNull(TEXT("Transient UBlueprint and UEdGraph must be created"), EventGraph);
	if (!BP || !EventGraph)
	{
		return false;
	}

	BP->UbergraphPages.Add(EventGraph);

	// Node 1: Event ReceiveTick
	UK2Node_Event* TickNode = NewObject<UK2Node_Event>(EventGraph, NAME_None, RF_Transient);
	TickNode->EventReference.SetExternalMember(FName(TEXT("ReceiveTick")), AActor::StaticClass());
	UEdGraphPin* TickExecOut = TickNode->CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);
	EventGraph->Nodes.Add(TickNode);

	// Node 2: UK2Node_DynamicCast wired to Event Tick
	UK2Node_DynamicCast* CastNode = NewObject<UK2Node_DynamicCast>(EventGraph, NAME_None, RF_Transient);
	CastNode->TargetType = AActor::StaticClass();
	UEdGraphPin* CastExecIn = CastNode->CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	UEdGraphPin* CastExecOut = CastNode->CreatePin(EGPD_Output, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Then);
	EventGraph->Nodes.Add(CastNode);

	// Node 3: GetAllActorsOfClass wired after CastNode
	UK2Node_CallFunction* QueryNode = NewObject<UK2Node_CallFunction>(EventGraph, NAME_None, RF_Transient);
	QueryNode->FunctionReference.SetExternalMember(FName(TEXT("GetAllActorsOfClass")), UGameplayStatics::StaticClass());
	UEdGraphPin* QueryExecIn = QueryNode->CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Exec, UEdGraphSchema_K2::PN_Execute);
	EventGraph->Nodes.Add(QueryNode);

	// Wire exec chain: ReceiveTick -> DynamicCast -> GetAllActorsOfClass
	TickExecOut->MakeLinkTo(CastExecIn);
	CastExecOut->MakeLinkTo(QueryExecIn);

	TArray<FOmbolixAuditFinding> Findings;
	FOmbolixBlueprintAnalyzer::AuditBlueprintObject(BP, Findings);

	bool bCaughtTickCastCrit = false;
	bool bCaughtTickQueryCrit = false;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Category.Equals(TEXT("Blueprint Tick Cast")) && F.Severity == EOmbolixAuditSeverity::Critical)
		{
			bCaughtTickCastCrit = true;
		}
		if (F.Category.Equals(TEXT("Blueprint Tick Query")) && F.Severity == EOmbolixAuditSeverity::Critical)
		{
			bCaughtTickQueryCrit = true;
		}
	}

	TestTrue(TEXT("BlueprintAnalyzer must catch Event Tick -> DynamicCast as Critical"), bCaughtTickCastCrit);
	TestTrue(TEXT("BlueprintAnalyzer must catch Event Tick -> GetAllActorsOfClass as Critical"), bCaughtTickQueryCrit);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_STRESS_BP_TICK: CaughtTickCastCrit=%d CaughtTickQueryCrit=%d TotalFindings=%d"),
		bCaughtTickCastCrit ? 1 : 0, bCaughtTickQueryCrit ? 1 : 0, Findings.Num()));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressMaterialOverdrawTest,
	"Ombolix.Stress.MaterialOverdrawDetection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressMaterialOverdrawTest::RunTest(const FString& Parameters)
{
	UMaterial* Mat = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);
	TestNotNull(TEXT("Transient UMaterial must be created"), Mat);
	if (!Mat)
	{
		return false;
	}

	Mat->BlendMode = BLEND_Translucent;
	Mat->TwoSided = 1;

	TArray<FOmbolixAuditFinding> Findings;
	FOmbolixAssetAuditor::AuditMaterialObject(Mat, Findings);

	bool bCaughtOverdraw = false;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Category.Equals(TEXT("Material")) && F.Summary.Contains(TEXT("BLEND_Translucent + TwoSided")))
		{
			bCaughtOverdraw = true;
			break;
		}
	}

	TestTrue(TEXT("AssetAuditor must catch BLEND_Translucent + TwoSided overdraw on UMaterial"), bCaughtOverdraw);
	AddInfo(FString::Printf(TEXT("OMBOLIX_STRESS_MAT_OVERDRAW: CaughtOverdraw=%d TotalFindings=%d"),
		bCaughtOverdraw ? 1 : 0, Findings.Num()));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixProfilerBottleneckAndP95Test,
	"Ombolix.Profiler.BottleneckAndP95",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixProfilerBottleneckAndP95Test::RunTest(const FString& Parameters)
{
	TArray<FOmbolixFrameSample> Samples;
	Samples.Reserve(100);
	for (int32 i = 0; i < 100; ++i)
	{
		FOmbolixFrameSample S;
		const bool bSpike = (i >= 90);
		S.FrameTimeMs = bSpike ? 25.0f : 12.0f;
		S.GameThreadMs = bSpike ? 7.0f : 6.0f;
		S.RenderThreadMs = bSpike ? 6.0f : 5.0f;
		S.GpuTimeMs = bSpike ? 24.5f : 11.5f;
		S.Fps = 1000.0f / S.FrameTimeMs;
		Samples.Add(S);
	}

	const FOmbolixProfileSummary Summary = FOmbolixRuntimeProfiler::AnalyzeSamples(Samples);
	const FString SummaryJson = FOmbolixRuntimeProfiler::ExportSummaryJson(Summary);

	TestEqual(TEXT("SampleCount must be 100"), Summary.SampleCount, 100);
	TestEqual(TEXT("SpikeCount (>16.67ms) must be 10"), Summary.SpikeCount, 10);
	TestTrue(TEXT("P95FrameMs must be ~25.0ms"), FMath::IsNearlyEqual(Summary.P95FrameMs, 25.0f, 0.1f));
	TestEqual(TEXT("BottleneckType must be GPU"), Summary.BottleneckType, FString(TEXT("GPU")));
	TestTrue(TEXT("ExportSummaryJson must contain bottleneck_type"), SummaryJson.Contains(TEXT("bottleneck_type")));

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_PROFILER_P95: AvgFps=%.1f P95=%.2fms Spikes=%d Bottleneck=%s"),
		Summary.AvgFps, Summary.P95FrameMs, Summary.SpikeCount, *Summary.BottleneckType));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressMipmapFixAndUndoTest,
	"Ombolix.Stress.MipmapFixAndUndo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressMipmapFixAndUndoTest::RunTest(const FString& Parameters)
{
	UTexture2D* Tex = NewObject<UTexture2D>(GetTransientPackage(), NAME_None, RF_Transient | RF_Transactional);
	TestNotNull(TEXT("Transient transactional UTexture2D must be created"), Tex);
	if (!Tex)
	{
		return false;
	}

	Tex->LODGroup = TEXTUREGROUP_World;
	Tex->MipGenSettings = TMGS_NoMipmaps;

	const int32 FixedCount = FOmbolixAssetAuditor::BatchFixTextureMipmaps({ Tex });
	TestEqual(TEXT("BatchFixTextureMipmaps must fix 1 texture"), FixedCount, 1);
	TestEqual(TEXT("MipGenSettings must become TMGS_FromTextureGroup"), Tex->MipGenSettings.GetValue(), TMGS_FromTextureGroup);

	const bool bHasTrans = (GEditor != nullptr && GEditor->Trans != nullptr);
	bool bUndoOk = false;
	if (bHasTrans)
	{
		bUndoOk = GEditor->UndoTransaction(false);
		TestTrue(TEXT("UndoTransaction must succeed for BatchFixTextureMipmaps"), bUndoOk);
		TestEqual(TEXT("MipGenSettings must revert to TMGS_NoMipmaps after Undo"), Tex->MipGenSettings.GetValue(), TMGS_NoMipmaps);
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_STRESS_MIPMAP_UNDO: Fixed=%d HasTrans=%d UndoOk=%d RevertedToNoMipmaps=%d"),
		FixedCount, bHasTrans ? 1 : 0, bUndoOk ? 1 : 0, (Tex->MipGenSettings == TMGS_NoMipmaps) ? 1 : 0));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressOverlappingLightsFixAndUndoTest,
	"Ombolix.Stress.OverlappingLightsFixAndUndo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressOverlappingLightsFixAndUndoTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	TestNotNull(TEXT("Editor World must be available for OverlappingLightsFixAndUndo test"), World);
	if (!World)
	{
		return false;
	}

	TArray<APointLight*> Lights;
	const FVector Origin(25000.0, 25000.0, 500.0);
	FActorSpawnParameters SpawnParams;
	SpawnParams.ObjectFlags = RF_Transient | RF_Transactional;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < 4; ++i)
	{
		APointLight* Light = World->SpawnActor<APointLight>(
			APointLight::StaticClass(),
			Origin + FVector(i * 15.0, 0.0, 0.0),
			FRotator::ZeroRotator,
			SpawnParams);
		if (Light && Light->PointLightComponent)
		{
			Light->SetFlags(RF_Transactional);
			Light->PointLightComponent->SetFlags(RF_Transactional);
			Light->PointLightComponent->SetMobility(EComponentMobility::Movable);
			Light->PointLightComponent->SetCastShadows(true);
			Light->PointLightComponent->SetAttenuationRadius(800.0f + i * 100.0f);
			Lights.Add(Light);
		}
	}

	TestEqual(TEXT("4 overlapping Movable shadow-casting PointLights must spawn"), Lights.Num(), 4);

	const int32 OptimizedCount = FOmbolixLevelAuditor::OptimizeOverlappingMovableLights(World, 2);
	TestEqual(TEXT("Exactly 1 lowest-radius light should have CastShadows disabled to resolve 4-light cluster"), OptimizedCount, 1);
	TestFalse(TEXT("Smallest-radius light CastShadows must be false"), static_cast<bool>(Lights[0]->PointLightComponent->CastShadows));

	const TArray<FOmbolixAuditFinding> PostFixFindings = FOmbolixLevelAuditor::AuditWorld(World);
	int32 RemainingOverlapFindings = 0;
	for (const FOmbolixAuditFinding& F : PostFixFindings)
	{
		if (F.Category.Equals(TEXT("Lighting")))
		{
			++RemainingOverlapFindings;
		}
	}
	TestEqual(TEXT("Zero overlapping Lighting findings should remain after fix"), RemainingOverlapFindings, 0);

	const bool bHasTrans = (GEditor != nullptr && GEditor->Trans != nullptr);
	bool bUndoOk = false;
	if (bHasTrans)
	{
		bUndoOk = GEditor->UndoTransaction(false);
		TestTrue(TEXT("UndoTransaction must succeed for OptimizeOverlappingMovableLights"), bUndoOk);
		TestTrue(TEXT("Smallest-radius light CastShadows must revert to true after Undo"),
			static_cast<bool>(Lights[0]->PointLightComponent->CastShadows));
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_STRESS_LIGHTS_UNDO: Optimized=%d RemainingOverlap=%d HasTrans=%d UndoOk=%d RestoredCastShadows=%d"),
		OptimizedCount, RemainingOverlapFindings, bHasTrans ? 1 : 0, bUndoOk ? 1 : 0,
		Lights[0]->PointLightComponent->CastShadows ? 1 : 0));

	for (APointLight* Light : Lights)
	{
		if (IsValid(Light))
		{
			Light->Destroy();
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressScalePerformanceTest,
	"Ombolix.Stress.ScalePerformance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressScalePerformanceTest::RunTest(const FString& Parameters)
{
	const TArray<FString> Categories = {
		TEXT("Texture VRAM"), TEXT("Material"), TEXT("Blueprint Complexity"), TEXT("Reference Graph"), TEXT("Lighting")
	};

	TArray<FOmbolixAuditFinding> Findings;
	Findings.Reserve(1000);
	for (int32 i = 0; i < 1000; ++i)
	{
		FOmbolixAuditFinding F;
		F.Severity = (i % 10 == 0) ? EOmbolixAuditSeverity::Critical
			: ((i % 3 == 0) ? EOmbolixAuditSeverity::Warning : EOmbolixAuditSeverity::Info);
		F.Category = Categories[i % Categories.Num()];
		F.AssetPath = FString::Printf(TEXT("/Game/Stress/Asset_%04d.Asset_%04d"), i, i);
		F.Summary = FString::Printf(TEXT("Synthetic finding #%d for 1000-item scale benchmark."), i);
		F.EstimatedSavingsMB = (i % 5 == 0) ? 4.5f : 0.0f;
		Findings.Add(MoveTemp(F));
	}

	const double StartSec = FPlatformTime::Seconds();
	const FOmbolixBenchmarkSnapshot Snap = FOmbolixBenchmarkTracker::BuildSnapshot(Findings);
	const FString SummaryJson = FOmbolixAssetAuditor::FormatAuditSummaryJson(Findings);
	const double ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;

	TestEqual(TEXT("TotalFindings must be 1000"), Snap.TotalFindings, 1000);
	TestTrue(TEXT("1000-finding scoring + JSON summary must finish in < 100 ms"), ElapsedMs < 100.0);
	TestFalse(TEXT("SummaryJson must be non-empty"), SummaryJson.IsEmpty());

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_STRESS_SCALE_1000: ElapsedMs=%.3f Score=%d/100 JsonLen=%d"),
		ElapsedMs, Snap.HealthScore, SummaryJson.Len()));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixRulesCustomOverrideAndFallbackTest,
	"Ombolix.Rules.CustomOverrideAndFallback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixRulesCustomOverrideAndFallbackTest::RunTest(const FString& Parameters)
{
	const FString TempDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports"));
	IFileManager::Get().MakeDirectory(*TempDir, true);

	const FString CustomPath = FPaths::Combine(TempDir, TEXT("test_custom_rules.json"));
	const FString BadPath = FPaths::Combine(TempDir, TEXT("test_corrupt_rules.json"));

	FFileHelper::SaveStringToFile(
		TEXT("{\"max_texture_dimension\": 1024, \"high_poly_complex_collision_tris\": 2500}"),
		*CustomPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	FFileHelper::SaveStringToFile(
		TEXT("{not-valid-json"),
		*BadPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	const FOmbolixAuditRules CustomRules = FOmbolixRulesConfig::LoadRules(CustomPath);
	TestEqual(TEXT("Custom max_texture_dimension must override to 1024"), CustomRules.MaxTextureDimension, 1024);
	TestEqual(TEXT("Custom high_poly_complex_collision_tris must override to 2500"), CustomRules.HighPolyComplexCollisionTris, 2500);
	TestEqual(TEXT("Unspecified field must retain default 80"), CustomRules.MaxMaterialInstructions, 80);

	const FOmbolixAuditRules FallbackRules = FOmbolixRulesConfig::LoadRules(BadPath);
	TestEqual(TEXT("Malformed JSON must fall back to default MaxTextureDimension 2048"), FallbackRules.MaxTextureDimension, 2048);
	TestEqual(TEXT("Malformed JSON must fall back to default HighPolyComplexCollisionTris 5000"), FallbackRules.HighPolyComplexCollisionTris, 5000);

	IFileManager::Get().Delete(*CustomPath, false, true, true);
	IFileManager::Get().Delete(*BadPath, false, true, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressComplexCollisionFixAndUndoTest,
	"Ombolix.Stress.ComplexCollisionFixAndUndo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressComplexCollisionFixAndUndoTest::RunTest(const FString& Parameters)
{
	UBodySetup* BodySetup = NewObject<UBodySetup>(GetTransientPackage(), NAME_None, RF_Transient | RF_Transactional);
	TestNotNull(TEXT("Transient transactional UBodySetup must be created"), BodySetup);
	if (!BodySetup)
	{
		return false;
	}

	BodySetup->CollisionTraceFlag = ECollisionTraceFlag::CTF_UseComplexAsSimple;

	TArray<FOmbolixAuditFinding> Findings;
	FOmbolixPackagingAuditor::AuditBodySetupCollision(
		BodySetup,
		12000,
		TEXT("SM_HighPolyStatue"),
		TEXT("/Game/Test/SM_HighPolyStatue.SM_HighPolyStatue"),
		FName(TEXT("/Game/Test/SM_HighPolyStatue")),
		Findings);

	const bool bCaughtCrit = (Findings.Num() == 1 &&
		Findings[0].Category.Equals(TEXT("Physics")) &&
		Findings[0].Severity == EOmbolixAuditSeverity::Critical);
	TestTrue(TEXT("PackagingAuditor must catch high-poly CTF_UseComplexAsSimple as Critical Physics"), bCaughtCrit);

	const int32 FixedCount = FOmbolixPackagingAuditor::FixComplexCollisionToDefault({ BodySetup });
	TestEqual(TEXT("FixComplexCollisionToDefault must fix 1 BodySetup"), FixedCount, 1);
	TestEqual(TEXT("CollisionTraceFlag must become CTF_UseDefault"),
		BodySetup->CollisionTraceFlag.GetValue(), ECollisionTraceFlag::CTF_UseDefault);

	const bool bHasTrans = (GEditor != nullptr && GEditor->Trans != nullptr);
	bool bUndoOk = false;
	if (bHasTrans)
	{
		bUndoOk = GEditor->UndoTransaction(false);
		TestTrue(TEXT("UndoTransaction must succeed for FixComplexCollisionToDefault"), bUndoOk);
		TestEqual(TEXT("CollisionTraceFlag must revert to CTF_UseComplexAsSimple after Undo"),
			BodySetup->CollisionTraceFlag.GetValue(), ECollisionTraceFlag::CTF_UseComplexAsSimple);
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_STRESS_COLLISION_UNDO: CaughtCrit=%d Fixed=%d HasTrans=%d UndoOk=%d RevertedToComplex=%d"),
		bCaughtCrit ? 1 : 0, FixedCount, bHasTrans ? 1 : 0, bUndoOk ? 1 : 0,
		(BodySetup->CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple) ? 1 : 0));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixExportSarifAndJUnitValidTest,
	"Ombolix.Export.SarifAndJUnitValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixExportSarifAndJUnitValidTest::RunTest(const FString& Parameters)
{
	TArray<FOmbolixAuditFinding> SampleFindings;
	{
		FOmbolixAuditFinding Crit;
		Crit.Severity = EOmbolixAuditSeverity::Critical;
		Crit.Category = TEXT("Physics");
		Crit.AssetPath = TEXT("/Game/Test/SM_Boss.SM_Boss");
		Crit.Summary = TEXT("High poly <12000> & complex collision \"active\"");
		Crit.RecommendedFix = TEXT("Use CTF_UseDefault");
		SampleFindings.Add(Crit);
	}
	{
		FOmbolixAuditFinding Info;
		Info.Severity = EOmbolixAuditSeverity::Info;
		Info.Category = TEXT("Reference Graph");
		Info.AssetPath = TEXT("/Game/Test/BP_Hero.BP_Hero");
		Info.Summary = TEXT("Reference chain note");
		SampleFindings.Add(Info);
	}

	const FString TempDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports"));
	const FString SarifPath = FPaths::Combine(TempDir, TEXT("test_auto.sarif"));
	const FString JUnitPath = FPaths::Combine(TempDir, TEXT("test_auto.junit.xml"));

	TestTrue(TEXT("ExportSarif must succeed"), FOmbolixReportExporter::ExportSarif(SampleFindings, SarifPath));
	TestTrue(TEXT("ExportJUnitXml must succeed"), FOmbolixReportExporter::ExportJUnitXml(SampleFindings, JUnitPath));

	FString SarifContent;
	TestTrue(TEXT("SARIF file must be readable"), FFileHelper::LoadFileToString(SarifContent, *SarifPath));
	TSharedPtr<FJsonObject> SarifRoot;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(SarifContent);
	TestTrue(TEXT("SARIF must be valid JSON"), FJsonSerializer::Deserialize(Reader, SarifRoot) && SarifRoot.IsValid());
	if (SarifRoot.IsValid())
	{
		FString Version;
		TestTrue(TEXT("SARIF version must be 2.1.0"), SarifRoot->TryGetStringField(TEXT("version"), Version) && Version == TEXT("2.1.0"));
	}

	FString JUnitContent;
	TestTrue(TEXT("JUnit XML file must be readable"), FFileHelper::LoadFileToString(JUnitContent, *JUnitPath));
	TestTrue(TEXT("JUnit XML must contain <testsuite"), JUnitContent.Contains(TEXT("<testsuite")));
	TestTrue(TEXT("JUnit XML must contain <failure"), JUnitContent.Contains(TEXT("<failure")));
	TestTrue(TEXT("JUnit XML must escape < and & characters"), JUnitContent.Contains(TEXT("&lt;12000&gt;")) && JUnitContent.Contains(TEXT("&amp;")));

	IFileManager::Get().Delete(*SarifPath, false, true, true);
	IFileManager::Get().Delete(*JUnitPath, false, true, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixRulesBuiltInProfilesTest,
	"Ombolix.Rules.BuiltInProfiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixRulesBuiltInProfilesTest::RunTest(const FString& Parameters)
{
	bool bFoundMobile = false;
	bool bFoundAAA = false;
	bool bFoundIndie = false;

	const FOmbolixAuditRules Mobile = FOmbolixRulesConfig::LoadProfile(TEXT("Mobile_VR"), &bFoundMobile);
	const FOmbolixAuditRules AAA = FOmbolixRulesConfig::LoadProfile(TEXT("PC_AAA"), &bFoundAAA);
	const FOmbolixAuditRules Indie = FOmbolixRulesConfig::LoadProfile(TEXT("Indie_Strict"), &bFoundIndie);

	TestTrue(TEXT("Mobile_VR profile file must be found"), bFoundMobile);
	TestTrue(TEXT("PC_AAA profile file must be found"), bFoundAAA);
	TestTrue(TEXT("Indie_Strict profile file must be found"), bFoundIndie);

	TestEqual(TEXT("Mobile_VR MaxTextureDimension must be 1024"), Mobile.MaxTextureDimension, 1024);
	TestEqual(TEXT("Mobile_VR MaxMaterialInstructions must be 50"), Mobile.MaxMaterialInstructions, 50);
	TestEqual(TEXT("PC_AAA MaxTextureDimension must be 4096"), AAA.MaxTextureDimension, 4096);
	TestEqual(TEXT("PC_AAA HighPolyComplexCollisionTris must be 10000"), AAA.HighPolyComplexCollisionTris, 10000);
	TestEqual(TEXT("Indie_Strict MaxTextureDimension must be 2048"), Indie.MaxTextureDimension, 2048);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_PROFILES_TEST: Mobile_VR(Tex=%d,Mat=%d) PC_AAA(Tex=%d,ColTris=%d) Indie(Tex=%d)"),
		Mobile.MaxTextureDimension, Mobile.MaxMaterialInstructions,
		AAA.MaxTextureDimension, AAA.HighPolyComplexCollisionTris, Indie.MaxTextureDimension));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressRedirectorDetectionTest,
	"Ombolix.Stress.RedirectorDetection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressRedirectorDetectionTest::RunTest(const FString& Parameters)
{
	UObjectRedirector* Redir = NewObject<UObjectRedirector>(GetTransientPackage(), NAME_None, RF_Transient);
	TestNotNull(TEXT("Transient UObjectRedirector must be created"), Redir);
	if (!Redir)
	{
		return false;
	}

	TArray<FOmbolixAuditFinding> Findings;
	FOmbolixPackagingAuditor::AuditRedirectorObject(
		Redir,
		TEXT("BP_OldCharacter_Redirector"),
		TEXT("/Game/Test/BP_OldCharacter_Redirector.BP_OldCharacter_Redirector"),
		FName(TEXT("/Game/Test/BP_OldCharacter_Redirector")),
		Findings);

	const bool bCaught = (Findings.Num() == 1 &&
		Findings[0].Category.Equals(TEXT("Packaging")) &&
		Findings[0].Severity == EOmbolixAuditSeverity::Warning);
	TestTrue(TEXT("PackagingAuditor must catch UObjectRedirector as Packaging Warning"), bCaught);

	AddInfo(FString::Printf(TEXT("OMBOLIX_STRESS_REDIRECTOR: Caught=%d TotalFindings=%d"), bCaught ? 1 : 0, Findings.Num()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixStressLargeAudioStreamingWarningTest,
	"Ombolix.Stress.LargeAudioStreamingWarning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixStressLargeAudioStreamingWarningTest::RunTest(const FString& Parameters)
{
	USoundWave* Wave = NewObject<USoundWave>(GetTransientPackage(), NAME_None, RF_Transient);
	TestNotNull(TEXT("Transient USoundWave must be created"), Wave);
	if (!Wave)
	{
		return false;
	}

	Wave->LoadingBehavior = ESoundWaveLoadingBehavior::ForceInline;
	Wave->Duration = 45.0f;

	TArray<FOmbolixAuditFinding> Findings;
	FOmbolixPackagingAuditor::AuditSoundWaveObject(
		Wave,
		TEXT("SFX_AmbientLoop_Unstreamed"),
		TEXT("/Game/Audio/SFX_AmbientLoop_Unstreamed.SFX_AmbientLoop_Unstreamed"),
		FName(TEXT("/Game/Audio/SFX_AmbientLoop_Unstreamed")),
		Findings);

	const bool bCaught = (Findings.Num() == 1 &&
		Findings[0].Category.Equals(TEXT("Audio")) &&
		Findings[0].Severity == EOmbolixAuditSeverity::Warning);
	TestTrue(TEXT("PackagingAuditor must catch large non-streaming USoundWave as Audio Warning"), bCaught);

	AddInfo(FString::Printf(TEXT("OMBOLIX_STRESS_AUDIO: Caught=%d Duration=%.1fs IsStreaming=%d"),
		bCaught ? 1 : 0, Wave->Duration, Wave->IsStreaming() ? 1 : 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixAssetAuditorCompressedVramTest,
	"Ombolix.AssetAuditor.CompressedVramEstimate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixAssetAuditorCompressedVramTest::RunTest(const FString& Parameters)
{
	auto Make4kTexture = [](TextureCompressionSettings Comp, TextureMipGenSettings MipGen) -> UTexture2D*
	{
		UTexture2D* Tex = NewObject<UTexture2D>(GetTransientPackage(), NAME_None, RF_Transient);
		if (Tex)
		{
			Tex->Source.Init(4096, 4096, 1, 1, TSF_BGRA8);
			Tex->CompressionSettings = Comp;
			Tex->MipGenSettings = MipGen;
			Tex->MaxTextureSize = 0;
		}
		return Tex;
	};

	UTexture2D* DefaultTex = Make4kTexture(TC_Default, TMGS_FromTextureGroup);
	UTexture2D* DefaultNoMipTex = Make4kTexture(TC_Default, TMGS_NoMipmaps);
	UTexture2D* Bc7Tex = Make4kTexture(TC_BC7, TMGS_FromTextureGroup);
	UTexture2D* NormalTex = Make4kTexture(TC_Normalmap, TMGS_FromTextureGroup);
	UTexture2D* UncompressedTex = Make4kTexture(TC_EditorIcon, TMGS_FromTextureGroup);
	UTexture2D* HdrTex = Make4kTexture(TC_HDR, TMGS_FromTextureGroup);

	TestNotNull(TEXT("Transient textures must be created"), DefaultTex);
	if (!DefaultTex || !DefaultNoMipTex || !Bc7Tex || !NormalTex || !UncompressedTex || !HdrTex)
	{
		return false;
	}

	const float DefaultBpp = FOmbolixAssetAuditor::GetTextureBytesPerPixel(DefaultTex);
	const float Bc7Bpp = FOmbolixAssetAuditor::GetTextureBytesPerPixel(Bc7Tex);
	const float NormalBpp = FOmbolixAssetAuditor::GetTextureBytesPerPixel(NormalTex);
	const float UncompressedBpp = FOmbolixAssetAuditor::GetTextureBytesPerPixel(UncompressedTex);
	const float HdrBpp = FOmbolixAssetAuditor::GetTextureBytesPerPixel(HdrTex);

	TestTrue(TEXT("TC_Default opaque must use 0.5 BPP (BC1/DXT1)"), FMath::IsNearlyEqual(DefaultBpp, 0.5f, 0.01f));
	TestTrue(TEXT("TC_BC7 must use 1.0 BPP"), FMath::IsNearlyEqual(Bc7Bpp, 1.0f, 0.01f));
	TestTrue(TEXT("TC_Normalmap must use 1.0 BPP (BC5)"), FMath::IsNearlyEqual(NormalBpp, 1.0f, 0.01f));
	TestTrue(TEXT("TC_EditorIcon must use 4.0 BPP (RGBA8)"), FMath::IsNearlyEqual(UncompressedBpp, 4.0f, 0.01f));
	TestTrue(TEXT("TC_HDR must use 8.0 BPP (RGBA16F)"), FMath::IsNearlyEqual(HdrBpp, 8.0f, 0.01f));

	const float DefaultMB = FOmbolixAssetAuditor::EstimateTextureMemoryMB(DefaultTex);
	const float DefaultNoMipMB = FOmbolixAssetAuditor::EstimateTextureMemoryMB(DefaultNoMipTex);
	const float Bc7MB = FOmbolixAssetAuditor::EstimateTextureMemoryMB(Bc7Tex);
	const float UncompressedMB = FOmbolixAssetAuditor::EstimateTextureMemoryMB(UncompressedTex);
	const float HdrMB = FOmbolixAssetAuditor::EstimateTextureMemoryMB(HdrTex);

	// 4096x4096 * BPP * 1.3333 / 1048576: BC1=10.67MB, BC7=21.33MB, RGBA8=85.33MB, HDR=170.66MB, NoMip BC1=8.00MB
	TestTrue(TEXT("4K BC1 with mips must be ~10.67 MB"), FMath::IsNearlyEqual(DefaultMB, 10.67f, 0.15f));
	TestTrue(TEXT("4K BC1 without mips must be ~8.00 MB"), FMath::IsNearlyEqual(DefaultNoMipMB, 8.00f, 0.10f));
	TestTrue(TEXT("4K BC7 with mips must be ~21.33 MB"), FMath::IsNearlyEqual(Bc7MB, 21.33f, 0.15f));
	TestTrue(TEXT("4K Uncompressed RGBA8 with mips must be ~85.33 MB"), FMath::IsNearlyEqual(UncompressedMB, 85.33f, 0.25f));
	TestTrue(TEXT("4K HDR FloatRGBA with mips must be ~170.66 MB"), FMath::IsNearlyEqual(HdrMB, 170.66f, 0.40f));

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_COMPRESSED_VRAM_4K: BC1=%.2fMB BC1_NoMip=%.2fMB BC7=%.2fMB RGBA8=%.2fMB HDR=%.2fMB"),
		DefaultMB, DefaultNoMipMB, Bc7MB, UncompressedMB, HdrMB));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixScoringCalibratedCurveTest,
	"Ombolix.Scoring.CalibratedCurve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixScoringCalibratedCurveTest::RunTest(const FString& Parameters)
{
	auto AddBatch = [](TArray<FOmbolixAuditFinding>& List, const FString& Cat, int32 Crits, int32 Warns)
	{
		for (int32 i = 0; i < Crits; ++i)
		{
			FOmbolixAuditFinding F;
			F.Severity = EOmbolixAuditSeverity::Critical;
			F.Category = Cat;
			List.Add(MoveTemp(F));
		}
		for (int32 i = 0; i < Warns; ++i)
		{
			FOmbolixAuditFinding F;
			F.Severity = EOmbolixAuditSeverity::Warning;
			F.Category = Cat;
			List.Add(MoveTemp(F));
		}
	};

	const int32 CleanScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings({});
	TestEqual(TEXT("Clean project must score 100/100"), CleanScore, 100);

	TArray<FOmbolixAuditFinding> OneWarn;
	AddBatch(OneWarn, TEXT("Material"), 0, 1);
	const int32 OneWarnScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(OneWarn);

	TArray<FOmbolixAuditFinding> OneCrit;
	AddBatch(OneCrit, TEXT("Physics"), 1, 0);
	const int32 OneCritScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(OneCrit);
	TestTrue(TEXT("1 Critical must penalize harder than 1 Warning"), OneCritScore < OneWarnScore);
	TestTrue(TEXT("1 Critical must drop score noticeably (<= 94)"), OneCritScore <= 94);

	// AAA PC_AAA profile shape vs Mobile_VR profile shape (must remain readable & separated, not 0 vs 3)
	TArray<FOmbolixAuditFinding> AaaFindings;
	AddBatch(AaaFindings, TEXT("Texture VRAM"), 1, 30);
	AddBatch(AaaFindings, TEXT("Material"), 2, 8);
	AddBatch(AaaFindings, TEXT("Blueprint Complexity"), 0, 5);
	AddBatch(AaaFindings, TEXT("Texture Mipmaps"), 0, 2);
	AddBatch(AaaFindings, TEXT("Packaging"), 0, 2);
	const int32 AaaScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(AaaFindings);

	TArray<FOmbolixAuditFinding> MobileFindings;
	AddBatch(MobileFindings, TEXT("Texture VRAM"), 37, 15);
	AddBatch(MobileFindings, TEXT("Material"), 10, 10);
	AddBatch(MobileFindings, TEXT("Reference Graph"), 1, 2);
	AddBatch(MobileFindings, TEXT("Blueprint Complexity"), 0, 5);
	AddBatch(MobileFindings, TEXT("Texture Mipmaps"), 0, 2);
	AddBatch(MobileFindings, TEXT("Packaging"), 0, 2);
	const int32 MobileScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(MobileFindings);

	TestTrue(TEXT("AAA PC_AAA score must stay readable (> 40, not collapsed to 3)"), AaaScore > 40);
	TestTrue(TEXT("AAA Mobile_VR score must stay non-zero (> 20, not collapsed to 0)"), MobileScore > 20);
	TestTrue(TEXT("PC_AAA must score at least 15 points higher than stricter Mobile_VR"), AaaScore >= MobileScore + 15);

	// Single-category extreme flood must never drop below ~60
	TArray<FOmbolixAuditFinding> SingleCatExtreme;
	AddBatch(SingleCatExtreme, TEXT("Texture VRAM"), 100, 100);
	const int32 SingleCatExtremeScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(SingleCatExtreme);
	TestTrue(TEXT("Single-category extreme flood must remain >= 60"), SingleCatExtremeScore >= 60);

	// Multi-category extreme flood (5 categories x 20C/60W) must score low (< 20)
	TArray<FOmbolixAuditFinding> MultiCatExtreme;
	AddBatch(MultiCatExtreme, TEXT("Texture VRAM"), 20, 60);
	AddBatch(MultiCatExtreme, TEXT("Material"), 20, 60);
	AddBatch(MultiCatExtreme, TEXT("Physics"), 20, 60);
	AddBatch(MultiCatExtreme, TEXT("Blueprint Tick Cast"), 20, 60);
	AddBatch(MultiCatExtreme, TEXT("Reference Graph"), 20, 60);
	const int32 MultiCatExtremeScore = FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(MultiCatExtreme);
	TestTrue(TEXT("Multi-category meltdown must drop below 20"), MultiCatExtremeScore < 20);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_SCORING_CURVE: Clean=%d 1W=%d 1C=%d AAA=%d MobileVR=%d SingleCatExtreme=%d MultiCatExtreme=%d"),
		CleanScore, OneWarnScore, OneCritScore, AaaScore, MobileScore, SingleCatExtremeScore, MultiCatExtremeScore));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixRefGraphMinCutExactTest,
	"Ombolix.ReferenceGraph.MinCutImpactExact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixRefGraphMinCutExactTest::RunTest(const FString& Parameters)
{
	constexpr int64 MB = 1024LL * 1024LL;

	const FName Root(TEXT("/Game/Test/BP_Lobby"));
	const FName BranchA(TEXT("/Game/Test/M_SharedA"));
	const FName BranchB(TEXT("/Game/Test/M_SharedB"));
	const FName DiamondShared(TEXT("/Game/Test/T_DiamondShared"));
	const FName HeavyMid(TEXT("/Game/Test/BP_HeavyChar"));
	const FName HeavyLeaf(TEXT("/Game/Test/T_HeavySkin"));

	// Graph with BOTH a shared diamond (must NOT be credited to single branch cut) AND an exclusive 100 MB subtree
	TMap<FName, TArray<FName>> Adj;
	Adj.Add(Root, { BranchA, BranchB, HeavyMid });
	Adj.Add(BranchA, { DiamondShared });
	Adj.Add(BranchB, { DiamondShared });
	Adj.Add(HeavyMid, { HeavyLeaf });

	TMap<FName, int64> Sizes;
	Sizes.Add(Root, 2 * MB);
	Sizes.Add(BranchA, 5 * MB);
	Sizes.Add(BranchB, 5 * MB);
	Sizes.Add(DiamondShared, 40 * MB); // Reachable via BOTH BranchA and BranchB
	Sizes.Add(HeavyMid, 10 * MB);
	Sizes.Add(HeavyLeaf, 90 * MB);     // Exclusively dominated by Root -> HeavyMid (10 + 90 = 100 MB)

	const TArray<FOmbolixRefEdgeCutRecommendation> Cuts =
		FOmbolixReferenceGraph::ComputeBestEdgeCutsForGraph(Adj, Sizes, { Root }, 5);

	TestTrue(TEXT("Min-Cut must return at least 1 edge recommendation"), Cuts.Num() >= 1);
	if (Cuts.Num() == 0)
	{
		return false;
	}

	const FOmbolixRefEdgeCutRecommendation& Best = Cuts[0];
	TestEqual(TEXT("Best edge cut source must be Root"), Best.EdgeFromPackage, Root);
	TestEqual(TEXT("Best edge cut target must be HeavyMid"), Best.EdgeToPackage, HeavyMid);
	TestEqual(TEXT("Reclaimable packages must be exactly 2 (HeavyMid + HeavyLeaf)"), Best.ReclaimablePackageCount, 2);
	TestTrue(TEXT("Reclaimable MB must be exactly ~100.0 MB"), FMath::IsNearlyEqual(Best.ReclaimableMB, 100.0f, 0.05f));
	TestTrue(TEXT("Root total weight must be ~152.0 MB"), FMath::IsNearlyEqual(Best.RootTotalWeightMB, 152.0f, 0.05f));

	// Second check: diamond-only graph where cutting BranchA only reclaims BranchA (5 MB), NOT DiamondShared (40 MB)
	TMap<FName, TArray<FName>> DiamondOnlyAdj;
	DiamondOnlyAdj.Add(Root, { BranchA, BranchB });
	DiamondOnlyAdj.Add(BranchA, { DiamondShared });
	DiamondOnlyAdj.Add(BranchB, { DiamondShared });

	const TArray<FOmbolixRefEdgeCutRecommendation> DiamondCuts =
		FOmbolixReferenceGraph::ComputeBestEdgeCutsForGraph(DiamondOnlyAdj, Sizes, { Root }, 5);
	TestTrue(TEXT("Diamond-only graph must return a cut"), DiamondCuts.Num() >= 1);
	if (DiamondCuts.Num() > 0)
	{
		TestTrue(TEXT("Diamond cut must reclaim ONLY 5 MB (not shared 40 MB)"),
			FMath::IsNearlyEqual(DiamondCuts[0].ReclaimableMB, 5.0f, 0.05f));
		TestEqual(TEXT("Diamond cut must reclaim only 1 package"), DiamondCuts[0].ReclaimablePackageCount, 1);
	}

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_MINCUT_EXACT: Best=%s->%s Reclaim=%.2fMB (-%d pkgs) | DiamondCut=%.2fMB"),
		*Best.EdgeFromPackage.ToString(), *Best.EdgeToPackage.ToString(), Best.ReclaimableMB, Best.ReclaimablePackageCount,
		DiamondCuts.Num() > 0 ? DiamondCuts[0].ReclaimableMB : -1.0f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixProfilerBeforeAfterDeltaTest,
	"Ombolix.Profiler.BeforeAfterDelta",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixProfilerBeforeAfterDeltaTest::RunTest(const FString& Parameters)
{
	FOmbolixProfileSummary Before;
	Before.SampleCount = 60;
	Before.AvgFps = 45.0f;
	Before.AvgFrameMs = 22.22f;
	Before.P95FrameMs = 28.50f;
	Before.SpikeCount = 52;
	Before.BottleneckType = TEXT("GPU");

	FOmbolixProfileSummary After;
	After.SampleCount = 60;
	After.AvgFps = 62.5f;
	After.AvgFrameMs = 16.00f;
	After.P95FrameMs = 17.20f;
	After.SpikeCount = 4;
	After.BottleneckType = TEXT("Balanced");

	const FOmbolixProfileDelta Delta = FOmbolixRuntimeProfiler::CompareProfiles(Before, After);
	TestTrue(TEXT("FpsDelta must be +17.5 FPS"), FMath::IsNearlyEqual(Delta.FpsDelta, 17.5f, 0.05f));
	TestTrue(TEXT("AvgFrameMsDelta must be -6.22 ms"), FMath::IsNearlyEqual(Delta.AvgFrameMsDelta, -6.22f, 0.05f));
	TestTrue(TEXT("P95FrameMsDelta must be -11.30 ms"), FMath::IsNearlyEqual(Delta.P95FrameMsDelta, -11.30f, 0.05f));
	TestEqual(TEXT("SpikeDelta must be -48"), Delta.SpikeDelta, -48);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_PROFILER_DELTA: FPS=%+.1f AvgMs=%+.2f P95Ms=%+.2f Spikes=%+d"),
		Delta.FpsDelta, Delta.AvgFrameMsDelta, Delta.P95FrameMsDelta, Delta.SpikeDelta));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FOmbolixDryRunPreviewSafetyTest,
	"Ombolix.Audit.DryRunPreviewSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FOmbolixDryRunPreviewSafetyTest::RunTest(const FString& Parameters)
{
	const FOmbolixDryRunSummary NoMip = FOmbolixAssetAuditor::PreviewProjectNoMipmaps();
	const FOmbolixDryRunSummary Oversized = FOmbolixAssetAuditor::PreviewProjectOversizedTextures(2048);
	const FOmbolixDryRunSummary ComplexCol = FOmbolixPackagingAuditor::PreviewProjectComplexCollisions();

	TestTrue(TEXT("NoMip TargetCount must be >= 0"), NoMip.TargetCount >= 0);
	TestTrue(TEXT("Oversized TargetCount must be >= 0"), Oversized.TargetCount >= 0);
	TestTrue(TEXT("Oversized EstimatedVramSavingsMB must be >= 0"), Oversized.EstimatedVramSavingsMB >= 0.0f);
	TestTrue(TEXT("ComplexCol TargetCount must be >= 0"), ComplexCol.TargetCount >= 0);

	AddInfo(FString::Printf(
		TEXT("OMBOLIX_DRYRUN_SAFETY: NoMip=%d Oversized=%d (~%.2fMB) ComplexCol=%d"),
		NoMip.TargetCount, Oversized.TargetCount, Oversized.EstimatedVramSavingsMB, ComplexCol.TargetCount));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
