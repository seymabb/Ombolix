#pragma once

#include "CoreMinimal.h"
#include "OmbolixAssetAuditor.h"

struct FOmbolixReportExportResult
{
	bool bSuccess = false;
	FString MarkdownPath;
	FString HtmlPath;
	FString Message;
};

class FOmbolixReportExporter
{
public:
	/** Exports audit findings to Saved/OmbolixReports (or OutputDirOverride) as both .md and .html files with Health Score & Before/After Delta. */
	static FOmbolixReportExportResult ExportAuditReport(
		const TArray<FOmbolixAuditFinding>& Findings,
		const FString& FilePrefix = TEXT("OmbolixAudit"),
		const FString& OutputDirOverride = FString()
	);

	/** Exports audit findings as a valid SARIF 2.1.0 JSON report (GitHub Code Scanning compatible). */
	static bool ExportSarif(const TArray<FOmbolixAuditFinding>& Findings, const FString& OutputPath);

	/** Exports audit findings as a valid JUnit XML report (Jenkins / GitLab / GitHub Actions compatible). */
	static bool ExportJUnitXml(const TArray<FOmbolixAuditFinding>& Findings, const FString& OutputPath);
};
