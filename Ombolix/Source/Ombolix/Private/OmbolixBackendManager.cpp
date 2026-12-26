#include "OmbolixBackendManager.h"
#include "Ombolix.h"
#include "OmbolixSettings.h"
#include "Async/Async.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <filesystem>
#include <system_error>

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

void FOmbolixBackendManager::FetchBudgetAsync(FOnOmbolixBudgetCheck OnComplete)
{
	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	FString BaseUrl = Settings ? Settings->BackendBaseUrl.TrimStartAndEnd() : TEXT("http://127.0.0.1:8000");
	if (BaseUrl.IsEmpty())
	{
		BaseUrl = TEXT("http://127.0.0.1:8000");
	}
	BaseUrl.RemoveFromEnd(TEXT("/"));
	const FString BudgetUrl = BaseUrl + TEXT("/api/v1/budget");

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BudgetUrl);
	Request->SetVerb(TEXT("GET"));
	Request->SetTimeout(3.0f);

	Request->OnProcessRequestComplete().BindLambda(
		[OnComplete](FHttpRequestPtr Req, FHttpResponsePtr Res, bool bConnected)
		{
			bool bOk = false;
			FString Summary = TEXT("Butce: Cevrimdisi");

			if (bConnected && Res.IsValid() && Res->GetResponseCode() == 200)
			{
				TSharedPtr<FJsonObject> JsonObj;
				TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Res->GetContentAsString());
				if (FJsonSerializer::Deserialize(Reader, JsonObj) && JsonObj.IsValid())
				{
					double DailyLimit = 2.0;
					double Spent = 0.0;
					double Remaining = 2.0;
					int32 ReqCount = 0;
					JsonObj->TryGetNumberField(TEXT("daily_budget_usd"), DailyLimit);
					JsonObj->TryGetNumberField(TEXT("spent_usd"), Spent);
					JsonObj->TryGetNumberField(TEXT("remaining_usd"), Remaining);
					double RawCount = 0.0;
					if (JsonObj->TryGetNumberField(TEXT("request_count"), RawCount))
					{
						ReqCount = FMath::RoundToInt(RawCount);
					}
					Summary = FString::Printf(TEXT("Gunluk Butce: $%.3f / $%.2f (Kalan: $%.3f | Istek: %d)"),
						Spent, DailyLimit, Remaining, ReqCount);
					bOk = true;
				}
			}

			auto Deliver = [OnComplete, bOk, Summary = MoveTemp(Summary)]()
			{
				OnComplete.ExecuteIfBound(bOk, Summary);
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
		Candidates.Add(FPaths::Combine(PluginDir, TEXT(".."), TEXT(".."), TEXT("OmbolixBackend")));
		Candidates.Add(FPaths::Combine(PluginDir, TEXT("OmbolixBackend")));

		// Resolve symlinks / NTFS junctions so developer junction installs also locate sibling OmbolixBackend
		std::error_code Ec;
		const FString FullPluginDir = FPaths::ConvertRelativePathToFull(PluginDir);
#if PLATFORM_WINDOWS
		const std::filesystem::path RawPluginPath(*FullPluginDir);
#else
		const std::filesystem::path RawPluginPath(TCHAR_TO_UTF8(*FullPluginDir));
#endif
		const std::filesystem::path CanonicalPluginPath = std::filesystem::weakly_canonical(RawPluginPath, Ec);
		if (!Ec && !CanonicalPluginPath.empty())
		{
#if PLATFORM_WINDOWS
			const FString RealPluginDir(CanonicalPluginPath.wstring().c_str());
#else
			const FString RealPluginDir(UTF8_TO_TCHAR(CanonicalPluginPath.string().c_str()));
#endif
			Candidates.Add(FPaths::Combine(RealPluginDir, TEXT(".."), TEXT("OmbolixBackend")));
			Candidates.Add(FPaths::Combine(RealPluginDir, TEXT(".."), TEXT(".."), TEXT("OmbolixBackend")));
		}
	}

	Candidates.Add(FPaths::Combine(FPaths::ProjectDir(), TEXT("OmbolixBackend")));
	Candidates.Add(FPaths::Combine(FPaths::ProjectDir(), TEXT("Plugins"), TEXT("OmbolixBackend")));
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
		LastErrorMessage = TEXT("OmbolixBackend/main.py bulunamadi. Project Settings -> Plugins -> Ombolix -> BackendDirectory yolunu ayarlayin.");
		UE_LOG(LogOmbolix, Warning, TEXT("Could not locate OmbolixBackend directory (main.py). Configure BackendDirectory in Project Settings -> Plugins -> Ombolix."));
		return false;
	}

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	FString PythonExe = (Settings && !Settings->PythonExecutable.TrimStartAndEnd().IsEmpty())
		? Settings->PythonExecutable.TrimStartAndEnd()
		: TEXT("python");

	// Prefer BackendDir/.venv Python if user left default "python" and ran setup_backend.bat
	if (PythonExe.Equals(TEXT("python"), ESearchCase::IgnoreCase))
	{
#if PLATFORM_WINDOWS
		const FString LocalVenvPython = FPaths::Combine(BackendDir, TEXT(".venv"), TEXT("Scripts"), TEXT("python.exe"));
#else
		const FString LocalVenvPython = FPaths::Combine(BackendDir, TEXT(".venv"), TEXT("bin"), TEXT("python"));
#endif
		if (IFileManager::Get().FileExists(*LocalVenvPython))
		{
			PythonExe = LocalVenvPython;
		}
	}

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
		LastErrorMessage.Empty();
		UE_LOG(LogOmbolix, Log, TEXT("Started hidden OmbolixBackend uvicorn process (PID=%u, Dir=%s)."), ProcessId, *BackendDir);
		return true;
	}

	LastErrorMessage = FString::Printf(TEXT("'%s' ile uvicorn baslatilamadi (Klasor: %s). PythonExecutable ayarini kontrol edin."), *PythonExe, *BackendDir);
	UE_LOG(LogOmbolix, Error, TEXT("Failed to launch OmbolixBackend using '%s' in '%s'."), *PythonExe, *BackendDir);
	bOwnsProcess = false;
	return false;
}
