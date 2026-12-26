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
	/** Exports audit findings to Saved/OmbolixReports as both .md and .html files. */
	static FOmbolixReportExportResult ExportAuditReport(
		const TArray<FOmbolixAuditFinding>& Findings,
		const FString& FilePrefix = TEXT("OmbolixAudit")
	);
};
