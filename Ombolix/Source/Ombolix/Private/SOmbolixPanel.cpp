#include "SOmbolixPanel.h"
#include "Ombolix.h"
#include "OmbolixActionExecutor.h"
#include "OmbolixAssetAuditor.h"
#include "OmbolixBackendManager.h"
#include "OmbolixBenchmarkTracker.h"
#include "OmbolixBlueprintAnalyzer.h"
#include "OmbolixHttpClient.h"
#include "OmbolixLevelAuditor.h"
#include "OmbolixPackagingAuditor.h"
#include "OmbolixReferenceGraph.h"
#include "OmbolixReferenceGuard.h"
#include "OmbolixReportExporter.h"
#include "OmbolixRuntimeProfiler.h"
#include "OmbolixSettings.h"
#include "OmbolixViewportCapture.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Async/Async.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

void SOmbolixPanel::Construct(const FArguments& InArgs)
{
	ModeOptions.Add(MakeShared<FString>(TEXT("auto")));
	ModeOptions.Add(MakeShared<FString>(TEXT("instant")));
	ModeOptions.Add(MakeShared<FString>(TEXT("standard")));
	ModeOptions.Add(MakeShared<FString>(TEXT("architect")));
	ModeOptions.Add(MakeShared<FString>(TEXT("pulse")));
	SelectedMode = ModeOptions[0];
	if (const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>())
	{
		const FString ConfiguredMode = Settings->DefaultModelMode.TrimStartAndEnd();
		for (const TSharedPtr<FString>& Option : ModeOptions)
		{
			if (Option.IsValid() && Option->Equals(ConfiguredMode, ESearchCase::IgnoreCase))
			{
				SelectedMode = Option;
				break;
			}
		}
	}
	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);

	ChildSlot
	[
		SNew(SVerticalBox)

		// Top Bar: Title + Mode Selector + Faz 1 Reference Guard Button
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, 12.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("OMBOLIX AI")))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&ModeOptions)
				.InitiallySelectedItem(SelectedMode)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> InOption)
				{
					return SNew(STextBlock).Text(FText::FromString(*InOption));
				})
				.OnSelectionChanged_Lambda([WeakSelf](TSharedPtr<FString> NewSelection, ESelectInfo::Type)
				{
					if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
					{
						if (NewSelection.IsValid())
						{
							StrongSelf->SelectedMode = NewSelection;
						}
					}
				})
				[
					SNew(STextBlock)
					.Text_Lambda([WeakSelf]()
					{
						if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
						{
							if (StrongSelf->SelectedMode.IsValid())
							{
								return FText::FromString(*StrongSelf->SelectedMode);
							}
						}
						return FText::FromString(TEXT("auto"));
					})
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Hard Reference Tara (Faz 1)")))
				.OnClicked(this, &SOmbolixPanel::OnScanReferencesClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Sahne Ozeti Al")))
				.OnClicked(this, &SOmbolixPanel::OnGetSceneSummaryClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Test Isigi Ekle (Ctrl+Z)")))
				.OnClicked(this, &SOmbolixPanel::OnSpawnTestLightClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(4.f, 0.f, 8.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([WeakSelf]()
				{
					const TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin();
					const bool bOnline = StrongSelf.IsValid() && StrongSelf->bBackendOnline;
					return FText::FromString(bOnline ? TEXT("Backend: Bagli") : TEXT("Backend: Kapali"));
				})
				.ColorAndOpacity_Lambda([WeakSelf]()
				{
					const TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin();
					const bool bOnline = StrongSelf.IsValid() && StrongSelf->bBackendOnline;
					return FSlateColor(bOnline ? FLinearColor(0.29f, 0.87f, 0.50f) : FLinearColor(0.97f, 0.44f, 0.44f));
				})
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Proje Performans Denetimi (VRAM + BP)")))
				.OnClicked(this, &SOmbolixPanel::OnRunPerformanceAuditClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Sahneyi Gor ve Analiz Et (Vision)")))
				.OnClicked(this, &SOmbolixPanel::OnAnalyzeViewportClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Backend Yeniden Baslat")))
				.OnClicked(this, &SOmbolixPanel::OnRestartBackendClicked)
			]
		]

		// Dedicated Engineering Audit Report Area
		+ SVerticalBox::Slot()
		.AutoHeight()
		.MaxHeight(220.0f)
		.Padding(8.0f, 0.0f, 8.0f, 6.0f)
		[
			SNew(SBorder)
			.Padding(6.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SAssignNew(AuditSummaryText, STextBlock)
						.Text(FText::FromString(TEXT("Denetim Raporu: Henuz calistirilmadi ('Proje Performans Denetimi' butonuna tiklayin).")))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(8.f, 0.f, 0.f, 0.f)
					[
						SNew(SButton)
						.Text(FText::FromString(TEXT("Gereksiz Tick Kapat (Ctrl+Z)")))
						.OnClicked(this, &SOmbolixPanel::OnFixStaticMeshTicksClicked)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(8.f, 0.f, 0.f, 0.f)
					[
						SNew(SButton)
						.Text(FText::FromString(TEXT("Raporu Disa Aktar (.md/.html)")))
						.OnClicked(this, &SOmbolixPanel::OnExportAuditReportClicked)
					]
				]
				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SAssignNew(AuditReportBox, SScrollBox)
				]
			]
		]

		// Chat History Area
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(8.0f)
		[
			SNew(SBorder)
			.Padding(6.0f)
			[
				SAssignNew(ChatHistoryBox, SScrollBox)
			]
		]

		// Prompt Input & Send Button
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SAssignNew(PromptInputBox, SMultiLineEditableTextBox)
				.HintText(FText::FromString(TEXT("Ombolix'e herhangi bir soru sor veya UE5 gorevi ver...")))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Bottom)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Gonder")))
				.OnClicked(this, &SOmbolixPanel::OnSendClicked)
			]
		]
	];

	AppendMessage(TEXT("Ombolix"), TEXT("Hazir! Genel sorularini sorabilir veya 'Hard Reference Tara' butonuyla projendeki bellek darbogazlarini analiz edebilirsin."));

	RefreshBackendStatus();
	HealthTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateLambda([WeakSelf](float DeltaTime) -> bool
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->RefreshBackendStatus();
				return true;
			}
			return false;
		}),
		8.0f
	);
}

