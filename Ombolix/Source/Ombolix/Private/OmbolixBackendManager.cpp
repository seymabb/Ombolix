#include "OmbolixBackendManager.h"
#include "Ombolix.h"
#include "OmbolixSettings.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"

FOmbolixBackendManager& FOmbolixBackendManager::Get()
{
	static FOmbolixBackendManager Instance;
	return Instance;
}

FOmbolixBackendManager::~FOmbolixBackendManager()
{
	StopOwnedBackend();
}

void FOmbolixBackendManager::CheckHealthAsync(FOnOmbolixHealthCheck OnComplete)
{
	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const FString HealthUrl = Settings ? Settings->GetHealthEndpointUrl() : TEXT("http://127.0.0.1:8000/health");

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(HealthUrl);
	Request->SetVerb(TEXT("GET"));
	Request->SetTimeout(3.0f);

	Request->OnProcessRequestComplete().BindLambda(
		[OnComplete](FHttpRequestPtr Req, FHttpResponsePtr Res, bool bConnected)
		{
			const bool bHealthy = bConnected && Res.IsValid() && Res->GetResponseCode() == 200;
			auto Deliver = [OnComplete, bHealthy]()
			{
				OnComplete.ExecuteIfBound(bHealthy);
			};

			if (IsInGameThread())
			{
				Deliver();
			}
			else
			{
				AsyncTask(ENamedThreads::GameThread, MoveTemp(Deliver));
			}
		}
	);

	Request->ProcessRequest();
}

void FOmbolixBackendManager::EnsureBackendRunningAsync(FOnOmbolixHealthCheck OnComplete)
{
	if (IsRunningCommandlet() || FApp::IsUnattended())
	{
		OnComplete.ExecuteIfBound(false);
		return;
	}

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const bool bShouldAutoStart = Settings ? Settings->bAutoStartBackend : true;

	CheckHealthAsync(FOnOmbolixHealthCheck::CreateLambda([bShouldAutoStart, OnComplete](bool bHealthy)
	{
		if (bHealthy)
		{
			UE_LOG(LogOmbolix, Log, TEXT("OmbolixBackend is already reachable (/health 200 OK)."));
			OnComplete.ExecuteIfBound(true);
			return;
		}

		if (!bShouldAutoStart)
		{
			UE_LOG(LogOmbolix, Log, TEXT("OmbolixBackend is offline and bAutoStartBackend is disabled."));
			OnComplete.ExecuteIfBound(false);
			return;
		}

		const bool bStarted = FOmbolixBackendManager::Get().StartBackendProcess();
		OnComplete.ExecuteIfBound(bStarted);
	}));
}

bool FOmbolixBackendManager::RestartOwnedBackend()
{
	if (IsRunningCommandlet() || FApp::IsUnattended())
	{
		return false;
	}

	StopOwnedBackend();
	return StartBackendProcess();
}

void FOmbolixBackendManager::StopOwnedBackend()
{
	if (bOwnsProcess && OwnedProcHandle.IsValid())
	{
		if (FPlatformProcess::IsProcRunning(OwnedProcHandle))
		{
			UE_LOG(LogOmbolix, Log, TEXT("Stopping OmbolixBackend process owned by this editor session."));
			FPlatformProcess::TerminateProc(OwnedProcHandle, true);
		}
		FPlatformProcess::CloseProc(OwnedProcHandle);
		OwnedProcHandle.Reset();
	}
	bOwnsProcess = false;
}

FString FOmbolixBackendManager::ResolveBackendDirectory() const
{
	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	TArray<FString> Candidates;

	if (Settings && !Settings->BackendDirectory.TrimStartAndEnd().IsEmpty())
	{
		Candidates.Add(Settings->BackendDirectory.TrimStartAndEnd());
	}

	if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("Ombolix")))
	{
		const FString PluginDir = Plugin->GetBaseDir();
		Candidates.Add(FPaths::Combine(PluginDir, TEXT(".."), TEXT("OmbolixBackend")));
		Candidates.Add(FPaths::Combine(PluginDir, TEXT("OmbolixBackend")));
	}

	Candidates.Add(FPaths::Combine(FPaths::ProjectDir(), TEXT("OmbolixBackend")));
	Candidates.Add(FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("OmbolixBackend")));

	for (FString Candidate : Candidates)
	{
		FPaths::NormalizeDirectoryName(Candidate);
		FPaths::CollapseRelativeDirectories(Candidate);
		const FString MainPy = FPaths::Combine(Candidate, TEXT("main.py"));
		if (IFileManager::Get().FileExists(*MainPy))
		{
			return Candidate;
		}
	}

	return FString();
}

bool FOmbolixBackendManager::IsManagingProcess()
{
	return bOwnsProcess && OwnedProcHandle.IsValid() && FPlatformProcess::IsProcRunning(OwnedProcHandle);
}

bool FOmbolixBackendManager::StartBackendProcess()
{
	if (IsManagingProcess())
	{
		UE_LOG(LogOmbolix, Log, TEXT("OmbolixBackend process is already running under manager control."));
		return true;
	}

	const FString BackendDir = ResolveBackendDirectory();
	if (BackendDir.IsEmpty())
	{
		UE_LOG(LogOmbolix, Warning, TEXT("Could not locate OmbolixBackend directory (main.py). Configure BackendDirectory in Project Settings -> Plugins -> Ombolix."));
		return false;
	}

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	FString PythonExe = (Settings && !Settings->PythonExecutable.TrimStartAndEnd().IsEmpty())
		? Settings->PythonExecutable.TrimStartAndEnd()
		: TEXT("python");

	const FString Args = TEXT("-m uvicorn main:app --host 127.0.0.1 --port 8000");
	uint32 ProcessId = 0;

	OwnedProcHandle = FPlatformProcess::CreateProc(
		*PythonExe,
		*Args,
		false,
		true,   // bLaunchHidden
		true,   // bLaunchReallyHidden
		&ProcessId,
		0,
		*BackendDir,
		nullptr,
		nullptr
	);

	if (OwnedProcHandle.IsValid())
	{
		bOwnsProcess = true;
		UE_LOG(LogOmbolix, Log, TEXT("Started hidden OmbolixBackend uvicorn process (PID=%u, Dir=%s)."), ProcessId, *BackendDir);
		return true;
	}

	UE_LOG(LogOmbolix, Error, TEXT("Failed to launch OmbolixBackend using '%s' in '%s'."), *PythonExe, *BackendDir);
	bOwnsProcess = false;
	return false;
}
