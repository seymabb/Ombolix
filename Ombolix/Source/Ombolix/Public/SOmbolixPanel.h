#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "OmbolixAssetAuditor.h"
#include "Widgets/SCompoundWidget.h"

struct FOmbolixRefIssue;
class SScrollBox;
class SMultiLineEditableTextBox;
class STextBlock;

class SOmbolixPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOmbolixPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SOmbolixPanel() override;

private:
	FReply OnSendClicked();
	FReply OnScanReferencesClicked();
	FReply OnGetSceneSummaryClicked();
	FReply OnSpawnTestLightClicked();
	FReply OnRestartBackendClicked();
	FReply OnRunPerformanceAuditClicked();
	FReply OnExportAuditReportClicked();
	FReply OnFixStaticMeshTicksClicked();
	FReply OnAnalyzeViewportClicked();
	void RefreshBackendStatus();
	void PopulateAuditFindings(const TArray<FOmbolixAuditFinding>& Findings);
	void ExecuteAndDisplayAction(const FString& ActionJson);
	void AppendProposedActionCard(const FString& ActionJson);
	void AppendReferenceIssues(const TArray<FOmbolixRefIssue>& Issues, int32 Threshold);
	static void FocusAssetInContentBrowser(FName PackageName);
	void AppendMessage(const FString& Sender, const FString& Message);

	TSharedPtr<SScrollBox> ChatHistoryBox;
	TSharedPtr<SScrollBox> AuditReportBox;
	TSharedPtr<STextBlock> AuditSummaryText;
	TSharedPtr<SMultiLineEditableTextBox> PromptInputBox;
	TArray<TSharedPtr<FString>> ModeOptions;
	TSharedPtr<FString> SelectedMode;
	FString LastProjectContext;
	TArray<FOmbolixAuditFinding> LastAuditFindings;
	FTSTicker::FDelegateHandle ActiveScanHandle;
	FTSTicker::FDelegateHandle AssetAuditHandle;
	FTSTicker::FDelegateHandle BlueprintAuditHandle;
	FTSTicker::FDelegateHandle HealthTickerHandle;
	bool bIsScanning = false;
	bool bIsAuditing = false;
	bool bBackendOnline = false;
};
