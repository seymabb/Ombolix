#include "OmbolixReferenceGraph.h"
#include "Ombolix.h"
#include "OmbolixRulesConfig.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	int64 GetCachedPackageDiskBytes(FName PackageName, TMap<FName, int64>& Cache)
	{
		if (const int64* Found = Cache.Find(PackageName))
		{
			return *Found;
		}

		int64 SizeBytes = 0;
		const FString PkgStr = PackageName.ToString();
		FString Filename;
		if (FPackageName::TryConvertLongPackageNameToFilename(PkgStr, Filename, FPackageName::GetAssetPackageExtension()))
		{
			const int64 AssetSize = IFileManager::Get().FileSize(*Filename);
			if (AssetSize > 0)
			{
				SizeBytes = AssetSize;
			}
		}

		if (SizeBytes == 0 && FPackageName::TryConvertLongPackageNameToFilename(PkgStr, Filename, FPackageName::GetMapPackageExtension()))
		{
			const int64 MapSize = IFileManager::Get().FileSize(*Filename);
			if (MapSize > 0)
			{
				SizeBytes = MapSize;
			}
		}

		Cache.Add(PackageName, SizeBytes);
		return SizeBytes;
	}

	const TArray<FName>& GetCachedGameHardDeps(
		FName PackageName,
		IAssetRegistry& AssetRegistry,
		TMap<FName, TArray<FName>>& DepCache)
	{
		if (const TArray<FName>* Found = DepCache.Find(PackageName))
		{
			return *Found;
		}

		TArray<FName> RawDeps;
		AssetRegistry.GetDependencies(
			PackageName,
			RawDeps,
			UE::AssetRegistry::EDependencyCategory::Package,
			UE::AssetRegistry::EDependencyQuery::Hard
		);

		TArray<FName> GameDeps;
		for (const FName& Dep : RawDeps)
		{
			if (Dep != PackageName && Dep.ToString().StartsWith(TEXT("/Game/")))
			{
				GameDeps.Add(Dep);
			}
		}

		return DepCache.Add(PackageName, MoveTemp(GameDeps));
	}
}

TArray<FOmbolixRefChainReport> FOmbolixReferenceGraph::AnalyzeTopHeavyChains(int32 TopN, int32 MaxRootPackages)
{
	TArray<FOmbolixRefChainReport> Reports;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Error, TEXT("AnalyzeTopHeavyChains must run on the GameThread."));
		return Reports;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("ReferenceGraph: AssetRegistry is still loading assets."));
		return Reports;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<FName> UniqueRoots;
	TSet<FName> SeenRoots;
	const int32 RootLimit = (MaxRootPackages > 0) ? MaxRootPackages : Assets.Num();

	for (const FAssetData& Asset : Assets)
	{
		if (!SeenRoots.Contains(Asset.PackageName))
		{
			SeenRoots.Add(Asset.PackageName);
			UniqueRoots.Add(Asset.PackageName);
			if (UniqueRoots.Num() >= RootLimit)
			{
				break;
			}
		}
	}

	TMap<FName, int64> DiskSizeCache;
	TMap<FName, TArray<FName>> DepCache;
	Reports.Reserve(UniqueRoots.Num());

	for (const FName& RootPkg : UniqueRoots)
	{
		TSet<FName> Visited;
		TMap<FName, FName> ParentMap;
		TArray<TPair<FName, int32>> Queue;

		Visited.Add(RootPkg);
		Queue.Emplace(RootPkg, 0);

		int32 Head = 0;
		int32 DeepestDepth = 0;
		FName DeepestNode = RootPkg;
		int64 TotalBytes = GetCachedPackageDiskBytes(RootPkg, DiskSizeCache);

		while (Head < Queue.Num())
		{
			const FName Current = Queue[Head].Key;
			const int32 Depth = Queue[Head].Value;
			++Head;

			if (Depth > DeepestDepth)
			{
				DeepestDepth = Depth;
				DeepestNode = Current;
			}

			const TArray<FName>& Deps = GetCachedGameHardDeps(Current, AssetRegistry, DepCache);
			for (const FName& NextPkg : Deps)
			{
				if (!Visited.Contains(NextPkg))
				{
					Visited.Add(NextPkg);
					ParentMap.Add(NextPkg, Current);
					Queue.Emplace(NextPkg, Depth + 1);
					TotalBytes += GetCachedPackageDiskBytes(NextPkg, DiskSizeCache);
				}
			}
		}

		const int32 TransitiveCount = FMath::Max(0, Visited.Num() - 1);
		if (TransitiveCount == 0 && TotalBytes <= 0)
		{
			continue;
		}

		TArray<FName> Chain;
		FName Cursor = DeepestNode;
		int32 SafetySteps = 0;
		while (!Cursor.IsNone() && SafetySteps < 64)
		{
			Chain.Add(Cursor);
			if (Cursor == RootPkg)
			{
				break;
			}
			const FName* ParentPtr = ParentMap.Find(Cursor);
			if (!ParentPtr)
			{
				break;
			}
			Cursor = *ParentPtr;
			++SafetySteps;
		}
		Algo::Reverse(Chain);

		FOmbolixRefChainReport Rep;
		Rep.RootPackage = RootPkg;
		Rep.TransitiveHardRefCount = TransitiveCount;
		Rep.MaxDepth = DeepestDepth;
		Rep.EstimatedTotalWeightMB = static_cast<float>(static_cast<double>(TotalBytes) / (1024.0 * 1024.0));
		Rep.DeepestChain = MoveTemp(Chain);
		Reports.Add(MoveTemp(Rep));
	}

	Reports.Sort([](const FOmbolixRefChainReport& A, const FOmbolixRefChainReport& B)
	{
		if (!FMath::IsNearlyEqual(A.EstimatedTotalWeightMB, B.EstimatedTotalWeightMB, 0.01f))
		{
			return A.EstimatedTotalWeightMB > B.EstimatedTotalWeightMB;
		}
		return A.TransitiveHardRefCount > B.TransitiveHardRefCount;
	});

	if (TopN > 0 && Reports.Num() > TopN)
	{
		Reports.SetNum(TopN);
	}

	UE_LOG(LogOmbolix, Log, TEXT("ReferenceGraph analyzed %d root packages -> returning top %d heavy chains."),
		UniqueRoots.Num(), Reports.Num());
	return Reports;
}

