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