SOmbolixPanel::~SOmbolixPanel()
{
	FOmbolixReferenceGuard::CancelScan(ActiveScanHandle);
	FOmbolixAssetAuditor::CancelAudit(AssetAuditHandle);
	FOmbolixBlueprintAnalyzer::CancelScan(BlueprintAuditHandle);
	if (HealthTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(HealthTickerHandle);
		HealthTickerHandle.Reset();
	}
}

FReply SOmbolixPanel::OnSendClicked()
{
	if (!PromptInputBox.IsValid())
	{
		return FReply::Handled();
	}

	FString Prompt = PromptInputBox->GetText().ToString().TrimStartAndEnd();
	if (Prompt.IsEmpty())
	{
		return FReply::Handled();
	}

	PromptInputBox->SetText(FText::GetEmpty());
	AppendMessage(TEXT("Sen"), Prompt);

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const FString FallbackMode = (Settings && !Settings->DefaultModelMode.IsEmpty()) ? Settings->DefaultModelMode : TEXT("auto");
	const FString ModeStr = SelectedMode.IsValid() ? *SelectedMode : FallbackMode;

	FString CurrentSceneSummary;
	const FOmbolixActionResult SummaryRes = FOmbolixActionExecutor::GetSceneSummary();
	if (SummaryRes.bSuccess)
	{
		CurrentSceneSummary = SummaryRes.DataJson;
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);

	FOmbolixHttpClient::SendChatRequest(
		Prompt,
		ModeStr,
		LastProjectContext,
		CurrentSceneSummary,
		FOnOmbolixResponse::CreateLambda([WeakSelf](const FString& Reply, const FString& UsedModel, bool bSuccess, const FString& ProposedActionJson)
		{
			auto DeliverOnGameThread = [WeakSelf, Reply, UsedModel, bSuccess, ProposedActionJson]()
			{
				if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
				{
					const FString Label = FString::Printf(TEXT("Ombolix [%s]"), *UsedModel);
					StrongSelf->AppendMessage(Label, Reply);
					if (bSuccess && !ProposedActionJson.IsEmpty())
					{
						StrongSelf->AppendProposedActionCard(ProposedActionJson);
					}
				}
			};

			if (IsInGameThread())
			{
				DeliverOnGameThread();
			}
			else
			{
				AsyncTask(ENamedThreads::GameThread, MoveTemp(DeliverOnGameThread));
			}
		})
	);

	return FReply::Handled();
}

