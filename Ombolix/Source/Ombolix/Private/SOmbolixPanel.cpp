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
#include "OmbolixRulesConfig.h"
#include "OmbolixRuntimeProfiler.h"
#include "OmbolixSettings.h"
#include "OmbolixViewportCapture.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Async/Async.h"
#include "ContentBrowserModule.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "IContentBrowserSingleton.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SOmbolixPanel::Construct(const FArguments& InArgs)
{
	ProfileOptions.Add(MakeShared<FString>(TEXT("Indie_Strict")));
	ProfileOptions.Add(MakeShared<FString>(TEXT("PC_AAA")));
	ProfileOptions.Add(MakeShared<FString>(TEXT("Mobile_VR")));
	SelectedProfile = ProfileOptions[0];
	FOmbolixRulesConfig::SetActiveRules(FOmbolixRulesConfig::LoadProfile(*SelectedProfile));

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

	auto MakeTabButton = [WeakSelf](int32 TabIdx, const FString& Label) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonColorAndOpacity_Lambda([WeakSelf, TabIdx]()
			{
				const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
				const bool bSelected = Panel.IsValid() && Panel->ActiveTabIndex == TabIdx;
				return bSelected
					? FSlateColor(FLinearColor(0.0f, 0.55f, 0.70f, 1.0f))
					: FSlateColor(FLinearColor(0.18f, 0.21f, 0.27f, 1.0f));
			})
			.OnClicked_Lambda([WeakSelf, TabIdx]()
			{
				if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
				{
					Panel->ActiveTabIndex = TabIdx;
				}
				return FReply::Handled();
			})
			.ContentPadding(FMargin(10.f, 5.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
			];
	};

	ChildSlot
	[
		SNew(SVerticalBox)

		// Clean Top Navigation Header (fits comfortably in any dock width)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.f, 8.f, 8.f, 4.f)
		[
			SNew(SBorder)
			.Padding(FMargin(8.f, 6.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 12.f, 0.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("OMBOLIX")))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.90f, 1.0f)))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.f, 0.f, 6.f, 0.f)
				[
					MakeTabButton(0, TEXT("1. Denetim (Offline)"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.f, 0.f, 6.f, 0.f)
				[
					MakeTabButton(1, TEXT("2. Onarim & Olcum (Offline)"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.f, 0.f, 10.f, 0.f)
				[
					MakeTabButton(2, TEXT("3. AI & Vision"))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.HAlign(HAlign_Right)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([WeakSelf]()
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
						return FText::FromString(bOnline ? TEXT("AI Backend: Bagli") : TEXT("AI Backend: Kapali (Cevrimdisi Mod)"));
					})
					.ColorAndOpacity_Lambda([WeakSelf]()
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
						return FSlateColor(bOnline ? FLinearColor(0.29f, 0.87f, 0.50f) : FLinearColor(0.98f, 0.80f, 0.25f));
					})
				]
			]
		]

		// Tab Body Switcher
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(8.f, 4.f, 8.f, 8.f)
		[
			SNew(SWidgetSwitcher)
			.WidgetIndex_Lambda([WeakSelf]()
			{
				const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
				return Panel.IsValid() ? Panel->ActiveTabIndex : 0;
			})
			+ SWidgetSwitcher::Slot()
			[
				BuildAuditTab()
			]
			+ SWidgetSwitcher::Slot()
			[
				BuildSolversAndProfilerTab()
			]
			+ SWidgetSwitcher::Slot()
			[
				BuildAiAndVisionTab()
			]
		]
	];

	AppendMessage(TEXT("Ombolix"), TEXT("AI & Vision sekmesi hazir. Denetim (Sekme 1) ve Onarim & Olcum (Sekme 2) backend kapali olsa dahi %100 cevrimdisi calisir."));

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

