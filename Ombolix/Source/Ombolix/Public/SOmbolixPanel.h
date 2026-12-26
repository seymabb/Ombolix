#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "OmbolixAssetAuditor.h"
#include "Widgets/SCompoundWidget.h"

struct FOmbolixRefIssue;
class SScrollBox;
class SMultiLineEditableTextBox;
class STextBlock;
class SWidget;

class SOmbolixPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SOmbolixPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SOmbolixPanel() override;

private:
	TSharedRef<SWidget> BuildAuditTab();
	TSharedRef<SWidget> BuildSolversAndProfilerTab();
	TSharedRef<SWidget> BuildAiAndVisionTab();

	// Tab 0: Audit (100% Offline)
	FReply OnRunPerformanceAuditClicked();
	FReply OnExportAuditReportClicked();
	void OnProfileSelected(TSharedPtr<FString> NewProfile);

	// Tab 1: Solvers & Live Profiler (100% Offline)
	FReply OnFixNoMipmapsClicked();
	FReply OnFixOverlappingLightsClicked();
	FReply OnFixComplexCollisionsClicked();
	FReply OnFixStaticMeshTicksClicked();
	FReply OnMeasureFrameTelemetryClicked();

	// Tab 2: AI & Vision (Optional Localhost Backend)
	FReply OnSendClicked();
	FReply OnAnalyzeViewportClicked();
	FReply OnGetSceneSummaryClicked();
	FReply OnScanReferencesClicked();
	FReply OnRestartBackendClicked();

	void RefreshBackendStatus();
	void PopulateAuditFindings(const TArray<FOmbolixAuditFinding>& Findings);
	void ExecuteAndDisplayAction(const FString& ActionJson);
	void AppendProposedActionCard(const FString& ActionJson);
	void AppendReferenceIssues(const TArray<FOmbolixRefIssue>& Issues, int32 Threshold);
	static void FocusAssetInContentBrowser(FName PackageName);
	void AppendMessage(const FString& Sender, const FString& Message);

	int32 ActiveTabIndex = 0;

	// Audit widgets
	TArray<TSharedPtr<FString>> ProfileOptions;
	TSharedPtr<FString> SelectedProfile;
	TSharedPtr<STextBlock> AuditScoreText;
	TSharedPtr<STextBlock> AuditSummaryText;
	TSharedPtr<STextBlock> AuditStatusText;
	TSharedPtr<SScrollBox> AuditReportBox;

	// Solvers & Profiler widgets
	TSharedPtr<STextBlock> SolverStatusText;
	TSharedPtr<STextBlock> ProfilerSummaryText;

	// AI & Vision widgets
	TArray<TSharedPtr<FString>> ModeOptions;
	TSharedPtr<FString> SelectedMode;
	TSharedPtr<STextBlock> BudgetStatusText;
	TSharedPtr<STextBlock> BackendHintText;
	TSharedPtr<SScrollBox> ChatHistoryBox;
	TSharedPtr<SMultiLineEditableTextBox> PromptInputBox;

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