FReply SOmbolixPanel::OnScanReferencesClicked()
{
	if (bIsScanning)
	{
		AppendMessage(TEXT("Sistem"), TEXT("[Hard Reference Bekcisi] Tarama zaten devam ediyor..."));
		return FReply::Handled();
	}

	bIsScanning = true;
	AppendMessage(TEXT("Sistem"), TEXT("[Hard Reference Bekcisi] Parcali tarama baslatildi..."));

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const int32 Threshold = FMath::Max(1, Settings ? Settings->HardReferenceThreshold : 15);

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	ActiveScanHandle = FOmbolixReferenceGuard::ScanHardReferencesAsync(
		Threshold,
		FOnOmbolixRefScanComplete::CreateLambda([WeakSelf, Threshold](const TArray<FOmbolixRefIssue>& Issues)
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->bIsScanning = false;
				StrongSelf->ActiveScanHandle.Reset();
				const FString Report = FOmbolixReferenceGuard::FormatReport(Issues, Threshold);
				StrongSelf->LastProjectContext = Report;
				StrongSelf->AppendReferenceIssues(Issues, Threshold);
			}
		}),
		FOnOmbolixRefScanFailed::CreateLambda([WeakSelf](const FString& Reason)
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->bIsScanning = false;
				StrongSelf->ActiveScanHandle.Reset();
				StrongSelf->AppendMessage(TEXT("Sistem"), Reason);
			}
		})
	);

	if (!ActiveScanHandle.IsValid())
	{
		bIsScanning = false;
	}

	return FReply::Handled();
}

FReply SOmbolixPanel::OnGetSceneSummaryClicked()
{
	ExecuteAndDisplayAction(TEXT("{\"action\":\"get_scene_summary\"}"));
	return FReply::Handled();
}

FReply SOmbolixPanel::OnSpawnTestLightClicked()
{
	ExecuteAndDisplayAction(TEXT("{\"action\":\"spawn_actor\",\"params\":{\"type\":\"PointLight\",\"label\":\"Ombolix_TestLight\",\"location\":{\"x\":0,\"y\":0,\"z\":250}}}"));
	return FReply::Handled();
}

FReply SOmbolixPanel::OnRestartBackendClicked()
{
	const bool bStarted = FOmbolixBackendManager::Get().RestartOwnedBackend();
	if (bStarted)
	{
		AppendMessage(TEXT("Sistem"), TEXT("OmbolixBackend yeniden baslatildi; baglanti kontrol ediliyor..."));
		TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
		FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateLambda([WeakSelf](float DeltaTime) -> bool
			{
				if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
				{
					StrongSelf->RefreshBackendStatus();
				}
				return false;
			}),
			2.0f
		);
	}
	else
	{
		AppendMessage(TEXT("Sistem"), TEXT("OmbolixBackend baslatilamadi. Project Settings -> Plugins -> Ombolix altindan BackendDirectory ve PythonExecutable ayarlarini kontrol edin."));
		RefreshBackendStatus();
	}
	return FReply::Handled();
}

void SOmbolixPanel::RefreshBackendStatus()
{
	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	FOmbolixBackendManager::Get().CheckHealthAsync(
		FOnOmbolixHealthCheck::CreateLambda([WeakSelf](bool bIsHealthy)
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->bBackendOnline = bIsHealthy;
			}
		})
	);
}

