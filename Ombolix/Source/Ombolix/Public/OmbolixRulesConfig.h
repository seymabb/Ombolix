#pragma once

#include "CoreMinimal.h"

struct FOmbolixAuditRules
{
	int32 MaxTextureDimension = 2048;
	int32 MaxMaterialInstructions = 80;
	int32 MaxMaterialTextureSamples = 12;
	int32 MaxAllowedOverlappingLights = 2;
	float RefChainCriticalMB = 250.0f;
	float RefChainWarningMB = 100.0f;
	int32 HighPolyComplexCollisionTris = 5000;
	float MaxNonStreamingAudioMB = 5.0f;
};

class FOmbolixRulesConfig
{
public:
	/**
	 * Loads studio rules from OptionalPath (or ProjectConfigDir/OmbolixRules.json if empty).
	 * Falls back cleanly field-by-field to safe defaults on missing or malformed JSON.
	 */
	static FOmbolixAuditRules LoadRules(const FString& OptionalPath = FString());

	/** Loads a built-in platform profile (PC_AAA, Mobile_VR, Indie_Strict) from Ombolix/Config/Profiles/<ProfileName>.json. */
	static FOmbolixAuditRules LoadProfile(const FString& ProfileName, bool* OutFoundProfile = nullptr);

	/** Returns active process-wide rules (loaded lazily from ProjectConfigDir/OmbolixRules.json or overridden by Commandlet -RulesFile). */
	static const FOmbolixAuditRules& GetActiveRules();

	/** Overrides active rules (used by Commandlet -RulesFile=<path> and automation tests). */
	static void SetActiveRules(const FOmbolixAuditRules& InRules);

	/** Resets active rules back to default loading behavior. */
	static void ResetActiveRules();
};
