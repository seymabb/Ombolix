#pragma once

#include "CoreMinimal.h"
#include "OmbolixAssetAuditor.h"

struct FOmbolixRefChainReport
{
	FName RootPackage;
	int32 TransitiveHardRefCount = 0;
	int32 MaxDepth = 0;
	float EstimatedTotalWeightMB = 0.0f;
	TArray<FName> DeepestChain;
};

struct FOmbolixRefEdgeCutRecommendation
{
	FName RootPackage;
	FName EdgeFromPackage;
	FName EdgeToPackage;
	float ReclaimableMB = 0.0f;
	int32 ReclaimablePackageCount = 0;
	float RootTotalWeightMB = 0.0f;
};

class FOmbolixReferenceGraph
{
public:
	/** Cycle-safe BFS over IAssetRegistry hard dependencies under /Game; returns top N heaviest chains by MB weight. */
	static TArray<FOmbolixRefChainReport> AnalyzeTopHeavyChains(int32 TopN = 10, int32 MaxRootPackages = 400);

	/**
	 * Min-Cut / Edge-Removal Impact Simulator:
	 * Finds single Hard Reference edges (EdgeFrom -> EdgeTo) whose conversion to TSoftObjectPtr/TSoftClassPtr
	 * reclaims the largest exclusive dependency weight (MB), accurately accounting for alternate diamond paths.
	 */
	static TArray<FOmbolixRefEdgeCutRecommendation> AnalyzeBestEdgeCuts(int32 TopN = 10, int32 MaxRootPackages = 0);

	/** Deterministic graph-level Min-Cut solver (shared by project scan and unit tests). */
	static TArray<FOmbolixRefEdgeCutRecommendation> ComputeBestEdgeCutsForGraph(
		const TMap<FName, TArray<FName>>& Adjacency,
		const TMap<FName, int64>& DiskBytes,
		const TArray<FName>& Roots,
		int32 TopN = 10
	);

	/** Converts top heavy reference chains into standard FOmbolixAuditFinding items for UI and reports. */
	static TArray<FOmbolixAuditFinding> ConvertToAuditFindings(const TArray<FOmbolixRefChainReport>& Reports);

	/** Formats the chain reports as compact JSON for Gemini [UE_CONTEXT]. */
	static FString FormatGraphSummaryJson(const TArray<FOmbolixRefChainReport>& Reports);

	/** Formats a chain array into readable "A -> B -> C" string. */
	static FString FormatChainPath(const TArray<FName>& Chain);
};