FReply SOmbolixPanel::OnRunPerformanceAuditClicked()
{
	if (bIsAuditing)
	{
		AppendMessage(TEXT("Sistem"), TEXT("[Performans Denetimi] Tarama zaten devam ediyor..."));
		return FReply::Handled();
	}

	bIsAuditing = true;
	if (AuditSummaryText.IsValid())
	{
		AuditSummaryText->SetText(FText::FromString(TEXT("Denetim Raporu: VRAM/Texture/StaticMesh ve Blueprint UEdGraph taraniyor...")));
	}
	if (AuditReportBox.IsValid())
	{
		AuditReportBox->ClearChildren();
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	AssetAuditHandle = FOmbolixAssetAuditor::ScanProjectAssetsAsync(
		FOnOmbolixAssetAuditComplete::CreateLambda([WeakSelf](const TArray<FOmbolixAuditFinding>& AssetFindings)
		{
			TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin();
			if (!StrongSelf.IsValid())
			{
				return;
			}
			StrongSelf->AssetAuditHandle.Reset();

			TSharedRef<TArray<FOmbolixAuditFinding>> Combined = MakeShared<TArray<FOmbolixAuditFinding>>(AssetFindings);
			StrongSelf->BlueprintAuditHandle = FOmbolixBlueprintAnalyzer::ScanProjectBlueprintsAsync(
				FOnOmbolixAssetAuditComplete::CreateLambda([WeakSelf, Combined](const TArray<FOmbolixAuditFinding>& BpFindings)
				{
					if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
					{
						Panel->BlueprintAuditHandle.Reset();
						Panel->bIsAuditing = false;
						Combined->Append(BpFindings);
						const TArray<FOmbolixAuditFinding> LevelFindings = FOmbolixLevelAuditor::AuditWorld();
						Combined->Append(LevelFindings);
						const TArray<FOmbolixAuditFinding> PackagingFindings = FOmbolixPackagingAuditor::ScanProjectPackaging();
						Combined->Append(PackagingFindings);
						const TArray<FOmbolixRefChainReport> HeavyChains = FOmbolixReferenceGraph::AnalyzeTopHeavyChains(10);
						Combined->Append(FOmbolixReferenceGraph::ConvertToAuditFindings(HeavyChains));
						Combined->Sort([](const FOmbolixAuditFinding& A, const FOmbolixAuditFinding& B)
						{
							if (A.Severity != B.Severity)
							{
								return static_cast<uint8>(A.Severity) < static_cast<uint8>(B.Severity);
							}
							return A.EstimatedSavingsMB > B.EstimatedSavingsMB;
						});
						Panel->PopulateAuditFindings(*Combined);
					}
				})
			);
		})
	);

	return FReply::Handled();
}

FReply SOmbolixPanel::OnExportAuditReportClicked()
{
	const FOmbolixReportExportResult ExportRes = FOmbolixReportExporter::ExportAuditReport(LastAuditFindings);
	AppendMessage(ExportRes.bSuccess ? TEXT("Rapor [OK]") : TEXT("Rapor [Hata]"), ExportRes.Message);
	return FReply::Handled();
}

FReply SOmbolixPanel::OnFixStaticMeshTicksClicked()
{
	const int32 FixedCount = FOmbolixLevelAuditor::DisableUnnecessaryStaticMeshTicks();
	if (FixedCount > 0)
	{
		AppendMessage(TEXT("LevelAuditor [OK]"),
			FString::Printf(TEXT("%d AStaticMeshActor uzerinde gereksiz bCanEverTick kapatildi [Ctrl+Z ile geri alinabilir]."), FixedCount));
	}
	else
	{
		AppendMessage(TEXT("LevelAuditor"), TEXT("Aktif sahnede gereksiz Tick acik AStaticMeshActor bulunamadi."));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnAnalyzeViewportClicked()
{
	FString Base64Jpeg;
	if (!FOmbolixViewportCapture::CaptureActiveViewportAsBase64(Base64Jpeg, 1024, 75))
	{
		AppendMessage(TEXT("Vision [Hata]"), TEXT("Aktif Level Editor viewport karesi yakalanamadi (viewport acik mi?)."));
		return FReply::Handled();
	}

	FString Prompt = PromptInputBox.IsValid() ? PromptInputBox->GetText().ToString().TrimStartAndEnd() : FString();
	if (Prompt.IsEmpty())
	{
		Prompt = TEXT("Aktif UE5 sahnesini gorsel olarak incele: aydinlatma, kompozisyon ve performans acisindan somut oneriler ver.");
	}
	else if (PromptInputBox.IsValid())
	{
		PromptInputBox->SetText(FText::GetEmpty());
	}

	AppendMessage(TEXT("Sen [Vision]"), FString::Printf(TEXT("%s (Viewport JPEG eklendi: %d KB)"), *Prompt, Base64Jpeg.Len() / 1024));

	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const FString FallbackMode = (Settings && !Settings->DefaultModelMode.IsEmpty()) ? Settings->DefaultModelMode : TEXT("auto");
	const FString ModeStr = SelectedMode.IsValid() ? *SelectedMode : FallbackMode;

	FString CurrentSceneSummary;
	const FOmbolixActionResult SummaryRes = FOmbolixActionExecutor::GetSceneSummary();
	if (SummaryRes.bSuccess)
	{
		CurrentSceneSummary = SummaryRes.DataJson;
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	FOmbolixHttpClient::SendChatRequest(
		Prompt,
		ModeStr,
		LastProjectContext,
		CurrentSceneSummary,
		FOnOmbolixResponse::CreateLambda([WeakSelf](const FString& Reply, const FString& UsedModel, bool bSuccess, const FString& ProposedActionJson)
		{
			auto DeliverOnGameThread = [WeakSelf, Reply, UsedModel, bSuccess, ProposedActionJson]()
			{
				if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
				{
					const FString Label = FString::Printf(TEXT("Ombolix Vision [%s]"), *UsedModel);
					StrongSelf->AppendMessage(Label, Reply);
					if (bSuccess && !ProposedActionJson.IsEmpty())
					{
						StrongSelf->AppendProposedActionCard(ProposedActionJson);
					}
				}
			};

			if (IsInGameThread())
			{
				DeliverOnGameThread();
			}
			else
			{
				AsyncTask(ENamedThreads::GameThread, MoveTemp(DeliverOnGameThread));
			}
		}),
		Base64Jpeg
	);

	return FReply::Handled();
}

void SOmbolixPanel::PopulateAuditFindings(const TArray<FOmbolixAuditFinding>& Findings)
{
	if (!IsInGameThread())
	{
		TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
		AsyncTask(ENamedThreads::GameThread, [WeakSelf, Findings]()
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->PopulateAuditFindings(Findings);
			}
		});
		return;
	}

	int32 CriticalCount = 0;
	int32 WarningCount = 0;
	int32 InfoCount = 0;
	float TotalSavingsMB = 0.0f;

	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++WarningCount; }
		else { ++InfoCount; }
		TotalSavingsMB += F.EstimatedSavingsMB;
	}

	const FOmbolixBenchmarkSnapshot Snap = FOmbolixBenchmarkTracker::BuildSnapshot(Findings);

	LastAuditFindings = Findings;
	TArray<FOmbolixFrameSample> LiveSample;
	LiveSample.Add(FOmbolixRuntimeProfiler::CaptureCurrentFrameSample());
	const FString TelemetryJson = FOmbolixRuntimeProfiler::ExportSummaryJson(FOmbolixRuntimeProfiler::AnalyzeSamples(LiveSample));
	LastProjectContext = FString::Printf(TEXT("{\"audit\":%s,\"telemetry\":%s}"),
		*FOmbolixAssetAuditor::FormatAuditSummaryJson(Findings), *TelemetryJson);

	if (AuditSummaryText.IsValid())
	{
		const FString SummaryLine = FString::Printf(
			TEXT("Denetim Raporu: Skor: %d/100 | %d KRITIK | %d UYARI | %d BILGI | Toplam Tahmini VRAM Tasarrufu: ~%.2f MB"),
			Snap.HealthScore, CriticalCount, WarningCount, InfoCount, TotalSavingsMB);
		AuditSummaryText->SetText(FText::FromString(SummaryLine));
	}

	if (!AuditReportBox.IsValid())
	{
		return;
	}

	AuditReportBox->ClearChildren();

	if (Findings.Num() == 0)
	{
		AuditReportBox->AddSlot()
		.Padding(4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Temiz! /Game altinda kritik VRAM, StaticMesh LOD veya Blueprint Tick sorunu bulunamadi.")))
		];
		return;
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	const int32 MaxDisplay = FMath::Min(25, Findings.Num());

	for (int32 i = 0; i < MaxDisplay; ++i)
	{
		const FOmbolixAuditFinding& Item = Findings[i];
		const FString SevStr = FOmbolixAssetAuditor::SeverityToString(Item.Severity);
		const FLinearColor SevColor = (Item.Severity == EOmbolixAuditSeverity::Critical)
			? FLinearColor(0.97f, 0.44f, 0.44f)
			: (Item.Severity == EOmbolixAuditSeverity::Warning ? FLinearColor(0.98f, 0.80f, 0.25f) : FLinearColor(0.38f, 0.65f, 0.98f));

		const FName PackageName = Item.PackageName;
		const FString RowText = FString::Printf(TEXT("[%s | %s] %s"), *SevStr, *Item.Category, *Item.Summary);

		TSharedRef<SHorizontalBox> RowBox = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SButton)
				.OnClicked_Lambda([PackageName]()
				{
					SOmbolixPanel::FocusAssetInContentBrowser(PackageName);
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.AutoWrapText(true)
					.ColorAndOpacity(FSlateColor(SevColor))
					.Text(FText::FromString(RowText))
				]
			];

		if (Item.bCanAutoOptimizeTexture && Item.TargetMaxTextureSize > 0)
		{
			const FString AssetPath = Item.AssetPath;
			const int32 TargetSize = Item.TargetMaxTextureSize;
			TSharedRef<bool> bOptimized = MakeShared<bool>(false);

			RowBox->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SButton)
				.IsEnabled_Lambda([bOptimized]() { return !(*bOptimized); })
				.Text(FText::FromString(TEXT("Guvenli Optimize Et (Ctrl+Z)")))
				.OnClicked_Lambda([WeakSelf, AssetPath, TargetSize, bOptimized]()
				{
					if (*bOptimized)
					{
						return FReply::Handled();
					}
					*bOptimized = true;
					const FOmbolixTextureOptimizeResult OptRes = FOmbolixAssetAuditor::OptimizeTextureMaxSize(AssetPath, TargetSize);
					if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
					{
						Panel->AppendMessage(OptRes.bSuccess ? TEXT("Optimizasyon [OK]") : TEXT("Optimizasyon [Hata]"), OptRes.Message);
					}
					return FReply::Handled();
				})
			];
		}

		AuditReportBox->AddSlot()
		.Padding(2.f, 2.f)
		[
			RowBox
		];
	}
}