TSharedRef<SWidget> SOmbolixPanel::BuildAuditTab()
{
	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);

	return SNew(SVerticalBox)

		// Action Controls Row
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 4.f, 0.f, 8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Profil:")))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&ProfileOptions)
				.InitiallySelectedItem(SelectedProfile)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> InOption)
				{
					return SNew(STextBlock).Text(FText::FromString(*InOption));
				})
				.OnSelectionChanged_Lambda([WeakSelf](TSharedPtr<FString> NewSelection, ESelectInfo::Type)
				{
					if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
					{
						Panel->OnProfileSelected(NewSelection);
					}
				})
				[
					SNew(STextBlock)
					.Text_Lambda([WeakSelf]()
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						if (Panel.IsValid() && Panel->SelectedProfile.IsValid())
						{
							return FText::FromString(*Panel->SelectedProfile);
						}
						return FText::FromString(TEXT("Indie_Strict"));
					})
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(SButton)
				.ButtonColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.60f, 0.78f, 1.0f)))
				.ContentPadding(FMargin(14.f, 6.f))
				.OnClicked(this, &SOmbolixPanel::OnRunPerformanceAuditClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Projeyi Tara (Offline Audit)")))
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.ContentPadding(FMargin(10.f, 6.f))
				.OnClicked(this, &SOmbolixPanel::OnExportAuditReportClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Rapor Disa Aktar (HTML / MD / SARIF)")))
				]
			]
		]

		// Health Score & Counters Strip
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(SBorder)
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.f, 0.f, 16.f, 0.f)
					[
						SAssignNew(AuditScoreText, STextBlock)
						.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.90f, 1.0f)))
						.Text(FText::FromString(TEXT("Saglik Skoru: -- / 100")))
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SAssignNew(AuditSummaryText, STextBlock)
						.AutoWrapText(true)
						.Text(FText::FromString(TEXT("Kritik: 0 | Uyari: 0 | Bilgi: 0 | Tahmini VRAM Tasarrufu: 0.00 MB")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 4.f, 0.f, 0.f)
				[
					SAssignNew(AuditStatusText, STextBlock)
					.AutoWrapText(true)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.80f, 0.88f)))
					.Text(FText::FromString(TEXT("Durum: Hazir (%100 Cevrimdisi). Profil secip 'Projeyi Tara (Offline Audit)' butonuna tiklayin.")))
				]
			]
		]

		// Scrollable Findings List
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SBorder)
			.Padding(6.f)
			[
				SAssignNew(AuditReportBox, SScrollBox)
			]
		];
}

TSharedRef<SWidget> SOmbolixPanel::BuildSolversAndProfilerTab()
{
	return SNew(SVerticalBox)

		// Solvers Section
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 4.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.Padding(10.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.90f, 1.0f)))
					.Text(FText::FromString(TEXT("Tek Tikla Guvenli Onaricilar (Her Biri Tek FScopedTransaction / Ctrl+Z)")))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SButton)
					.ContentPadding(FMargin(10.f, 6.f))
					.OnClicked(this, &SOmbolixPanel::OnFixNoMipmapsClicked)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("1. NoMipmaps Dokularini Duzelt (BatchFixTextureMipmaps - Ctrl+Z)")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SButton)
					.ContentPadding(FMargin(10.f, 6.f))
					.OnClicked(this, &SOmbolixPanel::OnFixOverlappingLightsClicked)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("2. Cakisan Movable Isiklari Optimize Et (OptimizeOverlappingMovableLights - Ctrl+Z)")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SButton)
					.ContentPadding(FMargin(10.f, 6.f))
					.OnClicked(this, &SOmbolixPanel::OnFixComplexCollisionsClicked)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("3. Yuksek Poligon Complex Collision Duzelt (FixComplexCollisionToDefault - Ctrl+Z)")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.ContentPadding(FMargin(10.f, 6.f))
					.OnClicked(this, &SOmbolixPanel::OnFixStaticMeshTicksClicked)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("4. Gereksiz StaticMesh Tick Kapat (DisableUnnecessaryStaticMeshTicks - Ctrl+Z)")))
					]
				]
			]
		]

		// Live Solver Output Status
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(SBorder)
			.Padding(10.f)
			[
				SAssignNew(SolverStatusText, STextBlock)
				.AutoWrapText(true)
				.Text(FText::FromString(TEXT("Onarim Durumu: Henuz bir onarici calistirilmadi. Tum onaricilar %100 cevrimdisi ve Ctrl+Z ile geri alinabilir.")))
			]
		]

		// Live Runtime Profiler Section
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.Padding(10.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.90f, 1.0f)))
						.Text(FText::FromString(TEXT("Canli Runtime Telemetri (OmbolixRuntimeProfiler)")))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.60f, 0.78f, 1.0f)))
						.ContentPadding(FMargin(12.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnMeasureFrameTelemetryClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Anlik FPS / Darbogaz Olc")))
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(ProfilerSummaryText, STextBlock)
					.AutoWrapText(true)
					.Text(FText::FromString(TEXT("Olcum: Henuz yapilmadi ('Anlik FPS / Darbogaz Olc' butonuna tiklayin).")))
				]
			]
		];
}

