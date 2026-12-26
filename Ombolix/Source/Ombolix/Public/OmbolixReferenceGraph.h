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

class FOmbolixReferenceGraph
{
public:
	/** Cycle-safe BFS over IAssetRegistry hard dependencies under /Game; returns top N heaviest chains by MB weight. */
	static TArray<FOmbolixRefChainReport> AnalyzeTopHeavyChains(int32 TopN = 10, int32 MaxRootPackages = 400);

	/** Converts top heavy reference chains into standard FOmbolixAuditFinding items for UI and reports. */
	static TArray<FOmbolixAuditFinding> ConvertToAuditFindings(const TArray<FOmbolixRefChainReport>& Reports);

	/** Formats the chain reports as compact JSON for Gemini [UE_CONTEXT]. */
	static FString FormatGraphSummaryJson(const TArray<FOmbolixRefChainReport>& Reports);

	/** Formats a chain array into readable "A -> B -> C" string. */
	static FString FormatChainPath(const TArray<FName>& Chain);
};