TArray<FOmbolixRefEdgeCutRecommendation> FOmbolixReferenceGraph::ComputeBestEdgeCutsForGraph(
	const TMap<FName, TArray<FName>>& Adjacency,
	const TMap<FName, int64>& DiskBytes,
	const TArray<FName>& Roots,
	int32 TopN)
{
	auto GetSize = [&DiskBytes](FName Pkg) -> int64
	{
		if (const int64* Found = DiskBytes.Find(Pkg))
		{
			return FMath::Max<int64>(0, *Found);
		}
		return 0;
	};

	struct FRootReach
	{
		FName Root;
		int64 TotalBytes = 0;
		int32 ReachCount = 0;
		TArray<TPair<FName, FName>> TreeEdges;
	};

	TArray<FRootReach> RootReaches;
	RootReaches.Reserve(Roots.Num());

	for (const FName& Root : Roots)
	{
		TSet<FName> Visited;
		TArray<FName> Queue;
		Visited.Add(Root);
		Queue.Add(Root);

		FRootReach Info;
		Info.Root = Root;
		Info.TotalBytes = GetSize(Root);

		int32 Head = 0;
		while (Head < Queue.Num())
		{
			const FName Curr = Queue[Head++];
			if (const TArray<FName>* Deps = Adjacency.Find(Curr))
			{
				for (const FName& Next : *Deps)
				{
					if (Next != Curr && !Visited.Contains(Next))
					{
						Visited.Add(Next);
						Queue.Add(Next);
						Info.TotalBytes += GetSize(Next);
						Info.TreeEdges.Emplace(Curr, Next);
					}
				}
			}
		}

		Info.ReachCount = Visited.Num();
		if (Info.TreeEdges.Num() > 0 && Info.TotalBytes > 0)
		{
			RootReaches.Add(MoveTemp(Info));
		}
	}

	// Focus Min-Cut evaluation on top 25 heaviest roots for sub-second speed on AAA projects
	RootReaches.Sort([](const FRootReach& A, const FRootReach& B)
	{
		return A.TotalBytes > B.TotalBytes;
	});
	const int32 MaxRootsToEvaluate = FMath::Min(25, RootReaches.Num());

	TMap<FString, FOmbolixRefEdgeCutRecommendation> BestByEdgeKey;

	for (int32 r = 0; r < MaxRootsToEvaluate; ++r)
	{
		const FRootReach& RootInfo = RootReaches[r];
		FOmbolixRefEdgeCutRecommendation BestForRoot;
		int64 BestReclaimedBytes = 0;

		// Only spanning-tree edges can disconnect any node from Root (non-tree edges leave spanning tree intact).
		for (const TPair<FName, FName>& Edge : RootInfo.TreeEdges)
		{
			const FName SkipFrom = Edge.Key;
			const FName SkipTo = Edge.Value;

			TSet<FName> CutVisited;
			TArray<FName> CutQueue;
			CutVisited.Add(RootInfo.Root);
			CutQueue.Add(RootInfo.Root);
			int64 CutBytes = GetSize(RootInfo.Root);

			int32 Head = 0;
			while (Head < CutQueue.Num())
			{
				const FName Curr = CutQueue[Head++];
				if (const TArray<FName>* Deps = Adjacency.Find(Curr))
				{
					for (const FName& Next : *Deps)
					{
						if (Curr == SkipFrom && Next == SkipTo)
						{
							continue;
						}
						if (Next != Curr && !CutVisited.Contains(Next))
						{
							CutVisited.Add(Next);
							CutQueue.Add(Next);
							CutBytes += GetSize(Next);
						}
					}
				}
			}

			const int64 ReclaimedBytes = FMath::Max<int64>(0, RootInfo.TotalBytes - CutBytes);
			if (ReclaimedBytes > BestReclaimedBytes)
			{
				BestReclaimedBytes = ReclaimedBytes;
				BestForRoot.RootPackage = RootInfo.Root;
				BestForRoot.EdgeFromPackage = SkipFrom;
				BestForRoot.EdgeToPackage = SkipTo;
				BestForRoot.ReclaimableMB = static_cast<float>(static_cast<double>(ReclaimedBytes) / (1024.0 * 1024.0));
				BestForRoot.ReclaimablePackageCount = FMath::Max(0, RootInfo.ReachCount - CutVisited.Num());
				BestForRoot.RootTotalWeightMB = static_cast<float>(static_cast<double>(RootInfo.TotalBytes) / (1024.0 * 1024.0));
			}
		}

		if (BestReclaimedBytes > 0)
		{
			const FString EdgeKey = BestForRoot.EdgeFromPackage.ToString() + TEXT("->") + BestForRoot.EdgeToPackage.ToString();
			FOmbolixRefEdgeCutRecommendation* Existing = BestByEdgeKey.Find(EdgeKey);
			if (!Existing || BestForRoot.ReclaimableMB > Existing->ReclaimableMB)
			{
				BestByEdgeKey.Add(EdgeKey, BestForRoot);
			}
		}
	}

	TArray<FOmbolixRefEdgeCutRecommendation> Results;
	Results.Reserve(BestByEdgeKey.Num());
	for (const TPair<FString, FOmbolixRefEdgeCutRecommendation>& Pair : BestByEdgeKey)
	{
		Results.Add(Pair.Value);
	}

	Results.Sort([](const FOmbolixRefEdgeCutRecommendation& A, const FOmbolixRefEdgeCutRecommendation& B)
	{
		if (!FMath::IsNearlyEqual(A.ReclaimableMB, B.ReclaimableMB, 0.01f))
		{
			return A.ReclaimableMB > B.ReclaimableMB;
		}
		return A.ReclaimablePackageCount > B.ReclaimablePackageCount;
	});

	if (TopN > 0 && Results.Num() > TopN)
	{
		Results.SetNum(TopN);
	}

	return Results;
}

