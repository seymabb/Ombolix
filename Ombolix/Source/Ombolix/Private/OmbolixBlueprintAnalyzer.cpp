#include "OmbolixBlueprintAnalyzer.h"
#include "Ombolix.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "K2Node_CallFunction.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"

namespace
{
	void TraverseTickExecutionChain(
		const UEdGraphNode* TickEventNode,
		const FString& GraphName,
		const FString& AssetName,
		const FString& AssetPath,
		FName PackageName,
		TArray<FOmbolixAuditFinding>& OutFindings)
	{
		TSet<const UEdGraphNode*> Visited;
		TArray<const UEdGraphNode*> Queue;
		Queue.Add(TickEventNode);
		Visited.Add(TickEventNode);

		int32 TickCasts = 0;
		int32 TickGetAllActors = 0;

		while (Queue.Num() > 0)
		{
			const UEdGraphNode* Current = Queue.Pop(EAllowShrinking::No);
			if (!Current)
			{
				continue;
			}

			if (Current != TickEventNode)
			{
				if (const UK2Node_DynamicCast* CastNode = Cast<UK2Node_DynamicCast>(Current))
				{
					++TickCasts;
					const FString TargetClass = CastNode->TargetType ? CastNode->TargetType->GetName() : TEXT("Unknown");
					FOmbolixAuditFinding F;
					F.Severity = EOmbolixAuditSeverity::Critical;
					F.Category = TEXT("Blueprint Tick Cast");
					F.AssetPath = AssetPath;
					F.PackageName = PackageName;
					F.Summary = FString::Printf(
						TEXT("%s [%s]: Event Tick zincirinde 'Cast To %s' dugumu tespit edildi."),
						*AssetName, *GraphName, *TargetClass);
					F.RecommendedFix = TEXT("Referansi BeginPlay'de onbellege al veya Blueprint Interface kullan.");
					OutFindings.Add(MoveTemp(F));
				}
				else if (const UK2Node_CallFunction* CallNode = Cast<UK2Node_CallFunction>(Current))
				{
					const FName FuncName = CallNode->FunctionReference.GetMemberName();
					if (FuncName == FName(TEXT("GetAllActorsOfClass")) || FuncName == FName(TEXT("GetAllActorsWithTag")))
					{
						++TickGetAllActors;
						FOmbolixAuditFinding F;
						F.Severity = EOmbolixAuditSeverity::Critical;
						F.Category = TEXT("Blueprint Tick Query");
						F.AssetPath = AssetPath;
						F.PackageName = PackageName;
						F.Summary = FString::Printf(
							TEXT("%s [%s]: Event Tick zincirinde '%s' cagrisi tespit edildi (O(N) her kare)."),
							*AssetName, *GraphName, *FuncName.ToString());
						F.RecommendedFix = TEXT("Aktor listesini BeginPlay/event-driven veya Subsystem uzerinde onbellege al.");
						OutFindings.Add(MoveTemp(F));
					}
				}
			}

			for (const UEdGraphPin* Pin : Current->Pins)
			{
				if (!Pin || Pin->Direction != EGPD_Output || Pin->PinType.PinCategory != UEdGraphSchema_K2::PC_Exec)
				{
					continue;
				}
				for (const UEdGraphPin* LinkedPin : Pin->LinkedTo)
				{
					if (!LinkedPin)
					{
						continue;
					}
					const UEdGraphNode* NextNode = LinkedPin->GetOwningNode();
					if (NextNode && !Visited.Contains(NextNode))
					{
						Visited.Add(NextNode);
						Queue.Add(NextNode);
					}
				}
			}
		}

		(void)TickCasts;
		(void)TickGetAllActors;
	}

	void InspectSingleBlueprint(const FAssetData& AssetData, TArray<FOmbolixAuditFinding>& OutFindings)
	{
		UBlueprint* BP = Cast<UBlueprint>(AssetData.GetAsset());
		FOmbolixBlueprintAnalyzer::AuditBlueprintObject(BP, OutFindings, AssetData.GetObjectPathString(), AssetData.PackageName);
	}

	TArray<FAssetData> CollectBlueprintAssets(int32 MaxBlueprintsToInspect)
	{
		TArray<FAssetData> Result;
		FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

		if (AssetRegistry.IsLoadingAssets())
		{
			UE_LOG(LogOmbolix, Warning, TEXT("BlueprintAnalyzer: AssetRegistry is still loading assets."));
			return Result;
		}

		FARFilter Filter;
		Filter.PackagePaths.Add(FName("/Game"));
		Filter.bRecursivePaths = true;
		Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());

		TArray<FAssetData> AllBPs;
		AssetRegistry.GetAssets(Filter, AllBPs);

		const int32 Limit = (MaxBlueprintsToInspect > 0) ? FMath::Min(AllBPs.Num(), MaxBlueprintsToInspect) : AllBPs.Num();
		Result.Reserve(Limit);
		for (int32 i = 0; i < Limit; ++i)
		{
			Result.Add(AllBPs[i]);
		}
		return Result;
	}

	struct FBlueprintAuditState
	{
		TArray<FAssetData> BlueprintsToScan;
		int32 CurrentIndex = 0;
		TArray<FOmbolixAuditFinding> Findings;
	};
}

