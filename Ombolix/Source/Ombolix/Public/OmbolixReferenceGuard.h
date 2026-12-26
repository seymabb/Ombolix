#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"

struct FOmbolixRefIssue
{
	FName AssetPackage;
	int32 HardDependencyCount = 0;
	TArray<FName> SampleDependencies;
};

DECLARE_DELEGATE_OneParam(FOnOmbolixRefScanComplete, const TArray<FOmbolixRefIssue>& /*Issues*/);
DECLARE_DELEGATE_OneParam(FOnOmbolixRefScanFailed, const FString& /*Reason*/);

class FOmbolixReferenceGuard
{
public:
	/** Time-sliced async scan on GameThread via FTSTicker (safe for IAssetRegistry). Uses UOmbolixSettings threshold when Threshold <= 0. */
	static FTSTicker::FDelegateHandle ScanHardReferencesAsync(
		int32 Threshold,
		FOnOmbolixRefScanComplete OnComplete,
		FOnOmbolixRefScanFailed OnFailed = FOnOmbolixRefScanFailed(),
		int32 BatchSize = 64
	);

	/** Cancels an in-flight time-sliced scan ticker handle if valid. */
	static void CancelScan(FTSTicker::FDelegateHandle& InOutHandle);

	/** Formats scan results into a readable report for the Slate UI and AI context. Uses UOmbolixSettings threshold when Threshold <= 0. */
	static FString FormatReport(const TArray<FOmbolixRefIssue>& Issues, int32 Threshold = -1);
};
