#include "OmbolixAuditCommandlet.h"
#include "Ombolix.h"
#include "OmbolixAssetAuditor.h"
#include "OmbolixBenchmarkTracker.h"
#include "OmbolixBlueprintAnalyzer.h"
#include "OmbolixPackagingAuditor.h"
#include "OmbolixReferenceGraph.h"
#include "OmbolixReportExporter.h"
#include "OmbolixRulesConfig.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

UOmbolixAuditCommandlet::UOmbolixAuditCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
	ShowErrorCount = true;
}

int32 UOmbolixAuditCommandlet::Main(const FString& Params)
{
	FString OutputDir;
	FParse::Value(*Params, TEXT("OutputDir="), OutputDir);
	OutputDir = OutputDir.TrimQuotes().TrimStartAndEnd();
	if (OutputDir.IsEmpty())
	{
		OutputDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports")));
	}
	else
	{
		OutputDir = FPaths::ConvertRelativePathToFull(OutputDir);
	}

	const bool bFailOnCritical = FParse::Param(*Params, TEXT("FailOnCritical"));
	int32 MaxAllowedWarnings = -1;
	FParse::Value(*Params, TEXT("MaxAllowedWarnings="), MaxAllowedWarnings);

	int32 ParsedMaxAssets = -1;
	const bool bHasMaxAssets = FParse::Value(*Params, TEXT("MaxAssets="), ParsedMaxAssets);
	const int32 AssetLimit = bHasMaxAssets ? FMath::Max(0, ParsedMaxAssets) : 300;
	const int32 BlueprintLimit = bHasMaxAssets ? FMath::Max(0, ParsedMaxAssets) : 200;
	const int32 PackagingLimit = bHasMaxAssets ? FMath::Max(0, ParsedMaxAssets) : 250;
	const int32 RefGraphLimit = bHasMaxAssets ? FMath::Max(0, ParsedMaxAssets) : 400;
	const FString MaxAssetsLabel = bHasMaxAssets
		? (AssetLimit == 0 ? TEXT("UNLIMITED") : FString::FromInt(AssetLimit))
		: TEXT("DEFAULT(300/200/250/400)");

	FString RulesFile;
	FParse::Value(*Params, TEXT("RulesFile="), RulesFile);
	RulesFile = RulesFile.TrimQuotes().TrimStartAndEnd();

	FString ProfileName;
	FParse::Value(*Params, TEXT("Profile="), ProfileName);
	ProfileName = ProfileName.TrimQuotes().TrimStartAndEnd();

	if (!RulesFile.IsEmpty())
	{
		FOmbolixRulesConfig::SetActiveRules(FOmbolixRulesConfig::LoadRules(RulesFile));
	}
	else if (!ProfileName.IsEmpty())
	{
		FOmbolixRulesConfig::SetActiveRules(FOmbolixRulesConfig::LoadProfile(ProfileName));
	}
	else
	{
		FOmbolixRulesConfig::SetActiveRules(FOmbolixRulesConfig::LoadRules());
	}

	if (!IFileManager::Get().MakeDirectory(*OutputDir, true))
	{
		UE_LOG(LogOmbolix, Error, TEXT("OmbolixAuditCommandlet: OutputDir olusturulamadi: %s"), *OutputDir);
		return 1;
	}

	UE_LOG(LogOmbolix, Display, TEXT("OMBOLIX_CI_START: Project=%s OutputDir=%s MaxAssets=%s FailOnCritical=%d"),
		FApp::GetProjectName(), *OutputDir, *MaxAssetsLabel, bFailOnCritical ? 1 : 0);

	// Ensure AssetRegistry is fully populated in headless commandlet mode
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	AssetRegistry.SearchAllAssets(true);

	// 1. Asset Auditor (Texture VRAM, StaticMesh, Material)
	TArray<FOmbolixAuditFinding> Combined = FOmbolixAssetAuditor::ScanProjectAssets(AssetLimit);

	// 2. Blueprint UEdGraph Analyzer
	const TArray<FOmbolixAuditFinding> BpFindings = FOmbolixBlueprintAnalyzer::ScanProjectBlueprints(BlueprintLimit);
	Combined.Append(BpFindings);

	// 2b. Physics, Audio & Packaging Auditor
	const TArray<FOmbolixAuditFinding> PackagingFindings = FOmbolixPackagingAuditor::ScanProjectPackaging(PackagingLimit);
	Combined.Append(PackagingFindings);

	// 3. Deep Transitive Reference Memory Graph + Min-Cut Edge Impact Analysis
	const TArray<FOmbolixRefChainReport> HeavyChains = FOmbolixReferenceGraph::AnalyzeTopHeavyChains(10, RefGraphLimit);
	Combined.Append(FOmbolixReferenceGraph::ConvertToAuditFindings(HeavyChains));
	const TArray<FOmbolixRefEdgeCutRecommendation> MinCuts = FOmbolixReferenceGraph::AnalyzeBestEdgeCuts(10, RefGraphLimit);
	for (int32 i = 0; i < FMath::Min(3, MinCuts.Num()); ++i)
	{
		const FOmbolixRefEdgeCutRecommendation& Cut = MinCuts[i];
		UE_LOG(LogOmbolix, Display, TEXT("OMBOLIX_CI_MINCUT_%d: Cut %s -> %s (Root=%s) saves %.2f MB (-%d packages)"),
			i + 1,
			*Cut.EdgeFromPackage.ToString(),
			*Cut.EdgeToPackage.ToString(),
			*Cut.RootPackage.ToString(),
			Cut.ReclaimableMB,
			Cut.ReclaimablePackageCount);
	}

	Combined.Sort([](const FOmbolixAuditFinding& A, const FOmbolixAuditFinding& B)
	{
		if (A.Severity != B.Severity)
		{
			return static_cast<uint8>(A.Severity) < static_cast<uint8>(B.Severity);
		}
		return A.EstimatedSavingsMB > B.EstimatedSavingsMB;
	});

	// 4. Health Score & Baseline Delta
	const FString BaselinePath = FPaths::Combine(OutputDir, TEXT("baseline.json"));
	const FOmbolixBenchmarkDelta Delta = FOmbolixBenchmarkTracker::EvaluateAgainstBaseline(Combined, true, BaselinePath);

	// 5. Export .md, .html, .sarif, and .junit.xml reports
	const FOmbolixReportExportResult ExportRes = FOmbolixReportExporter::ExportAuditReport(Combined, TEXT("OmbolixCI"), OutputDir);
	const FString SarifPath = FPaths::Combine(OutputDir, TEXT("ombolix_ci_report.sarif"));
	const FString JUnitPath = FPaths::Combine(OutputDir, TEXT("ombolix_ci_report.junit.xml"));
	const bool bSavedSarif = FOmbolixReportExporter::ExportSarif(Combined, SarifPath);
	const bool bSavedJUnit = FOmbolixReportExporter::ExportJUnitXml(Combined, JUnitPath);

	// 6. Write ombolix_ci_report.json
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("project_name"), FApp::GetProjectName());
	Root->SetStringField(TEXT("max_assets_mode"), MaxAssetsLabel);
	Root->SetStringField(TEXT("timestamp"), FDateTime::Now().ToString(TEXT("%d.%m.%Y %H:%M:%S")));
	Root->SetNumberField(TEXT("health_score"), Delta.Current.HealthScore);
	Root->SetNumberField(TEXT("critical_count"), Delta.Current.CriticalCount);
	Root->SetNumberField(TEXT("warning_count"), Delta.Current.WarningCount);
	Root->SetNumberField(TEXT("info_count"), Delta.Current.InfoCount);
	Root->SetNumberField(TEXT("total_findings"), Delta.Current.TotalFindings);
	Root->SetNumberField(TEXT("estimated_potential_savings_mb"), Delta.Current.EstimatedPotentialSavingsMB);
	Root->SetBoolField(TEXT("has_baseline"), Delta.bHasBaseline);
	Root->SetNumberField(TEXT("score_delta"), Delta.ScoreDelta);
	Root->SetStringField(TEXT("markdown_report"), ExportRes.MarkdownPath);
	Root->SetStringField(TEXT("html_report"), ExportRes.HtmlPath);
	Root->SetStringField(TEXT("sarif_report"), SarifPath);
	Root->SetStringField(TEXT("junit_report"), JUnitPath);

	TArray<TSharedPtr<FJsonValue>> FindingsArray;
	for (const FOmbolixAuditFinding& F : Combined)
	{
		TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("severity"), FOmbolixAssetAuditor::SeverityToString(F.Severity));
		Item->SetStringField(TEXT("category"), F.Category);
		Item->SetStringField(TEXT("asset_path"), F.AssetPath);
		Item->SetStringField(TEXT("summary"), F.Summary);
		Item->SetNumberField(TEXT("estimated_savings_mb"), F.EstimatedSavingsMB);
		Item->SetStringField(TEXT("recommended_fix"), F.RecommendedFix);
		FindingsArray.Add(MakeShared<FJsonValueObject>(Item));
	}
	Root->SetArrayField(TEXT("findings"), FindingsArray);

	TArray<TSharedPtr<FJsonValue>> MinCutArray;
	for (const FOmbolixRefEdgeCutRecommendation& Cut : MinCuts)
	{
		TSharedRef<FJsonObject> CutObj = MakeShared<FJsonObject>();
		CutObj->SetStringField(TEXT("root_package"), Cut.RootPackage.ToString());
		CutObj->SetStringField(TEXT("edge_from"), Cut.EdgeFromPackage.ToString());
		CutObj->SetStringField(TEXT("edge_to"), Cut.EdgeToPackage.ToString());
		CutObj->SetNumberField(TEXT("reclaimable_mb"), Cut.ReclaimableMB);
		CutObj->SetNumberField(TEXT("reclaimable_packages"), Cut.ReclaimablePackageCount);
		CutObj->SetNumberField(TEXT("root_total_weight_mb"), Cut.RootTotalWeightMB);
		MinCutArray.Add(MakeShared<FJsonValueObject>(CutObj));
	}
	Root->SetArrayField(TEXT("min_cut_recommendations"), MinCutArray);

	FString JsonOutput;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonOutput);
	FJsonSerializer::Serialize(Root, Writer);

	const FString JsonPath = FPaths::Combine(OutputDir, TEXT("ombolix_ci_report.json"));
	const bool bSavedJson = FFileHelper::SaveStringToFile(JsonOutput, *JsonPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	if (!bSavedJson || !ExportRes.bSuccess || !bSavedSarif || !bSavedJUnit)
	{
		UE_LOG(LogOmbolix, Error, TEXT("OMBOLIX_CI_ERROR: Rapor dosyalari yazilamadi (JSON=%d, MD/HTML=%d, SARIF=%d, JUNIT=%d)."),
			bSavedJson ? 1 : 0, ExportRes.bSuccess ? 1 : 0, bSavedSarif ? 1 : 0, bSavedJUnit ? 1 : 0);
		return 1;
	}

	UE_LOG(LogOmbolix, Display,
		TEXT("OMBOLIX_CI_SUMMARY: HealthScore=%d/100 Total=%d Critical=%d Warning=%d Info=%d SavingsMB=%.2f"),
		Delta.Current.HealthScore, Delta.Current.TotalFindings, Delta.Current.CriticalCount,
		Delta.Current.WarningCount, Delta.Current.InfoCount, Delta.Current.EstimatedPotentialSavingsMB);
	UE_LOG(LogOmbolix, Display, TEXT("OMBOLIX_CI_FILES: JSON=%s | MD=%s | HTML=%s | SARIF=%s | JUNIT=%s"),
		*JsonPath, *ExportRes.MarkdownPath, *ExportRes.HtmlPath, *SarifPath, *JUnitPath);

	if (bFailOnCritical && Delta.Current.CriticalCount > 0)
	{
		UE_LOG(LogOmbolix, Error, TEXT("OMBOLIX_CI_FAIL: -FailOnCritical aktif ve %d kritik bulgu tespit edildi."),
			Delta.Current.CriticalCount);
		return 1;
	}

	if (MaxAllowedWarnings >= 0 && Delta.Current.WarningCount > MaxAllowedWarnings)
	{
		UE_LOG(LogOmbolix, Error, TEXT("OMBOLIX_CI_FAIL: -MaxAllowedWarnings=%d asildi (WarningCount=%d)."),
			MaxAllowedWarnings, Delta.Current.WarningCount);
		return 1;
	}

	return 0;
}
