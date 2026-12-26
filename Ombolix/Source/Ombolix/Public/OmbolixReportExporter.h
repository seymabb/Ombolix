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
};