TSharedRef<SWidget> SOmbolixPanel::BuildAiAndVisionTab()
{
	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);

	return SNew(SVerticalBox)

		// Backend Status, Start Button & Daily Budget Row
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 4.f, 0.f, 6.f)
		[
			SNew(SBorder)
			.Padding(8.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.f, 0.f, 10.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([WeakSelf]()
						{
							const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
							const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
							return FText::FromString(bOnline ? TEXT("Durum: Bagli (127.0.0.1:8000)") : TEXT("Durum: Kapali"));
						})
						.ColorAndOpacity_Lambda([WeakSelf]()
						{
							const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
							const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
							return FSlateColor(bOnline ? FLinearColor(0.29f, 0.87f, 0.50f) : FLinearColor(0.97f, 0.44f, 0.44f));
						})
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.f, 0.f, 10.f, 0.f)
					[
						SNew(SButton)
						.OnClicked(this, &SOmbolixPanel::OnRestartBackendClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Backend Baslat / Yeniden Baslat")))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SAssignNew(BudgetStatusText, STextBlock)
						.AutoWrapText(true)
						.Text(FText::FromString(TEXT("Gunluk Butce: Cevrimdisi")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 6.f, 0.f, 0.f)
				[
					SAssignNew(BackendHintText, STextBlock)
					.AutoWrapText(true)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.98f, 0.80f, 0.25f)))
					.Visibility_Lambda([WeakSelf]()
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
						return bOnline ? EVisibility::Collapsed : EVisibility::Visible;
					})
					.Text(FText::FromString(TEXT("Not: AI Backend kapali. Denetim ve Onarim sekmeleri %100 cevrimdisi calisir. AI/Vision icin 'Backend Baslat' butonuna tiklayin veya Project Settings -> Plugins -> Ombolix altindan BackendDirectory yolunu kontrol edin.")))
				]
			]
		]

		// AI Controls Row
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Mod:")))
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
				.OnClicked(this, &SOmbolixPanel::OnAnalyzeViewportClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Sahneyi Gor (Vision)")))
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SButton)
				.OnClicked(this, &SOmbolixPanel::OnGetSceneSummaryClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Sahne Ozeti")))
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.OnClicked(this, &SOmbolixPanel::OnScanReferencesClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Hard Ref Tara")))
				]
			]
		]

		// Chat History + Approval Cards
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(SBorder)
			.Padding(6.f)
			[
				SAssignNew(ChatHistoryBox, SScrollBox)
			]
		]

		// Prompt Input + Send Button
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.f, 0.f, 8.f, 0.f)
			[
				SAssignNew(PromptInputBox, SMultiLineEditableTextBox)
				.HintText(FText::FromString(TEXT("Ombolix AI'a soru sor veya UE5 sahne aksiyonu iste (orn. PointLight ekle, Outliner duzenle)...")))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Bottom)
			[
				SNew(SButton)
				.ContentPadding(FMargin(14.f, 6.f))
				.OnClicked(this, &SOmbolixPanel::OnSendClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Gonder")))
				]
			]
		];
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

