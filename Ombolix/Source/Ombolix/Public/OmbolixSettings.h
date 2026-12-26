#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "OmbolixSettings.generated.h"

UENUM()
enum class EOmbolixProvider : uint8
{
	Auto,
	Gemini,
	Claude,
	DeepSeek,
	OpenAI,
	Ollama
};

UENUM()
enum class EOmbolixRoutingPolicy : uint8
{
	Auto,
	Fast,
	Coding,
	Architecture
};

UCLASS(Config = EditorPerProjectUserSettings, meta = (DisplayName = "Ombolix"))
class UOmbolixSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override { return FName(TEXT("Project")); }
	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }
	virtual FName GetSectionName() const override { return FName(TEXT("Ombolix")); }

#if WITH_EDITOR
	virtual FText GetSectionText() const override { return NSLOCTEXT("Ombolix", "SettingsSectionText", "Ombolix"); }
	virtual FText GetSectionDescription() const override { return NSLOCTEXT("Ombolix", "SettingsSectionDesc", "Configure Ombolix AI Router backend URL, timeout, default model mode, provider routing, and Hard Reference Guard threshold."); }
#endif

	/** Base URL of the local or remote Ombolix AI Router backend. */
	UPROPERTY(EditAnywhere, Config, Category = "Backend", meta = (DisplayName = "Backend Base URL"))
	FString BackendBaseUrl = TEXT("http://127.0.0.1:8000");

	/** HTTP request timeout in seconds for AI chat calls. */
	UPROPERTY(EditAnywhere, Config, Category = "Backend", meta = (DisplayName = "Request Timeout (Seconds)", ClampMin = "5.0", ClampMax = "300.0"))
	float RequestTimeoutSeconds = 60.0f;

	/** Automatically start the local OmbolixBackend uvicorn process when the editor starts if /health is offline. */
	UPROPERTY(EditAnywhere, Config, Category = "Backend", meta = (DisplayName = "Auto Start Backend"))
	bool bAutoStartBackend = true;

	/** Optional explicit path to OmbolixBackend directory. Leave empty to auto-detect next to plugin/project. */
	UPROPERTY(EditAnywhere, Config, Category = "Backend", meta = (DisplayName = "Backend Directory"))
	FString BackendDirectory;

	/** Python executable used to launch uvicorn (default: python). */
	UPROPERTY(EditAnywhere, Config, Category = "Backend", meta = (DisplayName = "Python Executable"))
	FString PythonExecutable = TEXT("python");

	/** Default routing mode selected when the Ombolix panel opens (auto, instant, standard, architect, pulse). */
	UPROPERTY(EditAnywhere, Config, Category = "AI", meta = (DisplayName = "Default Model Mode"))
	FString DefaultModelMode = TEXT("auto");

	/** Preferred LLM provider (Auto uses backend routing policy and active keys). */
	UPROPERTY(EditAnywhere, Config, Category = "AI", meta = (DisplayName = "Preferred Provider"))
	EOmbolixProvider PreferredProvider = EOmbolixProvider::Auto;

	/** Backend routing policy hint (Auto, Fast, Coding, Architecture). */
	UPROPERTY(EditAnywhere, Config, Category = "AI", meta = (DisplayName = "Routing Policy"))
	EOmbolixRoutingPolicy RoutingPolicy = EOmbolixRoutingPolicy::Auto;

	/** Minimum Hard Reference count under /Game to flag an asset in Reference Guard. */
	UPROPERTY(EditAnywhere, Config, Category = "Reference Guard", meta = (DisplayName = "Hard Reference Threshold", ClampMin = "1"))
	int32 HardReferenceThreshold = 15;

	/** Returns normalized chat endpoint URL (<BackendBaseUrl>/api/v1/chat). */
	FString GetChatEndpointUrl() const;

	/** Returns normalized health endpoint URL (<BackendBaseUrl>/health). */
	FString GetHealthEndpointUrl() const;

	FString GetPreferredProviderString() const;
	FString GetRoutingPolicyString() const;
};
