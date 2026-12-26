#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformProcess.h"

DECLARE_DELEGATE_OneParam(FOnOmbolixHealthCheck, bool /*bIsHealthy*/);

class FOmbolixBackendManager
{
public:
	static FOmbolixBackendManager& Get();

	/** Checks GET /health asynchronously and invokes OnComplete on the GameThread. */
	void CheckHealthAsync(FOnOmbolixHealthCheck OnComplete);

	/** Checks /health; if offline and bAutoStartBackend is enabled, starts hidden local uvicorn process. */
	void EnsureBackendRunningAsync(FOnOmbolixHealthCheck OnComplete = FOnOmbolixHealthCheck());

	/** Stops owned backend process (if any) and launches a fresh local uvicorn process. */
	bool RestartOwnedBackend();

	/** Terminates only the backend process spawned by this editor session. */
	void StopOwnedBackend();

	/** Resolves the OmbolixBackend directory containing main.py. */
	FString ResolveBackendDirectory() const;

	bool IsManagingProcess();

private:
	FOmbolixBackendManager() = default;
	~FOmbolixBackendManager();

	bool StartBackendProcess();

	FProcHandle OwnedProcHandle;
	bool bOwnsProcess = false;
};
