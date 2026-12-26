#include "Ombolix.h"
#include "OmbolixBackendManager.h"
#include "SOmbolixPanel.h"
#include "ToolMenus.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Docking/TabManager.h"

static const FName OmbolixTabName("OmbolixWorkspace");
static FDelegateHandle GOmbolixPreExitHandle;

DEFINE_LOG_CATEGORY(LogOmbolix);

#define LOCTEXT_NAMESPACE "FOmbolixModule"

void FOmbolixModule::StartupModule()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		OmbolixTabName,
		FOnSpawnTab::CreateRaw(this, &FOmbolixModule::OnSpawnPluginTab)
	)
	.SetDisplayName(LOCTEXT("OmbolixTabTitle", "Ombolix AI"))
	.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FOmbolixModule::RegisterMenus)
	);

	if (!IsRunningCommandlet() && !FApp::IsUnattended())
	{
		GOmbolixPreExitHandle = FCoreDelegates::OnPreExit.AddLambda([]()
		{
			FOmbolixBackendManager::Get().StopOwnedBackend();
		});
		FOmbolixBackendManager::Get().EnsureBackendRunningAsync();
	}
}

void FOmbolixModule::ShutdownModule()
{
	if (GOmbolixPreExitHandle.IsValid())
	{
		FCoreDelegates::OnPreExit.Remove(GOmbolixPreExitHandle);
		GOmbolixPreExitHandle.Reset();
	}
	FOmbolixBackendManager::Get().StopOwnedBackend();
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(OmbolixTabName);
}

void FOmbolixModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
	FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
	Section.AddMenuEntry(
		"OpenOmbolixWorkspace",
		LOCTEXT("OpenOmbolixLabel", "Ombolix AI Workspace"),
		LOCTEXT("OpenOmbolixTooltip", "Open the Ombolix AI Assistant & UE5 Analyzer panel."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FOmbolixModule::PluginButtonClicked))
	);
}

TSharedRef<SDockTab> FOmbolixModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SOmbolixPanel)
		];
}

void FOmbolixModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(OmbolixTabName);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FOmbolixModule, Ombolix)