void SOmbolixPanel::ExecuteAndDisplayAction(const FString& ActionJson)
{
	const FOmbolixActionResult Res = FOmbolixActionExecutor::ExecuteActionJson(ActionJson);
	if (Res.bSuccess)
	{
		UE_LOG(LogOmbolix, Log, TEXT("SOmbolixPanel action succeeded: %s"), *Res.Message);
		if (!Res.DataJson.IsEmpty())
		{
			LastProjectContext = Res.DataJson;
		}
		AppendMessage(TEXT("Aksiyon [OK]"), Res.Message);
	}
	else
	{
		UE_LOG(LogOmbolix, Warning, TEXT("SOmbolixPanel action failed: %s"), *Res.Message);
		AppendMessage(TEXT("Aksiyon [Hata]"), Res.Message);
	}
}

void SOmbolixPanel::AppendProposedActionCard(const FString& ActionJson)
{
	if (!IsInGameThread())
	{
		TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
		AsyncTask(ENamedThreads::GameThread, [WeakSelf, ActionJson]()
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->AppendProposedActionCard(ActionJson);
			}
		});
		return;
	}

	if (!ChatHistoryBox.IsValid())
	{
		return;
	}

	FString ActionTitle = TEXT("Bilinmeyen Aksiyon");
	FString ActionSummary;
	TSharedPtr<FJsonObject> ParsedObj;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ActionJson);
	if (FJsonSerializer::Deserialize(Reader, ParsedObj) && ParsedObj.IsValid())
	{
		ParsedObj->TryGetStringField(TEXT("action"), ActionTitle);
		ParsedObj->TryGetStringField(TEXT("summary"), ActionSummary);
	}

	const FString DisplayText = ActionSummary.IsEmpty()
		? FString::Printf(TEXT("[Onerilen Aksiyon]: %s"), *ActionTitle)
		: FString::Printf(TEXT("[Onerilen Aksiyon (%s)]: %s"), *ActionTitle, *ActionSummary);

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	TSharedRef<bool> bActionResolved = MakeShared<bool>(false);

	ChatHistoryBox->AddSlot()
	.Padding(8.f, 6.f)
	[
		SNew(SBorder)
		.Padding(8.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text(FText::FromString(DisplayText))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SButton)
					.IsEnabled_Lambda([bActionResolved]() { return !(*bActionResolved); })
					.Text(FText::FromString(TEXT("Onerilen Aksiyonu Uygula (Ctrl+Z ile Geri Alinabilir)")))
					.OnClicked_Lambda([WeakSelf, ActionJson, bActionResolved]()
					{
						if (*bActionResolved)
						{
							return FReply::Handled();
						}
						*bActionResolved = true;
						if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
						{
							StrongSelf->ExecuteAndDisplayAction(ActionJson);
						}
						return FReply::Handled();
					})
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.IsEnabled_Lambda([bActionResolved]() { return !(*bActionResolved); })
					.Text(FText::FromString(TEXT("Reddet")))
					.OnClicked_Lambda([WeakSelf, bActionResolved]()
					{
						if (*bActionResolved)
						{
							return FReply::Handled();
						}
						*bActionResolved = true;
						if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
						{
							UE_LOG(LogOmbolix, Log, TEXT("Proposed action rejected by user."));
							StrongSelf->AppendMessage(TEXT("Sistem"), TEXT("Onerilen aksiyon kullanici tarafindan reddedildi."));
						}
						return FReply::Handled();
					})
				]
			]
		]
	];

	ChatHistoryBox->ScrollToEnd();
}

