#include "OmbolixReportExporter.h"
#include "Ombolix.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FString EscapeHtml(const FString& Input)
	{
		FString Out = Input;
		Out.ReplaceInline(TEXT("&"), TEXT("&amp;"));
		Out.ReplaceInline(TEXT("<"), TEXT("&lt;"));
		Out.ReplaceInline(TEXT(">"), TEXT("&gt;"));
		Out.ReplaceInline(TEXT("\""), TEXT("&quot;"));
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
	const FString& FilePrefix)
{
	FOmbolixReportExportResult Res;

	const FString ReportDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports")));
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

	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	int32 InfoCount = 0;
	float TotalSavingsMB = 0.0f;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++WarningCount; }
		else { ++InfoCount; }
		TotalSavingsMB += F.EstimatedSavingsMB;
	}

	// Build Markdown
	FString Md;
	Md += FString::Printf(TEXT("# Ombolix UE 5.8 Performans Denetim Raporu\n\n"));
	Md += FString::Printf(TEXT("- **Proje:** `%s`\n"), *ProjectName);
	Md += FString::Printf(TEXT("- **Tarih:** `%s`\n"), *TimestampHuman);
	Md += FString::Printf(TEXT("- **Toplam Bulgu:** `%d` (`%d` Kritik | `%d` Uyari | `%d` Bilgi)\n"), Findings.Num(), CriticalCount, WarningCount, InfoCount);
	Md += FString::Printf(TEXT("- **Toplam Tahmini VRAM Tasarrufu:** `~%.2f MB`\n\n"), TotalSavingsMB);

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
	Html += FString::Printf(TEXT("<div class=\"card\">Toplam Bulgu: <b>%d</b></div>"), Findings.Num());
	Html += FString::Printf(TEXT("<div class=\"card\">Kritik: <b class=\"sev-KRITIK\">%d</b></div>"), CriticalCount);
	Html += FString::Printf(TEXT("<div class=\"card\">Uyari: <b class=\"sev-UYARI\">%d</b></div>"), WarningCount);
	Html += FString::Printf(TEXT("<div class=\"card\">Bilgi: <b class=\"sev-BILGI\">%d</b></div>"), InfoCount);
	Html += FString::Printf(TEXT("<div class=\"card\">Tahmini VRAM Tasarrufu: <b>~%.2f MB</b></div>"), TotalSavingsMB);
	Html += TEXT("</div>");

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
