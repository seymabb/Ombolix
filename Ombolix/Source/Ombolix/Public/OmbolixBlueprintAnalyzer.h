#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "OmbolixAssetAuditor.h"

class FOmbolixBlueprintAnalyzer
{
public:
	/** Controlled synchronous Blueprint UEdGraph audit on GameThread (used by headless automation tests). */
	static TArray<FOmbolixAuditFinding> ScanProjectBlueprints(int32 MaxBlueprintsToInspect = 200);

	/** Time-sliced async Blueprint UEdGraph audit on GameThread via FTSTicker. */
	static FTSTicker::FDelegateHandle ScanProjectBlueprintsAsync(
		FOnOmbolixAssetAuditComplete OnComplete,
		int32 MaxBlueprintsToInspect = 200,
		int32 BatchSize = 8
	);

	static void CancelScan(FTSTicker::FDelegateHandle& InOutHandle);
};