void FOmbolixBlueprintAnalyzer::AuditBlueprintObject(UBlueprint* BP, TArray<FOmbolixAuditFinding>& OutFindings, const FString& ObjectPathOverride, FName PackageNameOverride)
{
	if (!IsValid(BP))
	{
		return;
	}

	const FString ObjPath = ObjectPathOverride.IsEmpty() ? BP->GetPathName() : ObjectPathOverride;
	const FName PkgName = PackageNameOverride.IsNone() ? BP->GetOutermost()->GetFName() : PackageNameOverride;
	const FString AssetName = BP->GetName();

	TArray<UEdGraph*> AllGraphs;
	AllGraphs.Append(BP->UbergraphPages);
	AllGraphs.Append(BP->FunctionGraphs);

	int32 TotalNodes = 0;
	int32 TotalDynamicCasts = 0;

	for (UEdGraph* Graph : AllGraphs)
	{
		if (!IsValid(Graph))
		{
			continue;
		}

		const FString GraphName = Graph->GetName();
		TotalNodes += Graph->Nodes.Num();

		for (const UEdGraphNode* Node : Graph->Nodes)
		{
			if (!IsValid(Node))
			{
				continue;
			}

			if (Cast<UK2Node_DynamicCast>(Node) != nullptr)
			{
				++TotalDynamicCasts;
			}

			if (const UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node))
			{
				const FName EventName = EventNode->EventReference.GetMemberName();
				if (EventName == FName(TEXT("ReceiveTick")))
				{
					TraverseTickExecutionChain(EventNode, GraphName, AssetName, ObjPath, PkgName, OutFindings);
				}
			}
		}
	}

	if (TotalNodes >= 150 || TotalDynamicCasts >= 5)
	{
		FOmbolixAuditFinding F;
		F.Severity = EOmbolixAuditSeverity::Warning;
		F.Category = TEXT("Blueprint Complexity");
		F.AssetPath = ObjPath;
		F.PackageName = PkgName;
		F.Summary = FString::Printf(
			TEXT("%s: Yuksek karmasiklik/bagimlilik (%d dugum, %d DynamicCast)."),
			*AssetName, TotalNodes, TotalDynamicCasts);
		F.RecommendedFix = TEXT("Hard Reference ureten Cast dugumlerini Interface veya C++ taban sinifina tasi.");
		OutFindings.Add(MoveTemp(F));
	}
}

TArray<FOmbolixAuditFinding> FOmbolixBlueprintAnalyzer::ScanProjectBlueprints(int32 MaxBlueprintsToInspect)
{
	TArray<FOmbolixAuditFinding> Findings;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Error, TEXT("ScanProjectBlueprints must run on the GameThread."));
		return Findings;
	}

	const TArray<FAssetData> BPs = CollectBlueprintAssets(MaxBlueprintsToInspect);
	for (const FAssetData& BPData : BPs)
	{
		InspectSingleBlueprint(BPData, Findings);
	}

	Findings.Sort([](const FOmbolixAuditFinding& A, const FOmbolixAuditFinding& B)
	{
		return static_cast<uint8>(A.Severity) < static_cast<uint8>(B.Severity);
	});

	UE_LOG(LogOmbolix, Log, TEXT("BlueprintAnalyzer scanned %d blueprints -> %d findings."), BPs.Num(), Findings.Num());
	return Findings;
}

FTSTicker::FDelegateHandle FOmbolixBlueprintAnalyzer::ScanProjectBlueprintsAsync(
	FOnOmbolixAssetAuditComplete OnComplete,
	int32 MaxBlueprintsToInspect,
	int32 BatchSize)
{
	check(IsInGameThread());

	TSharedRef<FBlueprintAuditState> State = MakeShared<FBlueprintAuditState>();
	State->BlueprintsToScan = CollectBlueprintAssets(MaxBlueprintsToInspect);

	const int32 SafeBatch = FMath::Max(1, BatchSize);
	UE_LOG(LogOmbolix, Log, TEXT("Starting time-sliced BlueprintAnalyzer scan for %d blueprints (BatchSize=%d)."),
		State->BlueprintsToScan.Num(), SafeBatch);

	return FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateLambda([State, SafeBatch, OnComplete](float DeltaTime) -> bool
		{
			const int32 Total = State->BlueprintsToScan.Num();
			const int32 EndIdx = FMath::Min(State->CurrentIndex + SafeBatch, Total);

			for (; State->CurrentIndex < EndIdx; ++State->CurrentIndex)
			{
				InspectSingleBlueprint(State->BlueprintsToScan[State->CurrentIndex], State->Findings);
			}

			if (State->CurrentIndex < Total)
			{
				return true;
			}

			State->Findings.Sort([](const FOmbolixAuditFinding& A, const FOmbolixAuditFinding& B)
			{
				return static_cast<uint8>(A.Severity) < static_cast<uint8>(B.Severity);
			});

			UE_LOG(LogOmbolix, Log, TEXT("Completed time-sliced BlueprintAnalyzer scan: %d findings."), State->Findings.Num());
			OnComplete.ExecuteIfBound(State->Findings);
			return false;
		}),
		0.0f
	);
}

void FOmbolixBlueprintAnalyzer::CancelScan(FTSTicker::FDelegateHandle& InOutHandle)
{
	if (InOutHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(InOutHandle);
		InOutHandle.Reset();
	}
}