void SOmbolixPanel::AppendReferenceIssues(const TArray<FOmbolixRefIssue>& Issues, int32 Threshold)
{
	if (!IsInGameThread())
	{
		TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
		AsyncTask(ENamedThreads::GameThread, [WeakSelf, Issues, Threshold]()
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->AppendReferenceIssues(Issues, Threshold);
			}
		});
		return;
	}

	if (!ChatHistoryBox.IsValid())
	{
		return;
	}

	if (Issues.Num() == 0)
	{
		AppendMessage(TEXT("Sistem"), FOmbolixReferenceGuard::FormatReport(Issues, Threshold));
		return;
	}

	const FString Header = FString::Printf(
		TEXT("[Hard Reference Bekcisi] %d adet yuksek bellek riskli asset bulundu (Esik: %d+). Odaklanmak icin satira tiklayin:"),
		Issues.Num(), Threshold);
	AppendMessage(TEXT("Sistem"), Header);

	const int32 MaxShow = FMath::Min(10, Issues.Num());
	for (int32 i = 0; i < MaxShow; ++i)
	{
		const FOmbolixRefIssue& Item = Issues[i];
		const FName PackageName = Item.AssetPackage;
		const FString Label = FString::Printf(
			TEXT("%d) %s -> %d Hard Reference  [Content Browser'da Goster]"),
			i + 1, *PackageName.ToString(), Item.HardDependencyCount);

		ChatHistoryBox->AddSlot()
		.Padding(12.f, 2.f)
		[
			SNew(SButton)
			.OnClicked_Lambda([PackageName]()
			{
				SOmbolixPanel::FocusAssetInContentBrowser(PackageName);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text(FText::FromString(Label))
			]
		];
	}

	ChatHistoryBox->ScrollToEnd();
}