void SOmbolixPanel::OnProfileSelected(TSharedPtr<FString> NewProfile)
{
	if (!NewProfile.IsValid())
	{
		return;
	}
	SelectedProfile = NewProfile;
	bool bFound = false;
	const FOmbolixAuditRules Loaded = FOmbolixRulesConfig::LoadProfile(*SelectedProfile, &bFound);
	FOmbolixRulesConfig::SetActiveRules(Loaded);
	if (AuditStatusText.IsValid())
	{
		AuditStatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Aktif Profil: %s (MaxTex=%d, MaxMatExpr=%d, MaxLights=%d, ComplexColTris=%d)%s"),
			**SelectedProfile, Loaded.MaxTextureDimension, Loaded.MaxMaterialInstructions,
			Loaded.MaxAllowedOverlappingLights, Loaded.HighPolyComplexCollisionTris,
			bFound ? TEXT("") : TEXT(" [Varsayilan esikler]"))));
	}
}

FReply SOmbolixPanel::OnRunPerformanceAuditClicked()
{
	if (bIsAuditing)
	{
		if (AuditStatusText.IsValid())
		{
			AuditStatusText->SetText(FText::FromString(TEXT("Durum: Tarama zaten devam ediyor...")));
		}
		return FReply::Handled();
	}

	if (SelectedProfile.IsValid())
	{
		FOmbolixRulesConfig::SetActiveRules(FOmbolixRulesConfig::LoadProfile(*SelectedProfile));
	}

	bIsAuditing = true;
	if (AuditStatusText.IsValid())
	{
		const FString ProfName = SelectedProfile.IsValid() ? *SelectedProfile : TEXT("Indie_Strict");
		AuditStatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Durum: [%s] profiliyle VRAM, StaticMesh, Material, Blueprint, Level, Packaging ve Reference Graph taraniyor..."),
			*ProfName)));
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
						Combined->Append(FOmbolixLevelAuditor::AuditWorld());
						Combined->Append(FOmbolixPackagingAuditor::ScanProjectPackaging());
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
	const FString ReportDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports")));
	const FString SarifPath = FPaths::Combine(ReportDir, TEXT("ombolix_audit.sarif"));
	const bool bSarifOk = FOmbolixReportExporter::ExportSarif(LastAuditFindings, SarifPath);

	const FString StatusMsg = (ExportRes.bSuccess && bSarifOk)
		? FString::Printf(TEXT("Raporlar kaydedildi -> HTML: %s | MD: %s | SARIF: %s"),
			*ExportRes.HtmlPath, *ExportRes.MarkdownPath, *SarifPath)
		: FString::Printf(TEXT("Rapor disa aktarma uyarisi: %s (SARIF=%d)"), *ExportRes.Message, bSarifOk ? 1 : 0);

	if (AuditStatusText.IsValid())
	{
		AuditStatusText->SetText(FText::FromString(StatusMsg));
	}
	AppendMessage((ExportRes.bSuccess && bSarifOk) ? TEXT("Rapor [OK]") : TEXT("Rapor [Hata]"), StatusMsg);
	return FReply::Handled();
}

