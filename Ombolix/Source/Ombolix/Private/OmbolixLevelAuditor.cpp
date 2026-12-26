#include "OmbolixLevelAuditor.h"
#include "Ombolix.h"
#include "OmbolixRulesConfig.h"
#include "Components/LocalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Editor.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ScopedTransaction.h"

namespace
{
	UWorld* ResolveAuditWorld(UWorld* InWorld)
	{
		if (InWorld)
		{
			return InWorld;
		}
		return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	}

	struct FMovableShadowLightInfo
	{
		FString Label;
		FString PathName;
		FVector Location = FVector::ZeroVector;
		float AttenuationRadius = 0.0f;
	};
}

TArray<FOmbolixAuditFinding> FOmbolixLevelAuditor::AuditWorld(UWorld* InWorld)
{
	TArray<FOmbolixAuditFinding> Findings;
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("FOmbolixLevelAuditor::AuditWorld rejected: not on GameThread."));
		return Findings;
	}

	UWorld* World = ResolveAuditWorld(InWorld);
	if (!World)
	{
		return Findings;
	}

	TArray<FMovableShadowLightInfo> ShadowLights;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor))
		{
			continue;
		}

		// 1. Collect Movable shadow-casting Point/Spot lights
		TInlineComponentArray<ULocalLightComponent*> LocalLights;
		Actor->GetComponents<ULocalLightComponent>(LocalLights);
		for (ULocalLightComponent* LightComp : LocalLights)
		{
			if (!IsValid(LightComp))
			{
				continue;
			}
			const bool bIsPointOrSpot = LightComp->IsA<UPointLightComponent>() || LightComp->IsA<USpotLightComponent>();
			if (bIsPointOrSpot &&
				LightComp->Mobility == EComponentMobility::Movable &&
				LightComp->CastShadows &&
				LightComp->AttenuationRadius > 0.0f)
			{
				FMovableShadowLightInfo Info;
				Info.Label = Actor->GetActorLabel();
				Info.PathName = Actor->GetPathName();
				Info.Location = LightComp->GetComponentLocation();
				Info.AttenuationRadius = LightComp->AttenuationRadius;
				ShadowLights.Add(MoveTemp(Info));
			}
		}

		// 2. Check unnecessary Actor Tick on decorative AStaticMeshActor
		if (AStaticMeshActor* StaticMeshActor = Cast<AStaticMeshActor>(Actor))
		{
			if (StaticMeshActor->PrimaryActorTick.bCanEverTick)
			{
				FOmbolixAuditFinding F;
				F.Severity = EOmbolixAuditSeverity::Warning;
				F.Category = TEXT("Performance");
				F.AssetPath = StaticMeshActor->GetPathName();
				F.Summary = FString::Printf(
					TEXT("%s (AStaticMeshActor): Gereksiz PrimaryActorTick.bCanEverTick acik."),
					*StaticMeshActor->GetActorLabel());
				F.RecommendedFix = TEXT("Statik dekoratif aktorlerde bCanEverTick kapatin (Ctrl+Z ile otomatik kapatilabilir).");
				Findings.Add(MoveTemp(F));
			}
		}
	}

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	const int32 OverlapThreshold = FMath::Max(1, Rules.MaxAllowedOverlappingLights + 1);

	// Evaluate VSM / shadow overlap among Movable shadow-casting Point/Spot lights
	for (int32 i = 0; i < ShadowLights.Num(); ++i)
	{
		int32 OverlapCount = 0;
		for (int32 j = 0; j < ShadowLights.Num(); ++j)
		{
			if (i == j)
			{
				continue;
			}
			const float Dist = static_cast<float>(FVector::Dist(ShadowLights[i].Location, ShadowLights[j].Location));
			if (Dist < (ShadowLights[i].AttenuationRadius + ShadowLights[j].AttenuationRadius))
			{
				++OverlapCount;
			}
		}

		if (OverlapCount >= OverlapThreshold)
		{
			FOmbolixAuditFinding F;
			F.Severity = (OverlapCount >= OverlapThreshold + 1) ? EOmbolixAuditSeverity::Critical : EOmbolixAuditSeverity::Warning;
			F.Category = TEXT("Lighting");
			F.AssetPath = ShadowLights[i].PathName;
			F.Summary = FString::Printf(
				TEXT("%s: Movable golgeli isik %d diger golgeli isikla cakisiyor (VSM/Shadow maliyeti, Radius=%.0f)."),
				*ShadowLights[i].Label, OverlapCount, ShadowLights[i].AttenuationRadius);
			F.RecommendedFix = TEXT("AttenuationRadius kucultun, CastShadows kapatin veya Stationary/Static isiga gecirin.");
			Findings.Add(MoveTemp(F));
		}
	}

	UE_LOG(LogOmbolix, Log, TEXT("LevelAuditor scanned '%s': ShadowLights=%d, Findings=%d"),
		*World->GetMapName(), ShadowLights.Num(), Findings.Num());
	return Findings;
}

