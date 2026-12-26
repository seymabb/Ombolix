#pragma once

#include "CoreMinimal.h"
#include "OmbolixAssetAuditor.h"

class UWorld;

class FOmbolixLevelAuditor
{
public:
	/**
	 * Audits the active Editor World (or provided UWorld) for runtime FPS bottlenecks:
	 * 1) Movable shadow-casting Point/Spot light AttenuationRadius overlap (>= 3 overlapping lights -> VSM/shadow cost).
	 * 2) Unnecessary PrimaryActorTick.bCanEverTick enabled on AStaticMeshActor instances.
	 * Safe if World is nullptr or unavailable (returns empty list without crashing).
	 */
	static TArray<FOmbolixAuditFinding> AuditWorld(UWorld* InWorld = nullptr);

	/**
	 * Disables unnecessary PrimaryActorTick.bCanEverTick on AStaticMeshActor instances inside a single FScopedTransaction (Ctrl+Z undoable).
	 * Returns the number of actors fixed.
	 */
	static int32 DisableUnnecessaryStaticMeshTicks(UWorld* InWorld = nullptr);
};