FReply SOmbolixPanel::OnFixNoMipmapsClicked()
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		if (SolverStatusText.IsValid())
		{
			SolverStatusText->SetText(FText::FromString(TEXT("Onarim: AssetRegistry hala yukleniyor, birkac saniye sonra tekrar deneyin.")));
		}
		return FReply::Handled();
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<UTexture2D*> CandidateTextures;
	const int32 Limit = FMath::Min(Assets.Num(), 300);
	for (int32 i = 0; i < Limit; ++i)
	{
		if (UTexture2D* Tex = Cast<UTexture2D>(Assets[i].GetAsset()))
		{
			if (Tex->LODGroup != TEXTUREGROUP_UI && Tex->MipGenSettings == TMGS_NoMipmaps)
			{
				CandidateTextures.Add(Tex);
			}
		}
	}

	const int32 FixedCount = FOmbolixAssetAuditor::BatchFixTextureMipmaps(CandidateTextures);
	const FString Msg = (FixedCount > 0)
		? FString::Printf(TEXT("[OK] %d adet NoMipmaps dokusu TMGS_FromTextureGroup yapildi (Tek Ctrl+Z ile geri alinabilir)."), FixedCount)
		: TEXT("[Temiz] /Game altinda TMGS_NoMipmaps acik dunya dokusu bulunamadi (0 oge degisti).");

	if (SolverStatusText.IsValid())
	{
		SolverStatusText->SetText(FText::FromString(Msg));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnFixOverlappingLightsClicked()
{
	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	const int32 OptimizedCount = FOmbolixLevelAuditor::OptimizeOverlappingMovableLights(nullptr, Rules.MaxAllowedOverlappingLights);
	const FString Msg = (OptimizedCount > 0)
		? FString::Printf(TEXT("[OK] %d cakisan Movable isigin CastShadows bayragi kapatildi (Sinir=%d, Tek Ctrl+Z ile geri alinabilir)."),
			OptimizedCount, Rules.MaxAllowedOverlappingLights)
		: FString::Printf(TEXT("[Temiz] Aktif sahnede %d uzeri cakisan golgeli Movable isik bulunamadi (0 isik degisti)."),
			Rules.MaxAllowedOverlappingLights);

	if (SolverStatusText.IsValid())
	{
		SolverStatusText->SetText(FText::FromString(Msg));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnFixComplexCollisionsClicked()
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
	if (AssetRegistry.IsLoadingAssets())
	{
		if (SolverStatusText.IsValid())
		{
			SolverStatusText->SetText(FText::FromString(TEXT("Onarim: AssetRegistry hala yukleniyor, birkac saniye sonra tekrar deneyin.")));
		}
		return FReply::Handled();
	}

	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	FARFilter Filter;
	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AssetRegistry.GetAssets(Filter, Assets);

	TArray<UStaticMesh*> Targets;
	const int32 Limit = FMath::Min(Assets.Num(), 250);
	for (int32 i = 0; i < Limit; ++i)
	{
		UStaticMesh* Mesh = Cast<UStaticMesh>(Assets[i].GetAsset());
		if (!IsValid(Mesh) || !IsValid(Mesh->GetBodySetup()))
		{
			continue;
		}
		const FStaticMeshRenderData* RenderData = Mesh->GetRenderData();
		const int32 Tris = (RenderData && RenderData->LODResources.Num() > 0) ? RenderData->LODResources[0].GetNumTriangles() : 0;
		if (Mesh->GetBodySetup()->CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple &&
			Tris > Rules.HighPolyComplexCollisionTris)
		{
			Targets.Add(Mesh);
		}
	}

	const int32 FixedCount = FOmbolixPackagingAuditor::FixComplexCollisionToDefaultForMeshes(Targets);
	const FString Msg = (FixedCount > 0)
		? FString::Printf(TEXT("[OK] %d yuksek poligonlu StaticMesh (>%d ucgen) CTF_UseDefault yapildi (Tek Ctrl+Z ile geri alinabilir)."),
			FixedCount, Rules.HighPolyComplexCollisionTris)
		: FString::Printf(TEXT("[Temiz] >%d ucgenli CTF_UseComplexAsSimple StaticMesh bulunamadi (0 mesh degisti)."),
			Rules.HighPolyComplexCollisionTris);

	if (SolverStatusText.IsValid())
	{
		SolverStatusText->SetText(FText::FromString(Msg));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnFixStaticMeshTicksClicked()
{
	const int32 FixedCount = FOmbolixLevelAuditor::DisableUnnecessaryStaticMeshTicks();
	const FString Msg = (FixedCount > 0)
		? FString::Printf(TEXT("[OK] %d AStaticMeshActor uzerinde gereksiz bCanEverTick kapatildi (Tek Ctrl+Z ile geri alinabilir)."), FixedCount)
		: TEXT("[Temiz] Aktif sahnede gereksiz Tick acik AStaticMeshActor bulunamadi (0 aktor degisti).");

	if (SolverStatusText.IsValid())
	{
		SolverStatusText->SetText(FText::FromString(Msg));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnMeasureFrameTelemetryClicked()
{
	const FOmbolixFrameSample Sample = FOmbolixRuntimeProfiler::CaptureCurrentFrameSample();
	TArray<FOmbolixFrameSample> Samples;
	Samples.Add(Sample);
	const FOmbolixProfileSummary Summary = FOmbolixRuntimeProfiler::AnalyzeSamples(Samples);

	if (ProfilerSummaryText.IsValid())
	{
		const FString Line = FString::Printf(
			TEXT("FPS: %.1f | Frame: %.2f ms (GT: %.2f ms | RT: %.2f ms | GPU: %.2f ms) | Darbogaz: %s | TexturePool: %.0f MB"),
			Summary.AvgFps, Sample.FrameTimeMs, Sample.GameThreadMs, Sample.RenderThreadMs,
			Sample.GpuTimeMs, *Summary.BottleneckType, Summary.TexturePoolMB);
		ProfilerSummaryText->SetText(FText::FromString(Line));
	}
	return FReply::Handled();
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

	if (!bBackendOnline)
	{
		AppendMessage(TEXT("AI Backend [Kapali]"),
			TEXT("Lokal AI sunucusu (127.0.0.1:8000) su an kapali. Yukaridaki 'Backend Baslat' butonuna tiklayin. Denetim ve Onarim sekmeleri cevrimdisi calismaya devam eder."));
		RefreshBackendStatus();
		return FReply::Handled();
	}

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
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				const FString Label = FString::Printf(TEXT("Ombolix [%s]"), *UsedModel);
				StrongSelf->AppendMessage(Label, Reply);
				if (bSuccess && !ProposedActionJson.IsEmpty())
				{
					StrongSelf->AppendProposedActionCard(ProposedActionJson);
				}
				StrongSelf->RefreshBackendStatus();
			}
		})
	);

	return FReply::Handled();
}

FReply SOmbolixPanel::OnAnalyzeViewportClicked()
{
	if (!bBackendOnline)
	{
		AppendMessage(TEXT("Vision [Backend Kapali]"),
			TEXT("Viewport Vision icin lokal AI Backend'in acik olmasi gerekir. Yukaridaki 'Backend Baslat' butonuna tiklayin."));
		RefreshBackendStatus();
		return FReply::Handled();
	}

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

	AppendMessage(TEXT("Sen [Vision]"), FString::Printf(TEXT("%s (Viewport JPEG: %d KB)"), *Prompt, Base64Jpeg.Len() / 1024));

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
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				const FString Label = FString::Printf(TEXT("Ombolix Vision [%s]"), *UsedModel);
				StrongSelf->AppendMessage(Label, Reply);
				if (bSuccess && !ProposedActionJson.IsEmpty())
				{
					StrongSelf->AppendProposedActionCard(ProposedActionJson);
				}
				StrongSelf->RefreshBackendStatus();
			}
		}),
		Base64Jpeg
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