int32 FOmbolixLevelAuditor::DisableUnnecessaryStaticMeshTicks(UWorld* InWorld)
{
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("DisableUnnecessaryStaticMeshTicks rejected: not on GameThread."));
		return 0;
	}

	UWorld* World = ResolveAuditWorld(InWorld);
	if (!World)
	{
		return 0;
	}

	TArray<AStaticMeshActor*> Targets;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		AStaticMeshActor* StaticActor = *It;
		if (IsValid(StaticActor) && StaticActor->PrimaryActorTick.bCanEverTick)
		{
			Targets.Add(StaticActor);
		}
	}

	if (Targets.Num() == 0)
	{
		return 0;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "DisableStaticMeshTicks", "Ombolix: Disable Unnecessary StaticMeshActor Ticks"));
	for (AStaticMeshActor* StaticActor : Targets)
	{
		StaticActor->Modify();
		StaticActor->PrimaryActorTick.bCanEverTick = false;
		StaticActor->SetActorTickEnabled(false);
		StaticActor->MarkPackageDirty();
	}

	UE_LOG(LogOmbolix, Log, TEXT("LevelAuditor disabled unnecessary tick on %d AStaticMeshActor(s) [Ctrl+Z undoable]."), Targets.Num());
	return Targets.Num();
}

int32 FOmbolixLevelAuditor::OptimizeOverlappingMovableLights(UWorld* InWorld, int32 MaxAllowedOverlaps)
{
	if (!IsInGameThread())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("OptimizeOverlappingMovableLights rejected: not on GameThread."));
		return 0;
	}

	UWorld* World = ResolveAuditWorld(InWorld);
	if (!World)
	{
		return 0;
	}

	const int32 SafeMaxOverlaps = FMath::Max(0, MaxAllowedOverlaps);

	struct FLightCandidate
	{
		ULocalLightComponent* Comp = nullptr;
		FVector Location = FVector::ZeroVector;
		float Radius = 0.0f;
		bool bKeepShadows = true;
	};

	TArray<FLightCandidate> Candidates;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor))
		{
			continue;
		}
		TInlineComponentArray<ULocalLightComponent*> LocalLights;
		Actor->GetComponents<ULocalLightComponent>(LocalLights);
		for (ULocalLightComponent* LightComp : LocalLights)
		{
			if (!IsValid(LightComp))
			{
				continue;
			}
			const bool bIsPointOrSpot = LightComp->IsA<UPointLightComponent>() || LightComp->IsA<USpotLightComponent>();
			if (bIsPointOrSpot &&
				LightComp->Mobility == EComponentMobility::Movable &&
				LightComp->CastShadows &&
				LightComp->AttenuationRadius > 0.0f)
			{
				FLightCandidate Cand;
				Cand.Comp = LightComp;
				Cand.Location = LightComp->GetComponentLocation();
				Cand.Radius = LightComp->AttenuationRadius;
				Cand.bKeepShadows = true;
				Candidates.Add(Cand);
			}
		}
	}

	// Sort ascending by radius (smallest radius / lowest priority turned off first)
	Candidates.Sort([](const FLightCandidate& A, const FLightCandidate& B)
	{
		return A.Radius < B.Radius;
	});

	auto CountActiveOverlaps = [&Candidates](int32 Index) -> int32
	{
		int32 Overlaps = 0;
		for (int32 j = 0; j < Candidates.Num(); ++j)
		{
			if (j == Index || !Candidates[j].bKeepShadows)
			{
				continue;
			}
			const float Dist = static_cast<float>(FVector::Dist(Candidates[Index].Location, Candidates[j].Location));
			if (Dist < (Candidates[Index].Radius + Candidates[j].Radius))
			{
				++Overlaps;
			}
		}
		return Overlaps;
	};

	TArray<ULocalLightComponent*> ToDisable;
	while (true)
	{
		int32 PickIndex = INDEX_NONE;
		for (int32 i = 0; i < Candidates.Num(); ++i)
		{
			if (!Candidates[i].bKeepShadows)
			{
				continue;
			}
			if (CountActiveOverlaps(i) > SafeMaxOverlaps)
			{
				PickIndex = i;
				break; // smallest-radius light participating in an overloaded cluster
			}
		}

		if (PickIndex == INDEX_NONE)
		{
			break;
		}

		Candidates[PickIndex].bKeepShadows = false;
		ToDisable.Add(Candidates[PickIndex].Comp);
	}

	if (ToDisable.Num() == 0)
	{
		return 0;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("Ombolix", "OptimizeOverlappingLights", "Ombolix: Optimize Overlapping Movable Lights"));
	for (ULocalLightComponent* LightComp : ToDisable)
	{
		if (AActor* Owner = LightComp->GetOwner())
		{
			Owner->Modify();
		}
		LightComp->Modify();
		LightComp->SetCastShadows(false);
		LightComp->MarkRenderStateDirty();
	}

	UE_LOG(LogOmbolix, Log, TEXT("LevelAuditor disabled CastShadows on %d overlapping Movable light(s) [Ctrl+Z undoable]."), ToDisable.Num());
	return ToDisable.Num();
}
