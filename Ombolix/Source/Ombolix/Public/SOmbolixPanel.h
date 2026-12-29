#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "OmbolixAssetAuditor.h"
#include "OmbolixReferenceGraph.h"
#include "OmbolixRuntimeProfiler.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

struct FOmbolixRefIssue;
class ITableRow;
class STableViewBase;
class SScrollBox;
class SMultiLineEditableTextBox;
class SProgressBar;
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
	void InitThemeBrushes();

	TSharedRef<SWidget> BuildAuditTab();
	TSharedRef<SWidget> BuildSolversAndMinCutTab();
	TSharedRef<SWidget> BuildLiveProfilerTab();
	TSharedRef<SWidget> BuildAiAndVisionTab();

	// Tab 0: Audit (100% Offline, Zero-Cap Full Scan)
	FReply OnRunPerformanceAuditClicked();
	FReply OnExportAuditReportClicked();
	void OnProfileSelected(TSharedPtr<FString> NewProfile);
	void OnSearchTextChanged(const FText& NewText);
	void SetCategoryFilter(const FString& NewFilter);
	void RebuildFilteredFindings();
	TSharedRef<ITableRow> OnGenerateFindingRow(TSharedPtr<FOmbolixAuditFinding> Item, const TSharedRef<STableViewBase>& OwnerTable);

	// Tab 1: Dry-Run Diff, Zero-Cap Solvers & Min-Cut Impact Simulator (100% Offline)
	FReply OnDryRunPreviewClicked();
	FReply OnFixNoMipmapsClicked();
	FReply OnBatchOptimizeOversizedClicked();
	FReply OnFixOverlappingLightsClicked();
	FReply OnFixComplexCollisionsClicked();
	FReply OnFixStaticMeshTicksClicked();
	FReply OnRunMinCutAnalysisClicked();
	void PopulateMinCutRecommendations(const TArray<FOmbolixRefEdgeCutRecommendation>& Cuts);

	// Tab 2: 60-Frame Live Before/After GPU Profiler (100% Offline)
	FReply OnMeasureInstantFrameClicked();
	FReply OnCaptureBeforeProfileClicked();
	FReply OnCaptureAfterProfileClicked();
	void StartMultiFrameCapture(bool bIsBefore);
	void UpdateProfilerComparisonUI();

	// Tab 3: AI & Vision (Optional Localhost Backend)
	FReply OnSendClicked();
	FReply OnAnalyzeViewportClicked();
	FReply OnGetSceneSummaryClicked();
	FReply OnScanReferencesClicked();
	FReply OnRestartBackendClicked();

	void RefreshBackendStatus();
	void PopulateAuditFindings(const TArray<FOmbolixAuditFinding>& Findings, const TArray<FOmbolixRefEdgeCutRecommendation>& MinCuts);
	void ExecuteAndDisplayAction(const FString& ActionJson);
	void AppendProposedActionCard(const FString& ActionJson);
	void AppendReferenceIssues(const TArray<FOmbolixRefIssue>& Issues, int32 Threshold);
	static void FocusAssetInContentBrowser(FName PackageName);
	void AppendMessage(const FString& Sender, const FString& Message);

	int32 ActiveTabIndex = 0;

	// Procedural Obsidian/Cyan Studio Theme Brushes (owned safely for widget lifetime)
	TUniquePtr<FSlateBrush> BgCanvasBrush;
	TUniquePtr<FSlateBrush> HeaderBarBrush;
	TUniquePtr<FSlateBrush> CardBrush;
	TUniquePtr<FSlateBrush> SubCardBrush;
	TUniquePtr<FSlateBrush> RowEvenBrush;
	TUniquePtr<FSlateBrush> RowOddBrush;
	TUniquePtr<FSlateBrush> PillCritBrush;
	TUniquePtr<FSlateBrush> PillWarnBrush;
	TUniquePtr<FSlateBrush> PillInfoBrush;
	TUniquePtr<FSlateBrush> PillOkBrush;
	TUniquePtr<FSlateBrush> PillAccentBrush;
	TUniquePtr<FSlateBrush> WarningBannerBrush;

	// Audit widgets & state
	TArray<TSharedPtr<FString>> ProfileOptions;
	TSharedPtr<FString> SelectedProfile;
	TSharedPtr<STextBlock> AuditScoreText;
	TSharedPtr<STextBlock> AuditCountsText;
	TSharedPtr<STextBlock> AuditVramText;
	TSharedPtr<STextBlock> AuditMinCutKpiText;
	TSharedPtr<STextBlock> AuditStatusText;
	TSharedPtr<STextBlock> FilteredCountText;
	TSharedPtr<SProgressBar> AuditProgressBar;
	TSharedPtr<SListView<TSharedPtr<FOmbolixAuditFinding>>> FindingsListView;
	TArray<TSharedPtr<FOmbolixAuditFinding>> FilteredFindings;
	FString ActiveCategoryFilter = TEXT("ALL");
	FString SearchQuery;
	float AuditProgress01 = 0.0f;

	// Solvers, Dry-Run & Min-Cut widgets
	TSharedPtr<STextBlock> DryRunPreviewText;
	TSharedPtr<STextBlock> SolverStatusText;
	TSharedPtr<SScrollBox> MinCutResultsBox;

	// Live 60-frame Profiler widgets & state
	TSharedPtr<STextBlock> ProfilerInstantText;
	TSharedPtr<STextBlock> ProfilerBeforeText;
	TSharedPtr<STextBlock> ProfilerAfterText;
	TSharedPtr<STextBlock> ProfilerDeltaText;
	TSharedPtr<SProgressBar> ProfilerProgressBar;
	FOmbolixProfileSummary BeforeProfile;
	FOmbolixProfileSummary AfterProfile;
	bool bHasBeforeProfile = false;
	bool bHasAfterProfile = false;
	bool bIsProfiling = false;
	float ProfilerProgress01 = 0.0f;

	// AI & Vision widgets
	TArray<TSharedPtr<FString>> ModeOptions;
	TSharedPtr<FString> SelectedMode;
	TSharedPtr<STextBlock> BudgetStatusText;
	TSharedPtr<STextBlock> BackendHintText;
	TSharedPtr<SScrollBox> ChatHistoryBox;
	TSharedPtr<SMultiLineEditableTextBox> PromptInputBox;

	FString LastProjectContext;
	TArray<FOmbolixAuditFinding> LastAuditFindings;
	TArray<FOmbolixRefEdgeCutRecommendation> LastMinCuts;
	FTSTicker::FDelegateHandle ActiveScanHandle;
	FTSTicker::FDelegateHandle AssetAuditHandle;
	FTSTicker::FDelegateHandle BlueprintAuditHandle;
	FTSTicker::FDelegateHandle ProfilerCaptureHandle;
	FTSTicker::FDelegateHandle HealthTickerHandle;
	bool bIsScanning = false;
	bool bIsAuditing = false;
	bool bBackendOnline = false;
};