FReply SOmbolixPanel::OnRestartBackendClicked()
{
	const bool bStarted = FOmbolixBackendManager::Get().RestartOwnedBackend();
	if (bStarted)
	{
		AppendMessage(TEXT("Sistem"), TEXT("OmbolixBackend baslatildi; baglanti 2 saniye icinde dogrulaniyor..."));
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
		const FString& Err = FOmbolixBackendManager::Get().GetLastErrorMessage();
		const FString Msg = Err.IsEmpty()
			? TEXT("OmbolixBackend baslatilamadi. Project Settings -> Plugins -> Ombolix altindan BackendDirectory ve PythonExecutable ayarlarini kontrol edin.")
			: Err;
		AppendMessage(TEXT("Sistem [Hata]"), Msg);
		if (BackendHintText.IsValid())
		{
			BackendHintText->SetText(FText::FromString(Msg));
		}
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
				if (bIsHealthy)
				{
					FOmbolixBackendManager::Get().FetchBudgetAsync(
						FOnOmbolixBudgetCheck::CreateLambda([WeakSelf](bool bOk, const FString& BudgetSummary)
						{
							if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
							{
								if (Panel->BudgetStatusText.IsValid())
								{
									Panel->BudgetStatusText->SetText(FText::FromString(BudgetSummary));
								}
							}
						})
					);
				}
				else if (StrongSelf->BudgetStatusText.IsValid())
				{
					StrongSelf->BudgetStatusText->SetText(FText::FromString(TEXT("Gunluk Butce: Cevrimdisi")));
				}
			}
		})
	);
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

	const FOmbolixBenchmarkSnapshot Snap = FOmbolixBenchmarkTracker::BuildSnapshot(Findings);

	LastAuditFindings = Findings;
	TArray<FOmbolixFrameSample> LiveSample;
	LiveSample.Add(FOmbolixRuntimeProfiler::CaptureCurrentFrameSample());
	const FString TelemetryJson = FOmbolixRuntimeProfiler::ExportSummaryJson(FOmbolixRuntimeProfiler::AnalyzeSamples(LiveSample));
	LastProjectContext = FString::Printf(TEXT("{\"audit\":%s,\"telemetry\":%s}"),
		*FOmbolixAssetAuditor::FormatAuditSummaryJson(Findings), *TelemetryJson);

	if (AuditScoreText.IsValid())
	{
		const FLinearColor ScoreColor = (Snap.HealthScore >= 80)
			? FLinearColor(0.29f, 0.87f, 0.50f)
			: (Snap.HealthScore >= 50 ? FLinearColor(0.98f, 0.80f, 0.25f) : FLinearColor(0.97f, 0.44f, 0.44f));
		AuditScoreText->SetColorAndOpacity(FSlateColor(ScoreColor));
		AuditScoreText->SetText(FText::FromString(FString::Printf(TEXT("Saglik Skoru: %d / 100"), Snap.HealthScore)));
	}

	if (AuditSummaryText.IsValid())
	{
		AuditSummaryText->SetText(FText::FromString(FString::Printf(
			TEXT("Kritik: %d | Uyari: %d | Bilgi: %d | Tahmini VRAM Tasarrufu: ~%.2f MB"),
			Snap.CriticalCount, Snap.WarningCount, Snap.InfoCount, Snap.EstimatedPotentialSavingsMB)));
	}

	if (AuditStatusText.IsValid())
	{
		const FString ProfName = SelectedProfile.IsValid() ? *SelectedProfile : TEXT("Indie_Strict");
		AuditStatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Durum: Tarama tamamlandi (Profil: %s | Toplam Bulgu: %d). Satira tiklayarak Content Browser'da odaklanabilirsiniz."),
			*ProfName, Findings.Num())));
	}

	if (!AuditReportBox.IsValid())
	{
		return;
	}

	AuditReportBox->ClearChildren();

	if (Findings.Num() == 0)
	{
		AuditReportBox->AddSlot()
		.Padding(6.f)
		[
			SNew(STextBlock)
			.ColorAndOpacity(FSlateColor(FLinearColor(0.29f, 0.87f, 0.50f)))
			.Text(FText::FromString(TEXT("Temiz! Secili profil esiklerine gore /Game ve aktif sahnede sorun bulunamadi.")))
		];
		return;
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	const int32 MaxDisplay = FMath::Min(50, Findings.Num());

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
				.Text(FText::FromString(TEXT("Optimize Et (Ctrl+Z)")))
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
						if (Panel->AuditStatusText.IsValid())
						{
							Panel->AuditStatusText->SetText(FText::FromString(OptRes.Message));
						}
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

	const FString FullText = FString::Printf(TEXT("[%s]: %s"), *Sender, *Message);
	ChatHistoryBox->AddSlot()
	.Padding(6.f, 4.f)
	[
		SNew(STextBlock)
		.AutoWrapText(true)
		.Text(FText::FromString(FullText))
	];
	ChatHistoryBox->ScrollToEnd();
}
