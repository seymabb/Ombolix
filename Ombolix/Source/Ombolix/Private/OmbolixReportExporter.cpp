#include "OmbolixReportExporter.h"
#include "Ombolix.h"
#include "OmbolixBenchmarkTracker.h"
#include "OmbolixRuntimeProfiler.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	FString EscapeHtml(const FString& Input)
	{
		FString Out = Input;
		Out.ReplaceInline(TEXT("&"), TEXT("&amp;"));
		Out.ReplaceInline(TEXT("<"), TEXT("&lt;"));
		Out.ReplaceInline(TEXT(">"), TEXT("&gt;"));
		Out.ReplaceInline(TEXT("\""), TEXT("&quot;"));
		Out.ReplaceInline(TEXT("'"), TEXT("&apos;"));
		return Out;
	}

	FString EscapeMarkdownCell(const FString& Input)
	{
		FString Out = Input;
		Out.ReplaceInline(TEXT("|"), TEXT("\\|"));
		Out.ReplaceInline(TEXT("\n"), TEXT(" "));
		Out.ReplaceInline(TEXT("\r"), TEXT(""));
		return Out;
	}
}

FOmbolixReportExportResult FOmbolixReportExporter::ExportAuditReport(
	const TArray<FOmbolixAuditFinding>& Findings,
	const FString& FilePrefix,
	const FString& OutputDirOverride)
{
	FOmbolixReportExportResult Res;

	const FString ReportDir = OutputDirOverride.TrimStartAndEnd().IsEmpty()
		? FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports")))
		: FPaths::ConvertRelativePathToFull(OutputDirOverride.TrimStartAndEnd());
	if (!IFileManager::Get().MakeDirectory(*ReportDir, true))
	{
		Res.Message = FString::Printf(TEXT("Rapor klasoru olusturulamadi: %s"), *ReportDir);
		UE_LOG(LogOmbolix, Error, TEXT("ReportExporter failed to create directory '%s'."), *ReportDir);
		return Res;
	}

	const FDateTime Now = FDateTime::Now();
	const FString TimestampFile = Now.ToString(TEXT("%Y%m%d_%H%M%S"));
	const FString TimestampHuman = Now.ToString(TEXT("%d.%m.%Y %H:%M:%S"));
	const FString CleanPrefix = FilePrefix.TrimStartAndEnd().IsEmpty() ? TEXT("OmbolixAudit") : FilePrefix.TrimStartAndEnd();
	const FString ProjectName = FApp::GetProjectName();

	const FString BaselinePath = FPaths::Combine(ReportDir, TEXT("baseline.json"));
	const FOmbolixBenchmarkDelta Delta = FOmbolixBenchmarkTracker::EvaluateAgainstBaseline(Findings, false, BaselinePath);
	const int32 HealthScore = Delta.Current.HealthScore;
	const int32 CriticalCount = Delta.Current.CriticalCount;
	const int32 WarningCount = Delta.Current.WarningCount;
	const int32 InfoCount = Delta.Current.InfoCount;
	const float TotalSavingsMB = Delta.Current.EstimatedPotentialSavingsMB;

	TArray<FOmbolixFrameSample> LiveSamples;
	LiveSamples.Add(FOmbolixRuntimeProfiler::CaptureCurrentFrameSample());
	const FOmbolixProfileSummary ProfileSummary = FOmbolixRuntimeProfiler::AnalyzeSamples(LiveSamples);

	// Build Markdown
	FString Md;
	Md += FString::Printf(TEXT("# Ombolix UE 5.8 Performans Denetim Raporu\n\n"));
	Md += FString::Printf(TEXT("- **Proje:** `%s`\n"), *ProjectName);
	Md += FString::Printf(TEXT("- **Tarih:** `%s`\n"), *TimestampHuman);
	Md += FString::Printf(TEXT("- **Proje Saglik Skoru:** **`%d / 100`**\n"), HealthScore);
	Md += FString::Printf(TEXT("- **Toplam Bulgu:** `%d` (`%d` Kritik | `%d` Uyari | `%d` Bilgi)\n"), Findings.Num(), CriticalCount, WarningCount, InfoCount);
	Md += FString::Printf(TEXT("- **Toplam Tahmini VRAM Tasarrufu:** `~%.2f MB`\n"), TotalSavingsMB);
	Md += FString::Printf(TEXT("- **Runtime Telemetri:** `AvgFPS=%.1f` | `P95=%.2f ms` | `Darbogaz=%s` | `TexturePool=%.0f MB`\n\n"),
		ProfileSummary.AvgFps, ProfileSummary.P95FrameMs, *ProfileSummary.BottleneckType, ProfileSummary.TexturePoolMB);

	Md += TEXT("## Proje Saglik Skoru & Once/Sonra Karsilastirma\n\n");
	if (Delta.bHasBaseline)
	{
		Md += TEXT("| Metrik | Once (Baseline) | Simdi | Fark (Delta) |\n");
		Md += TEXT("| :--- | ---: | ---: | ---: |\n");
		Md += FString::Printf(TEXT("| Saglik Skoru (0-100) | %d | %d | %+d |\n"), Delta.Baseline.HealthScore, Delta.Current.HealthScore, Delta.ScoreDelta);
		Md += FString::Printf(TEXT("| Kritik Bulgu | %d | %d | %+d |\n"), Delta.Baseline.CriticalCount, Delta.Current.CriticalCount, Delta.CriticalDelta);
		Md += FString::Printf(TEXT("| Uyari Bulgu | %d | %d | %+d |\n"), Delta.Baseline.WarningCount, Delta.Current.WarningCount, Delta.WarningDelta);
		Md += FString::Printf(TEXT("| Potansiyel VRAM Yuku (MB) | %.2f | %.2f | Tasarruf: %.2f MB |\n\n"),
			Delta.Baseline.EstimatedPotentialSavingsMB, Delta.Current.EstimatedPotentialSavingsMB, Delta.SavedVramMB);
	}
	else
	{
		Md += FString::Printf(TEXT("> Mevcut Saglik Skoru: **%d / 100** (Once/Sonra karsilastirmasi icin `baseline.json` henuz olusturulmamis).\n\n"), HealthScore);
	}

	if (Findings.Num() == 0)
	{
		Md += TEXT("> Temiz! `/Game` altinda kritik VRAM, StaticMesh, Material veya Blueprint sorunu bulunamadi.\n");
	}
	else
	{
		Md += TEXT("| Onem | Kategori | Asset | Ozet | Tahmini Tasarruf (MB) | Onerilen Cozum |\n");
		Md += TEXT("| :--- | :--- | :--- | :--- | ---: | :--- |\n");
		for (const FOmbolixAuditFinding& F : Findings)
		{
			Md += FString::Printf(TEXT("| %s | %s | `%s` | %s | %.2f | %s |\n"),
				*FOmbolixAssetAuditor::SeverityToString(F.Severity),
				*EscapeMarkdownCell(F.Category),
				*EscapeMarkdownCell(F.AssetPath),
				*EscapeMarkdownCell(F.Summary),
				F.EstimatedSavingsMB,
				*EscapeMarkdownCell(F.RecommendedFix));
		}
	}

	// Build HTML
	FString Html;
	Html += TEXT("<!DOCTYPE html><html lang=\"tr\"><head><meta charset=\"utf-8\">");
	Html += TEXT("<title>Ombolix UE 5.8 Performans Denetim Raporu</title>");
	Html += TEXT("<style>body{font-family:Segoe UI,Arial,sans-serif;background:#0B0E14;color:#E2E8F0;margin:24px;}h1{color:#00E5FF;}");
	Html += TEXT(".cards{display:flex;gap:12px;margin:16px 0;flex-wrap:wrap;}.card{background:#141923;border:1px solid #263042;border-radius:8px;padding:12px 16px;}");
	Html += TEXT("table{width:100%;border-collapse:collapse;background:#141923;margin-top:16px;}th,td{border:1px solid #263042;padding:8px 10px;text-align:left;font-size:13px;}");
	Html += TEXT("th{background:#1B2333;color:#00E5FF;}.sev-KRITIK{color:#F87171;font-weight:bold;}.sev-UYARI{color:#FACC15;font-weight:bold;}.sev-BILGI{color:#60A5FA;font-weight:bold;}</style></head><body>");
	Html += FString::Printf(TEXT("<h1>Ombolix UE 5.8 Performans Denetim Raporu</h1><p>Proje: <b>%s</b> | Tarih: <b>%s</b></p>"),
		*EscapeHtml(ProjectName), *EscapeHtml(TimestampHuman));
	Html += TEXT("<div class=\"cards\">");
	Html += FString::Printf(TEXT("<div class=\"card\">Saglik Skoru: <b style=\"color:#00E5FF;font-size:18px;\">%d / 100</b></div>"), HealthScore);
	Html += FString::Printf(TEXT("<div class=\"card\">Toplam Bulgu: <b>%d</b></div>"), Findings.Num());
	Html += FString::Printf(TEXT("<div class=\"card\">Kritik: <b class=\"sev-KRITIK\">%d</b></div>"), CriticalCount);
	Html += FString::Printf(TEXT("<div class=\"card\">Uyari: <b class=\"sev-UYARI\">%d</b></div>"), WarningCount);
	Html += FString::Printf(TEXT("<div class=\"card\">Bilgi: <b class=\"sev-BILGI\">%d</b></div>"), InfoCount);
	Html += FString::Printf(TEXT("<div class=\"card\">Tahmini VRAM Tasarrufu: <b>~%.2f MB</b></div>"), TotalSavingsMB);
	Html += FString::Printf(TEXT("<div class=\"card\">Telemetri: <b>%.1f FPS | P95 %.2f ms | %s | Pool %.0f MB</b></div>"),
		ProfileSummary.AvgFps, ProfileSummary.P95FrameMs, *EscapeHtml(ProfileSummary.BottleneckType), ProfileSummary.TexturePoolMB);
	Html += TEXT("</div>");

	if (Delta.bHasBaseline)
	{
		Html += TEXT("<h2>Once / Sonra Benchmark Karsilastirmasi</h2>");
		Html += TEXT("<table><thead><tr><th>Metrik</th><th>Once (Baseline)</th><th>Simdi</th><th>Fark (Delta)</th></tr></thead><tbody>");
		Html += FString::Printf(TEXT("<tr><td>Saglik Skoru (0-100)</td><td>%d</td><td>%d</td><td><b>%+d</b></td></tr>"),
			Delta.Baseline.HealthScore, Delta.Current.HealthScore, Delta.ScoreDelta);
		Html += FString::Printf(TEXT("<tr><td>Kritik Bulgu</td><td>%d</td><td>%d</td><td>%+d</td></tr>"),
			Delta.Baseline.CriticalCount, Delta.Current.CriticalCount, Delta.CriticalDelta);
		Html += FString::Printf(TEXT("<tr><td>Uyari Bulgu</td><td>%d</td><td>%d</td><td>%+d</td></tr>"),
			Delta.Baseline.WarningCount, Delta.Current.WarningCount, Delta.WarningDelta);
		Html += FString::Printf(TEXT("<tr><td>Potansiyel VRAM Yuku (MB)</td><td>%.2f</td><td>%.2f</td><td>Tasarruf: %.2f MB</td></tr>"),
			Delta.Baseline.EstimatedPotentialSavingsMB, Delta.Current.EstimatedPotentialSavingsMB, Delta.SavedVramMB);
		Html += TEXT("</tbody></table>");
	}

	if (Findings.Num() == 0)
	{
		Html += TEXT("<p>Temiz! /Game altinda kritik VRAM, StaticMesh, Material veya Blueprint sorunu bulunamadi.</p>");
	}
	else
	{
		Html += TEXT("<table><thead><tr><th>Onem</th><th>Kategori</th><th>Asset</th><th>Ozet</th><th>Tasarruf (MB)</th><th>Onerilen Cozum</th></tr></thead><tbody>");
		for (const FOmbolixAuditFinding& F : Findings)
		{
			const FString Sev = FOmbolixAssetAuditor::SeverityToString(F.Severity);
			Html += FString::Printf(
				TEXT("<tr><td class=\"sev-%s\">%s</td><td>%s</td><td><code>%s</code></td><td>%s</td><td>%.2f</td><td>%s</td></tr>"),
				*EscapeHtml(Sev), *EscapeHtml(Sev), *EscapeHtml(F.Category),
				*EscapeHtml(F.AssetPath), *EscapeHtml(F.Summary), F.EstimatedSavingsMB, *EscapeHtml(F.RecommendedFix));
		}
		Html += TEXT("</tbody></table>");
	}
	Html += TEXT("</body></html>");

	const FString MdPath = FPaths::Combine(ReportDir, FString::Printf(TEXT("%s_%s.md"), *CleanPrefix, *TimestampFile));
	const FString HtmlPath = FPaths::Combine(ReportDir, FString::Printf(TEXT("%s_%s.html"), *CleanPrefix, *TimestampFile));

	const bool bSavedMd = FFileHelper::SaveStringToFile(Md, *MdPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	const bool bSavedHtml = FFileHelper::SaveStringToFile(Html, *HtmlPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	if (!bSavedMd || !bSavedHtml)
	{
		Res.Message = TEXT("Rapor dosyalari diske yazilamadi.");
		UE_LOG(LogOmbolix, Error, TEXT("ReportExporter failed to write files (MD=%d, HTML=%d)."), bSavedMd ? 1 : 0, bSavedHtml ? 1 : 0);
		return Res;
	}

	Res.bSuccess = true;
	Res.MarkdownPath = MdPath;
	Res.HtmlPath = HtmlPath;
	Res.Message = FString::Printf(TEXT("Rapor disa aktarildi:\n- MD: %s\n- HTML: %s"), *MdPath, *HtmlPath);
	UE_LOG(LogOmbolix, Log, TEXT("Exported Ombolix audit report: MD='%s', HTML='%s'"), *MdPath, *HtmlPath);
	return Res;
}

bool FOmbolixReportExporter::ExportSarif(const TArray<FOmbolixAuditFinding>& Findings, const FString& OutputPath)
{
	if (OutputPath.TrimStartAndEnd().IsEmpty())
	{
		return false;
	}

	const FString Dir = FPaths::GetPath(OutputPath);
	if (!Dir.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*Dir, true);
	}

	TArray<TSharedPtr<FJsonValue>> ResultsArray;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		TSharedRef<FJsonObject> ResObj = MakeShared<FJsonObject>();
		FString RuleSuffix = F.Category.TrimStartAndEnd();
		RuleSuffix.ReplaceInline(TEXT(" "), TEXT("_"));
		if (RuleSuffix.IsEmpty()) { RuleSuffix = TEXT("General"); }
		ResObj->SetStringField(TEXT("ruleId"), FString::Printf(TEXT("OMBOLIX/%s"), *RuleSuffix));

		FString Level = TEXT("note");
		if (F.Severity == EOmbolixAuditSeverity::Critical) { Level = TEXT("error"); }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { Level = TEXT("warning"); }
		ResObj->SetStringField(TEXT("level"), Level);

		TSharedRef<FJsonObject> MsgObj = MakeShared<FJsonObject>();
		const FString FullMsg = F.RecommendedFix.IsEmpty()
			? F.Summary
			: FString::Printf(TEXT("%s | Fix: %s"), *F.Summary, *F.RecommendedFix);
		MsgObj->SetStringField(TEXT("text"), FullMsg);
		ResObj->SetObjectField(TEXT("message"), MsgObj);

		TSharedRef<FJsonObject> ArtifactLoc = MakeShared<FJsonObject>();
		ArtifactLoc->SetStringField(TEXT("uri"), F.AssetPath.IsEmpty() ? TEXT("/Game") : F.AssetPath);
		TSharedRef<FJsonObject> PhysLoc = MakeShared<FJsonObject>();
		PhysLoc->SetObjectField(TEXT("artifactLocation"), ArtifactLoc);
		TSharedRef<FJsonObject> LocWrapper = MakeShared<FJsonObject>();
		LocWrapper->SetObjectField(TEXT("physicalLocation"), PhysLoc);

		TArray<TSharedPtr<FJsonValue>> Locations;
		Locations.Add(MakeShared<FJsonValueObject>(LocWrapper));
		ResObj->SetArrayField(TEXT("locations"), Locations);

		ResultsArray.Add(MakeShared<FJsonValueObject>(ResObj));
	}

	TSharedRef<FJsonObject> DriverObj = MakeShared<FJsonObject>();
	DriverObj->SetStringField(TEXT("name"), TEXT("Ombolix UE 5.8 Auditor"));
	DriverObj->SetStringField(TEXT("version"), TEXT("1.0.0-rc1"));
	DriverObj->SetStringField(TEXT("informationUri"), TEXT("https://github.com/ombolix/ombolix"));

	TSharedRef<FJsonObject> ToolObj = MakeShared<FJsonObject>();
	ToolObj->SetObjectField(TEXT("driver"), DriverObj);

	TSharedRef<FJsonObject> RunObj = MakeShared<FJsonObject>();
	RunObj->SetObjectField(TEXT("tool"), ToolObj);
	RunObj->SetArrayField(TEXT("results"), ResultsArray);

	TArray<TSharedPtr<FJsonValue>> RunsArray;
	RunsArray.Add(MakeShared<FJsonValueObject>(RunObj));

	TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	RootObj->SetStringField(TEXT("$schema"), TEXT("https://json.schemastore.org/sarif-2.1.0.json"));
	RootObj->SetStringField(TEXT("version"), TEXT("2.1.0"));
	RootObj->SetArrayField(TEXT("runs"), RunsArray);

	FString OutputJson;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputJson);
	if (!FJsonSerializer::Serialize(RootObj, Writer))
	{
		return false;
	}

	return FFileHelper::SaveStringToFile(OutputJson, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

bool FOmbolixReportExporter::ExportJUnitXml(const TArray<FOmbolixAuditFinding>& Findings, const FString& OutputPath)
{
	if (OutputPath.TrimStartAndEnd().IsEmpty())
	{
		return false;
	}

	const FString Dir = FPaths::GetPath(OutputPath);
	if (!Dir.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*Dir, true);
	}

	int32 FailureCount = 0;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical || F.Severity == EOmbolixAuditSeverity::Warning)
		{
			++FailureCount;
		}
	}

	const int32 TestCount = FMath::Max(1, Findings.Num());
	FString Xml;
	Xml += TEXT("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
	Xml += FString::Printf(TEXT("<testsuite name=\"OmbolixAudit\" tests=\"%d\" failures=\"%d\" errors=\"0\">\n"),
		TestCount, FailureCount);

	if (Findings.Num() == 0)
	{
		Xml += TEXT("  <testcase classname=\"Ombolix.Audit\" name=\"ProjectAuditClean\"/>\n");
	}
	else
	{
		for (int32 i = 0; i < Findings.Num(); ++i)
		{
			const FOmbolixAuditFinding& F = Findings[i];
			const FString ClassName = FString::Printf(TEXT("Ombolix.%s"),
				*(F.Category.IsEmpty() ? FString(TEXT("General")) : F.Category));
			const FString CaseName = F.AssetPath.IsEmpty()
				? FString::Printf(TEXT("Finding_%d"), i + 1)
				: F.AssetPath;

			if (F.Severity == EOmbolixAuditSeverity::Critical || F.Severity == EOmbolixAuditSeverity::Warning)
			{
				const FString SevType = FOmbolixAssetAuditor::SeverityToString(F.Severity);
				Xml += FString::Printf(TEXT("  <testcase classname=\"%s\" name=\"%s\">\n"),
					*EscapeHtml(ClassName), *EscapeHtml(CaseName));
				Xml += FString::Printf(TEXT("    <failure type=\"%s\" message=\"%s\">%s</failure>\n"),
					*EscapeHtml(SevType), *EscapeHtml(F.Summary), *EscapeHtml(F.RecommendedFix));
				Xml += TEXT("  </testcase>\n");
			}
			else
			{
				Xml += FString::Printf(TEXT("  <testcase classname=\"%s\" name=\"%s\"/>\n"),
					*EscapeHtml(ClassName), *EscapeHtml(CaseName));
			}
		}
	}

	Xml += TEXT("</testsuite>\n");
	return FFileHelper::SaveStringToFile(Xml, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
