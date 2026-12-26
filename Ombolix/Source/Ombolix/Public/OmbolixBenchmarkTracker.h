#pragma once

#include "CoreMinimal.h"
#include "OmbolixAssetAuditor.h"

struct FOmbolixBenchmarkSnapshot
{
	int32 HealthScore = 100;
	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	int32 InfoCount = 0;
	int32 TotalFindings = 0;
	float EstimatedPotentialSavingsMB = 0.0f;
	FString Timestamp;
};

struct FOmbolixBenchmarkDelta
{
	bool bHasBaseline = false;
	FOmbolixBenchmarkSnapshot Baseline;
	FOmbolixBenchmarkSnapshot Current;
	int32 ScoreDelta = 0;
	int32 CriticalDelta = 0;
	int32 WarningDelta = 0;
	float SavedVramMB = 0.0f;
};

class FOmbolixBenchmarkTracker
{
public:
	static constexpr int32 MaxPenaltyPerCategory = 35;

	/** Deterministic diminishing-returns Project Health Score in [0..100] from raw counts. */
	static int32 CalculateHealthScore(int32 CriticalCount, int32 WarningCount);

	/** Calibrated diminishing-returns Health Score with per-category saturation (MaxPenaltyPerCategory = 35). */
	static int32 CalculateHealthScoreForFindings(const TArray<FOmbolixAuditFinding>& Findings);

	/** Builds a snapshot from audit findings. */
	static FOmbolixBenchmarkSnapshot BuildSnapshot(const TArray<FOmbolixAuditFinding>& Findings);

	/** Computes Before/After delta between two snapshots. */
	static FOmbolixBenchmarkDelta CompareSnapshots(
		const FOmbolixBenchmarkSnapshot& Baseline,
		const FOmbolixBenchmarkSnapshot& Current
	);

	/** Default baseline path: <ProjectSavedDir>/OmbolixReports/baseline.json */
	static FString GetDefaultBaselinePath();

	/** Saves a snapshot to JSON on disk. */
	static bool SaveBaseline(const FOmbolixBenchmarkSnapshot& Snapshot, const FString& FilePath = FString());

	/** Loads a baseline snapshot from JSON on disk. */
	static bool LoadBaseline(FOmbolixBenchmarkSnapshot& OutSnapshot, const FString& FilePath = FString());

	/** Evaluates current findings against saved baseline (optionally creating baseline if missing). */
	static FOmbolixBenchmarkDelta EvaluateAgainstBaseline(
		const TArray<FOmbolixAuditFinding>& Findings,
		bool bSaveBaselineIfMissing = false,
		const FString& FilePath = FString()
	);
};
