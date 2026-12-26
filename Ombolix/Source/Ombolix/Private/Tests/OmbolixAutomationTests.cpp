#include "Misc/AutomationTest.h"
#include "OmbolixActionExecutor.h"
#include "OmbolixAssetAuditor.h"
#include "OmbolixBlueprintAnalyzer.h"
#include "OmbolixReportExporter.h"
#include "OmbolixSettings.h"
#include "Editor.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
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

#endif // WITH_DEV_AUTOMATION_TESTS