TArray<FOmbolixRefEdgeCutRecommendation> FOmbolixReferenceGraph::AnalyzeBestEdgeCuts(int32 TopN, int32 MaxRootPackages)
{
	TArray<FOmbolixRefEdgeCutRecommendation> Results;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Error, TEXT("AnalyzeBestEdgeCuts must run on the GameThread."));
		return Results;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("ReferenceGraph::AnalyzeBestEdgeCuts: AssetRegistry is still loading."));
		return Results;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<FName> UniqueRoots;
	TSet<FName> SeenRoots;
	const int32 RootLimit = (MaxRootPackages > 0) ? MaxRootPackages : Assets.Num();
	for (const FAssetData& Asset : Assets)
	{
		if (!SeenRoots.Contains(Asset.PackageName))
		{
			SeenRoots.Add(Asset.PackageName);
			UniqueRoots.Add(Asset.PackageName);
			if (UniqueRoots.Num() >= RootLimit)
			{
				break;
			}
		}
	}

	TMap<FName, int64> DiskSizeCache;
	TMap<FName, TArray<FName>> DepCache;
	TSet<FName> Populated;
	TArray<FName> WorkQueue;
	WorkQueue.Reserve(UniqueRoots.Num());
	for (const FName& Pkg : UniqueRoots)
	{
		if (!Populated.Contains(Pkg))
		{
			Populated.Add(Pkg);
			WorkQueue.Add(Pkg);
		}
	}

	int32 WorkHead = 0;
	while (WorkHead < WorkQueue.Num())
	{
		const FName CurrPkg = WorkQueue[WorkHead++];
		GetCachedPackageDiskBytes(CurrPkg, DiskSizeCache);
		const TArray<FName> DepsCopy = GetCachedGameHardDeps(CurrPkg, AssetRegistry, DepCache);
		for (const FName& Dep : DepsCopy)
		{
			if (!Populated.Contains(Dep))
			{
				Populated.Add(Dep);
				WorkQueue.Add(Dep);
			}
		}
	}

	Results = ComputeBestEdgeCutsForGraph(DepCache, DiskSizeCache, UniqueRoots, TopN);
	UE_LOG(LogOmbolix, Log, TEXT("ReferenceGraph Min-Cut analyzed %d roots -> %d high-impact edge recommendations."),
		UniqueRoots.Num(), Results.Num());
	return Results;
}

