#pragma once

#include "CoreMinimal.h"

struct FOmbolixActionResult
{
	bool bSuccess = false;
	FString Message;
	FString DataJson;
};

class FOmbolixActionExecutor
{
public:
	static constexpr int32 MaxDuplicateCount = 20;

	/** Executes a structured JSON action on the GameThread. Rejects invalid JSON, unknown actions, or invalid parameters. */
	static FOmbolixActionResult ExecuteActionJson(const FString& ActionJson);

	/** Read-only: returns active editor level name, total actor count, and selected actors as JSON. */
	static FOmbolixActionResult GetSceneSummary();

	/** Write (FScopedTransaction): spawns PointLight, SpotLight, or EmptyActor with Undo support. */
	static FOmbolixActionResult SpawnActor(const FString& ActorType, const FString& Label, const FVector& Location);

	/** Write (FScopedTransaction): applies delta_location and/or scale to selected actors with Undo support. */
	static FOmbolixActionResult TransformSelectedActors(
		const FVector& DeltaLocation,
		bool bApplyDeltaLocation,
		const FVector& NewScale,
		bool bApplyScale
	);

	/** Write (FScopedTransaction): updates intensity, color, and/or temperature on selected or labeled light actors. */
	static FOmbolixActionResult SetLightProperties(
		const FString& ActorLabel,
		bool bHasIntensity,
		float Intensity,
		bool bHasColor,
		const FLinearColor& Color,
		bool bHasTemperature,
		float Temperature
	);

	/** Write (FScopedTransaction): renames selected actors sequentially using Prefix and StartIndex. */
	static FOmbolixActionResult RenameSelectedActors(const FString& Prefix, int32 StartIndex = 1);

	/** Write (FScopedTransaction): duplicates selected actors Count (1..20) times with cumulative Offset. */
	static FOmbolixActionResult DuplicateSelectedActors(const FVector& Offset, int32 Count);

	/** Write (FScopedTransaction): organizes unfoldered actors into Ombolix/Lighting, Meshes, Gameplay, Volumes. */
	static FOmbolixActionResult OrganizeSceneOutliner();

	/** Write (FScopedTransaction): disables CastShadows on excess overlapping Movable lights. */
	static FOmbolixActionResult FixOverlappingLights(int32 MaxAllowedOverlaps = 2);
};
