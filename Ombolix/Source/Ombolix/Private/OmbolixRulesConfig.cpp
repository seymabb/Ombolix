#include "OmbolixRulesConfig.h"
#include "Ombolix.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	bool bHasExplicitRules = false;
	FOmbolixAuditRules CachedActiveRules;
}

FOmbolixAuditRules FOmbolixRulesConfig::LoadRules(const FString& OptionalPath)
{
	FOmbolixAuditRules Rules;

	FString TargetPath = OptionalPath.TrimQuotes().TrimStartAndEnd();
	if (TargetPath.IsEmpty())
	{
		TargetPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("OmbolixRules.json")));
	}
	else
	{
		TargetPath = FPaths::ConvertRelativePathToFull(TargetPath);
	}

	if (!IFileManager::Get().FileExists(*TargetPath))
	{
		return Rules;
	}

	FString JsonStr;
	if (!FFileHelper::LoadFileToString(JsonStr, *TargetPath))
	{
		UE_LOG(LogOmbolix, Warning, TEXT("RulesConfig: Failed to read '%s'; using safe defaults."), *TargetPath);
		return Rules;
	}

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("RulesConfig: Malformed JSON in '%s'; falling back to safe defaults."), *TargetPath);
		return Rules;
	}

	double Val = 0.0;
	if (Root->TryGetNumberField(TEXT("max_texture_dimension"), Val) && FMath::IsFinite(Val) && Val >= 256.0 && Val <= 8192.0)
	{
		Rules.MaxTextureDimension = FMath::RoundToInt(Val);
	}
	if (Root->TryGetNumberField(TEXT("max_material_instructions"), Val) && FMath::IsFinite(Val) && Val >= 10.0)
	{
		Rules.MaxMaterialInstructions = FMath::RoundToInt(Val);
	}
	if (Root->TryGetNumberField(TEXT("max_material_texture_samples"), Val) && FMath::IsFinite(Val) && Val >= 1.0)
	{
		Rules.MaxMaterialTextureSamples = FMath::RoundToInt(Val);
	}
	if (Root->TryGetNumberField(TEXT("max_allowed_overlapping_lights"), Val) && FMath::IsFinite(Val) && Val >= 0.0)
	{
		Rules.MaxAllowedOverlappingLights = FMath::RoundToInt(Val);
	}
	if (Root->TryGetNumberField(TEXT("ref_chain_critical_mb"), Val) && FMath::IsFinite(Val) && Val >= 1.0)
	{
		Rules.RefChainCriticalMB = static_cast<float>(Val);
	}
	if (Root->TryGetNumberField(TEXT("ref_chain_warning_mb"), Val) && FMath::IsFinite(Val) && Val >= 1.0)
	{
		Rules.RefChainWarningMB = static_cast<float>(Val);
	}
	if (Root->TryGetNumberField(TEXT("high_poly_complex_collision_tris"), Val) && FMath::IsFinite(Val) && Val >= 100.0)
	{
		Rules.HighPolyComplexCollisionTris = FMath::RoundToInt(Val);
	}
	if (Root->TryGetNumberField(TEXT("max_non_streaming_audio_mb"), Val) && FMath::IsFinite(Val) && Val >= 0.5)
	{
		Rules.MaxNonStreamingAudioMB = static_cast<float>(Val);
	}

	UE_LOG(LogOmbolix, Log, TEXT("RulesConfig loaded from '%s' (MaxTex=%d, MaxMatExpr=%d, MaxLights=%d, ComplexColTris=%d)."),
		*TargetPath, Rules.MaxTextureDimension, Rules.MaxMaterialInstructions,
		Rules.MaxAllowedOverlappingLights, Rules.HighPolyComplexCollisionTris);
	return Rules;
}

FOmbolixAuditRules FOmbolixRulesConfig::LoadProfile(const FString& ProfileName, bool* OutFoundProfile)
{
	if (OutFoundProfile)
	{
		*OutFoundProfile = false;
	}

	const FString CleanName = ProfileName.TrimQuotes().TrimStartAndEnd();
	if (CleanName.IsEmpty())
	{
		return FOmbolixAuditRules();
	}

	const FString FileName = CleanName.EndsWith(TEXT(".json"), ESearchCase::IgnoreCase)
		? CleanName
		: (CleanName + TEXT(".json"));

	TArray<FString> Candidates;
	if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Ombolix")))
	{
		Candidates.Add(FPaths::Combine(Plugin->GetBaseDir(), TEXT("Config"), TEXT("Profiles"), FileName));
	}
	Candidates.Add(FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("Ombolix"), TEXT("Config"), TEXT("Profiles"), FileName));

	for (const FString& Candidate : Candidates)
	{
		const FString FullPath = FPaths::ConvertRelativePathToFull(Candidate);
		if (IFileManager::Get().FileExists(*FullPath))
		{
			if (OutFoundProfile)
			{
				*OutFoundProfile = true;
			}
			return LoadRules(FullPath);
		}
	}

	UE_LOG(LogOmbolix, Warning, TEXT("RulesConfig: Profile '%s' not found; falling back to defaults."), *CleanName);
	return FOmbolixAuditRules();
}

const FOmbolixAuditRules& FOmbolixRulesConfig::GetActiveRules()
{
	if (!bHasExplicitRules)
	{
		CachedActiveRules = LoadRules();
		bHasExplicitRules = true;
	}
	return CachedActiveRules;
}

void FOmbolixRulesConfig::SetActiveRules(const FOmbolixAuditRules& InRules)
{
	CachedActiveRules = InRules;
	bHasExplicitRules = true;
}

void FOmbolixRulesConfig::ResetActiveRules()
{
	bHasExplicitRules = false;
	CachedActiveRules = FOmbolixAuditRules();
}