FString FOmbolixReferenceGraph::FormatChainPath(const TArray<FName>& Chain)
{
	TArray<FString> ShortNames;
	ShortNames.Reserve(Chain.Num());
	for (const FName& Pkg : Chain)
	{
		ShortNames.Add(FPackageName::GetShortName(Pkg.ToString()));
	}
	return FString::Join(ShortNames, TEXT(" -> "));
}

TArray<FOmbolixAuditFinding> FOmbolixReferenceGraph::ConvertToAuditFindings(const TArray<FOmbolixRefChainReport>& Reports)
{
	TArray<FOmbolixAuditFinding> Findings;
	Findings.Reserve(Reports.Num());

	for (const FOmbolixRefChainReport& Rep : Reports)
	{
		if (Rep.TransitiveHardRefCount < 5 && Rep.EstimatedTotalWeightMB < 5.0f)
		{
			continue;
		}

		const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
		FOmbolixAuditFinding F;
		if (Rep.EstimatedTotalWeightMB >= Rules.RefChainCriticalMB || Rep.TransitiveHardRefCount >= 150)
		{
			F.Severity = EOmbolixAuditSeverity::Critical;
		}
		else if (Rep.EstimatedTotalWeightMB >= Rules.RefChainWarningMB || Rep.TransitiveHardRefCount >= 80)
		{
			F.Severity = EOmbolixAuditSeverity::Warning;
		}
		else
		{
			F.Severity = EOmbolixAuditSeverity::Info;
		}

		F.Category = TEXT("Reference Graph");
		F.AssetPath = Rep.RootPackage.ToString();
		F.PackageName = Rep.RootPackage;
		F.Summary = FString::Printf(
			TEXT("%s: %d zincirleme HardRef, ~%.2f MB toplam agirlik (Derinlik %d: %s)"),
			*FPackageName::GetShortName(Rep.RootPackage.ToString()),
			Rep.TransitiveHardRefCount,
			Rep.EstimatedTotalWeightMB,
			Rep.MaxDepth,
			*FormatChainPath(Rep.DeepestChain));
		F.RecommendedFix = TEXT("Agir zincirdeki ara Blueprint/asset referanslarini TSoftObjectPtr / Interface ile ayir.");
		Findings.Add(MoveTemp(F));
	}

	return Findings;
}

FString FOmbolixReferenceGraph::FormatGraphSummaryJson(const TArray<FOmbolixRefChainReport>& Reports)
{
	TArray<TSharedPtr<FJsonValue>> Arr;
	for (const FOmbolixRefChainReport& Rep : Reports)
	{
		TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("root_package"), Rep.RootPackage.ToString());
		Item->SetNumberField(TEXT("transitive_hard_refs"), Rep.TransitiveHardRefCount);
		Item->SetNumberField(TEXT("max_depth"), Rep.MaxDepth);
		Item->SetNumberField(TEXT("estimated_weight_mb"), Rep.EstimatedTotalWeightMB);
		Item->SetStringField(TEXT("deepest_chain"), FormatChainPath(Rep.DeepestChain));
		Arr.Add(MakeShared<FJsonValueObject>(Item));
	}

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("top_chains_count"), Reports.Num());
	Root->SetArrayField(TEXT("heaviest_chains"), Arr);

	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	FJsonSerializer::Serialize(Root, Writer);
	return Output;
}