void SOmbolixPanel::FocusAssetInContentBrowser(FName PackageName)
{
	if (!IsInGameThread() || PackageName.IsNone())
	{
		return;
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Assets;
	AssetRegistryModule.Get().GetAssetsByPackageName(PackageName, Assets);

	if (Assets.Num() == 0)
	{
		UE_LOG(LogOmbolix, Warning, TEXT("ContentBrowser focus skipped: no asset found for package '%s'."), *PackageName.ToString());
		return;
	}

	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	ContentBrowserModule.Get().SyncBrowserToAssets(Assets);
	UE_LOG(LogOmbolix, Log, TEXT("Synced Content Browser to asset package '%s'."), *PackageName.ToString());
}

void SOmbolixPanel::AppendMessage(const FString& Sender, const FString& Message)
{
	if (!IsInGameThread())
	{
		TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
		AsyncTask(ENamedThreads::GameThread, [WeakSelf, Sender, Message]()
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->AppendMessage(Sender, Message);
			}
		});
		return;
	}

	if (!ChatHistoryBox.IsValid())
	{
		return;
	}

	ChatHistoryBox->AddSlot()
	.Padding(0.f, 4.f)
	[
		SNew(STextBlock)
		.AutoWrapText(true)
		.Text(FText::FromString(FString::Printf(TEXT("[%s]: %s"), *Sender, *Message)))
	];

	ChatHistoryBox->ScrollToEnd();
}
