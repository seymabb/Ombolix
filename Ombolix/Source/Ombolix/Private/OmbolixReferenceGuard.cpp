#include "OmbolixReferenceGuard.h"
#include "Ombolix.h"
#include "OmbolixSettings.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"

namespace
{
	struct FOmbolixRefScanState
	{
		TArray<FName> PackagesToScan;
		int32 CurrentIndex = 0;
		TArray<FOmbolixRefIssue> Results;
	};
}

FTSTicker::FDelegateHandle FOmbolixReferenceGuard::ScanHardReferencesAsync(
	int32 Threshold,
	FOnOmbolixRefScanComplete OnComplete,
	FOnOmbolixRefScanFailed OnFailed,
	int32 BatchSize)
{
	check(IsInGameThread());

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const int32 EffectiveThreshold = (Threshold > 0) ? Threshold : FMath::Max(1, Settings ? Settings->HardReferenceThreshold : 15);

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	if (AssetRegistry.IsLoadingAssets())
	{
		const FString Reason = TEXT("[Hard Reference Bekcisi] AssetRegistry hala yukleniyor. Indeksleme tamamlaninca tekrar deneyin.");
		UE_LOG(LogOmbolix, Warning, TEXT("%s"), *Reason);
		OnFailed.ExecuteIfBound(Reason);
		return FTSTicker::FDelegateHandle();
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TSharedRef<FOmbolixRefScanState> State = MakeShared<FOmbolixRefScanState>();
	TSet<FName> VisitedPackages;
	VisitedPackages.Reserve(Assets.Num());
	State->PackagesToScan.Reserve(Assets.Num());

	for (const FAssetData& Asset : Assets)
	{
		if (!VisitedPackages.Contains(Asset.PackageName))
		{
			VisitedPackages.Add(Asset.PackageName);
			State->PackagesToScan.Add(Asset.PackageName);
		}
	}

	const int32 SafeBatchSize = FMath::Max(1, BatchSize);
	UE_LOG(LogOmbolix, Log, TEXT("Starting time-sliced Hard Reference scan for %d unique /Game packages (Threshold=%d, BatchSize=%d)."),
		State->PackagesToScan.Num(), EffectiveThreshold, SafeBatchSize);

	return FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateLambda([State, EffectiveThreshold, SafeBatchSize, OnComplete](float DeltaTime) -> bool
		{
			FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
			IAssetRegistry& Registry = Module.Get();

			const int32 TotalPackages = State->PackagesToScan.Num();
			const int32 EndIndex = FMath::Min(State->CurrentIndex + SafeBatchSize, TotalPackages);

			for (; State->CurrentIndex < EndIndex; ++State->CurrentIndex)
			{
				const FName PackageName = State->PackagesToScan[State->CurrentIndex];

				TArray<FName> HardDeps;
				Registry.GetDependencies(
					PackageName,
					HardDeps,
					UE::AssetRegistry::EDependencyCategory::Package,
					UE::AssetRegistry::EDependencyQuery::Hard
				);

				TArray<FName> GameHardDeps;
				for (const FName& Dep : HardDeps)
				{
					if (Dep.ToString().StartsWith(TEXT("/Game/")))
					{
						GameHardDeps.Add(Dep);
					}
				}

				if (GameHardDeps.Num() >= EffectiveThreshold)
				{
					FOmbolixRefIssue Issue;
					Issue.AssetPackage = PackageName;
					Issue.HardDependencyCount = GameHardDeps.Num();
					for (int32 i = 0; i < FMath::Min(5, GameHardDeps.Num()); ++i)
					{
						Issue.SampleDependencies.Add(GameHardDeps[i]);
					}
					State->Results.Add(MoveTemp(Issue));
				}
			}

			if (State->CurrentIndex < TotalPackages)
			{
				return true;
			}

			State->Results.Sort([](const FOmbolixRefIssue& A, const FOmbolixRefIssue& B)
			{
				return A.HardDependencyCount > B.HardDependencyCount;
			});

			UE_LOG(LogOmbolix, Log, TEXT("Completed Hard Reference scan: %d high-dependency assets found."), State->Results.Num());
			OnComplete.ExecuteIfBound(State->Results);
			return false;
		}),
		0.0f
	);
}

void FOmbolixReferenceGuard::CancelScan(FTSTicker::FDelegateHandle& InOutHandle)
{
	if (InOutHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(InOutHandle);
		InOutHandle.Reset();
	}
}

FString FOmbolixReferenceGuard::FormatReport(const TArray<FOmbolixRefIssue>& Issues, int32 Threshold)
{
	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const int32 EffectiveThreshold = (Threshold > 0) ? Threshold : FMath::Max(1, Settings ? Settings->HardReferenceThreshold : 15);

	if (Issues.Num() == 0)
	{
		return FString::Printf(TEXT("[Hard Reference Bekcisi] Temiz! /Game altinda %d veya daha fazla agir bagimliligi olan asset bulunamadi."), EffectiveThreshold);
	}

	FString Report = FString::Printf(TEXT("[Hard Reference Bekcisi] %d adet yuksek bellek riskli asset bulundu (Esik: %d+):\n"), Issues.Num(), EffectiveThreshold);
	const int32 MaxShow = FMath::Min(10, Issues.Num());
	for (int32 i = 0; i < MaxShow; ++i)
	{
		const FOmbolixRefIssue& Item = Issues[i];
		Report += FString::Printf(TEXT("%d) %s -> %d Hard Reference\n"), i + 1, *Item.AssetPackage.ToString(), Item.HardDependencyCount);
	}
	return Report;
}
