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
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "ContentBrowserModule.h"
#include "Dom/JsonObject.h"
#include "IContentBrowserSingleton.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

namespace OmbolixColors
{
	static FLinearColor Hex(uint8 R, uint8 G, uint8 B, uint8 A = 255)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B, A));
	}

	static const FLinearColor BgCanvas()      { return Hex(0x0B, 0x0E, 0x14); }
	static const FLinearColor HeaderBar()     { return Hex(0x10, 0x15, 0x20); }
	static const FLinearColor Card()          { return Hex(0x13, 0x19, 0x26); }
	static const FLinearColor SubCard()       { return Hex(0x18, 0x20, 0x30); }
	static const FLinearColor BorderSubtle()  { return Hex(0x24, 0x30, 0x44); }
	static const FLinearColor CyanAccent()    { return Hex(0x00, 0xE5, 0xFF); }
	static const FLinearColor CyanButton()    { return Hex(0x00, 0x8F, 0xA8); }
	static const FLinearColor TextPrimary()   { return Hex(0xEC, 0xF2, 0xF8); }
	static const FLinearColor TextMuted()     { return Hex(0x8E, 0x9E, 0xB5); }
	static const FLinearColor CritRed()       { return Hex(0xF8, 0x71, 0x71); }
	static const FLinearColor WarnAmber()     { return Hex(0xFB, 0xBF, 0x24); }
	static const FLinearColor InfoBlue()      { return Hex(0x38, 0xBD, 0xF8); }
	static const FLinearColor OkGreen()       { return Hex(0x4A, 0xDE, 0x80); }
}

void SOmbolixPanel::InitThemeBrushes()
{
	BgCanvasBrush      = MakeUnique<FSlateColorBrush>(OmbolixColors::BgCanvas());
	HeaderBarBrush     = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::HeaderBar(), 8.0f, OmbolixColors::Hex(0x1E, 0x29, 0x3B), 1.0f);
	CardBrush          = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Card(), 8.0f, OmbolixColors::BorderSubtle(), 1.0f);
	SubCardBrush       = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::SubCard(), 6.0f, OmbolixColors::Hex(0x2B, 0x38, 0x4F), 1.0f);
	RowEvenBrush       = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x14, 0x1B, 0x29), 6.0f, OmbolixColors::Hex(0x20, 0x2B, 0x3D), 1.0f);
	RowOddBrush        = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x17, 0x1F, 0x30), 6.0f, OmbolixColors::Hex(0x23, 0x30, 0x45), 1.0f);
	PillCritBrush      = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x3B, 0x15, 0x1D), 4.0f, OmbolixColors::Hex(0xEF, 0x44, 0x44), 1.0f);
	PillWarnBrush      = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x36, 0x26, 0x10), 4.0f, OmbolixColors::Hex(0xF5, 0x9E, 0x0B), 1.0f);
	PillInfoBrush      = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x10, 0x28, 0x3B), 4.0f, OmbolixColors::Hex(0x38, 0xBD, 0xF8), 1.0f);
	PillOkBrush        = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x10, 0x2C, 0x1E), 4.0f, OmbolixColors::Hex(0x22, 0xC5, 0x5E), 1.0f);
	PillAccentBrush    = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x0B, 0x2E, 0x38), 4.0f, OmbolixColors::CyanAccent(), 1.0f);
	WarningBannerBrush = MakeUnique<FSlateRoundedBoxBrush>(OmbolixColors::Hex(0x2E, 0x22, 0x0D), 6.0f, OmbolixColors::Hex(0xF5, 0x9E, 0x0B), 1.0f);
}

void SOmbolixPanel::Construct(const FArguments& InArgs)
{
	InitThemeBrushes();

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
					? FSlateColor(OmbolixColors::CyanButton())
					: FSlateColor(OmbolixColors::Hex(0x1C, 0x24, 0x34));
			})
			.OnClicked_Lambda([WeakSelf, TabIdx]()
			{
				if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
				{
					Panel->ActiveTabIndex = TabIdx;
				}
				return FReply::Handled();
			})
			.ContentPadding(FMargin(12.f, 6.f))
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
				.Text(FText::FromString(Label))
			];
	};

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(BgCanvasBrush.Get())
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)

			// Studio Top Navigation Header (wraps cleanly on narrow docks — zero clipping)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(SBorder)
				.BorderImage(HeaderBarBrush.Get())
				.Padding(FMargin(12.f, 8.f))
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
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
							.ColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
							.Text(FText::FromString(TEXT("OMBOLIX")))
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SBorder)
							.BorderImage(PillAccentBrush.Get())
							.Padding(FMargin(6.f, 2.f))
							[
								SNew(STextBlock)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
								.ColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
								.Text(FText::FromString(TEXT("STUDIO ENGINE • UE 5.8")))
							]
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						.HAlign(HAlign_Right)
						.VAlign(VAlign_Center)
						[
							SNew(SBorder)
							.BorderImage_Lambda([WeakSelf]()
							{
								const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
								const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
								return (Panel.IsValid() && bOnline) ? Panel->PillOkBrush.Get() : (Panel.IsValid() ? Panel->PillWarnBrush.Get() : nullptr);
							})
							.Padding(FMargin(8.f, 3.f))
							[
								SNew(STextBlock)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
								.Text_Lambda([WeakSelf]()
								{
									const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
									const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
									return FText::FromString(bOnline ? TEXT("AI BACKEND: BAGLI") : TEXT("CEVRIMDISI MOD (AI KAPALI)"));
								})
								.ColorAndOpacity_Lambda([WeakSelf]()
								{
									const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
									const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
									return FSlateColor(bOnline ? OmbolixColors::OkGreen() : OmbolixColors::WarnAmber());
								})
							]
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.f, 8.f, 0.f, 0.f)
					[
						SNew(SWrapBox)
						.UseAllottedSize(true)
						.InnerSlotPadding(FVector2D(6.f, 6.f))
						+ SWrapBox::Slot()
						[
							MakeTabButton(0, TEXT("1. Denetim (Offline)"))
						]
						+ SWrapBox::Slot()
						[
							MakeTabButton(1, TEXT("2. Onarim & Min-Cut (Offline)"))
						]
						+ SWrapBox::Slot()
						[
							MakeTabButton(2, TEXT("3. Canli Profil (60 Kare)"))
						]
						+ SWrapBox::Slot()
						[
							MakeTabButton(3, TEXT("4. AI & Vision"))
						]
					]
				]
			]

			// Main Tab Body
			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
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
					BuildSolversAndMinCutTab()
				]
				+ SWidgetSwitcher::Slot()
				[
					BuildLiveProfilerTab()
				]
				+ SWidgetSwitcher::Slot()
				[
					BuildAiAndVisionTab()
				]
			]
		]
	];

	AppendMessage(TEXT("Ombolix"), TEXT("AI & Vision sekmesi hazir. Denetim (Sekme 1), Onarim & Min-Cut (Sekme 2) ve Canli 60-Kare Profil (Sekme 3) backend kapali olsa dahi %100 cevrimdisi calisir."));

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

	auto MakeKpiCard = [this](const FString& Caption, TSharedPtr<STextBlock>& OutValueWidget, const FString& InitialVal, FLinearColor ValueColor) -> TSharedRef<SWidget>
	{
		return SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(FMargin(12.f, 10.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
					.Text(FText::FromString(Caption))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 4.f, 0.f, 0.f)
				[
					SAssignNew(OutValueWidget, STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
					.ColorAndOpacity(FSlateColor(ValueColor))
					.Text(FText::FromString(InitialVal))
				]
			];
	};

	auto MakeFilterChip = [WeakSelf](const FString& FilterKey, const FString& Label) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonColorAndOpacity_Lambda([WeakSelf, FilterKey]()
			{
				const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
				const bool bActive = Panel.IsValid() && Panel->ActiveCategoryFilter.Equals(FilterKey);
				return bActive
					? FSlateColor(OmbolixColors::CyanButton())
					: FSlateColor(OmbolixColors::Hex(0x1C, 0x24, 0x34));
			})
			.ContentPadding(FMargin(8.f, 3.f))
			.OnClicked_Lambda([WeakSelf, FilterKey]()
			{
				if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
				{
					Panel->SetCategoryFilter(FilterKey);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
				.Text(FText::FromString(Label))
			];
	};

	return SNew(SVerticalBox)

		// Top 4 KPI Dashboard Cards
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				MakeKpiCard(TEXT("SAGLIK SKORU"), AuditScoreText, TEXT("-- / 100"), OmbolixColors::CyanAccent())
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.2f)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				MakeKpiCard(TEXT("KRITIK / UYARI / BILGI"), AuditCountsText, TEXT("0 / 0 / 0"), OmbolixColors::TextPrimary())
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				MakeKpiCard(TEXT("GPU VRAM TASARRUFU"), AuditVramText, TEXT("0.00 MB"), OmbolixColors::OkGreen())
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				MakeKpiCard(TEXT("EN BUYUK MIN-CUT"), AuditMinCutKpiText, TEXT("-- MB"), OmbolixColors::InfoBlue())
			]
		]

		// Action Controls + Live Progress Card
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(FMargin(10.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SWrapBox)
					.UseAllottedSize(true)
					.InnerSlotPadding(FVector2D(8.f, 6.f))
					+ SWrapBox::Slot()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
						.Text(FText::FromString(TEXT("Profil:")))
					]
					+ SWrapBox::Slot()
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
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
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
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
						.ContentPadding(FMargin(14.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnRunPerformanceAuditClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("Tam Proje Tara (Offline — Limitsiz)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnExportAuditReportClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("Rapor Disa Aktar (HTML / MD / SARIF)")))
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 6.f, 0.f, 0.f)
				[
					SAssignNew(AuditProgressBar, SProgressBar)
					.FillColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
					.Percent_Lambda([WeakSelf]() -> TOptional<float>
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						return Panel.IsValid() ? Panel->AuditProgress01 : 0.0f;
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 5.f, 0.f, 0.f)
				[
					SAssignNew(AuditStatusText, STextBlock)
					.AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
					.Text(FText::FromString(TEXT("Durum: Hazir (%100 Cevrimdisi, limitsiz /Game taramasi). Profil secip 'Tam Proje Tara' butonuna tiklayin.")))
				]
			]
		]

		// Search & Category Filter Bar
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(SBorder)
			.BorderImage(SubCardBrush.Get())
			.Padding(FMargin(8.f, 6.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(0.f, 0.f, 8.f, 0.f)
					[
						SNew(SSearchBox)
						.HintText(FText::FromString(TEXT("Asset adi, kategori veya yol ara (orn. SmokeSwirl, Mannequin, Tick)...")))
						.OnTextChanged(this, &SOmbolixPanel::OnSearchTextChanged)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SAssignNew(FilteredCountText, STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
						.Text(FText::FromString(TEXT("Gosterilen: 0 / 0")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 6.f, 0.f, 0.f)
				[
					SNew(SWrapBox)
					.UseAllottedSize(true)
					.InnerSlotPadding(FVector2D(5.f, 4.f))
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("ALL"), TEXT("Tumu")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("CRITICAL"), TEXT("Sadece Kritik")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("Texture"), TEXT("Texture")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("Material"), TEXT("Material")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("Blueprint"), TEXT("Blueprint")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("Physics"), TEXT("Physics / Pack")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("Reference"), TEXT("RefGraph")) ]
					+ SWrapBox::Slot() [ MakeFilterChip(TEXT("Level"), TEXT("Lighting / Tick")) ]
				]
			]
		]

		// Virtualized SListView Findings Table (60 FPS even with 1,000+ findings)
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(6.f)
			[
				SAssignNew(FindingsListView, SListView<TSharedPtr<FOmbolixAuditFinding>>)
				.ListItemsSource(&FilteredFindings)
				.SelectionMode(ESelectionMode::None)
				.OnGenerateRow(this, &SOmbolixPanel::OnGenerateFindingRow)
			]
		];
}

TSharedRef<SWidget> SOmbolixPanel::BuildSolversAndMinCutTab()
{
	return SNew(SScrollBox)

		// Dry-Run Diff Preview Card (Zero Mutation)
		+ SScrollBox::Slot()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
						.ColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
						.Text(FText::FromString(TEXT("Degisiklik Onizleme (Dry-Run Diff — Hicbir Asset'e Dokunmaz)")))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
						.ContentPadding(FMargin(12.f, 5.f))
						.OnClicked(this, &SOmbolixPanel::OnDryRunPreviewClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("Tum /Game Hedeflerini Onizle")))
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(DryRunPreviewText, STextBlock)
					.AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
					.Text(FText::FromString(TEXT("Hicbir onariciyi calistirmadan once kac doku, mesh veya isigin etkilenecegini ve tam GPU VRAM kazancini gormek icin 'Tum /Game Hedeflerini Onizle' butonuna tiklayin.")))
				]
			]
		]

		// 5 Zero-Cap Single-FScopedTransaction Solvers
		+ SScrollBox::Slot()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
					.ColorAndOpacity(FSlateColor(OmbolixColors::OkGreen()))
					.Text(FText::FromString(TEXT("Tek Tikla Guvenli Onaricilar (Limitsiz /Game + Tek FScopedTransaction / Ctrl+Z)")))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SWrapBox)
					.UseAllottedSize(true)
					.InnerSlotPadding(FVector2D(8.f, 6.f))
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnFixNoMipmapsClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("1. Tum NoMipmaps Dokularini Duzelt (Ctrl+Z)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnBatchOptimizeOversizedClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("2. Profil Ustundeki Tum Dokulari Toplu Optimize Et (Ctrl+Z)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnFixOverlappingLightsClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("3. Cakisan Movable Isiklari Optimize Et (Ctrl+Z)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnFixComplexCollisionsClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("4. Yuksek Poligon Complex Collision Duzelt (Ctrl+Z)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnFixStaticMeshTicksClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("5. Gereksiz StaticMesh Tick Kapat (Ctrl+Z)")))
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 6.f, 0.f, 0.f)
				[
					SNew(SBorder)
					.BorderImage(SubCardBrush.Get())
					.Padding(8.f)
					[
						SAssignNew(SolverStatusText, STextBlock)
						.AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(TEXT("Onarim Durumu: Hazir. Tum onaricilar %100 cevrimdisi, limitsiz /Game taramali ve tek Ctrl+Z ile geri alinabilir.")))
					]
				]
			]
		]

		// Reference Graph Min-Cut Impact Simulator (Unique capability beyond UE5 Size Map)
		+ SScrollBox::Slot()
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
						.ColorAndOpacity(FSlateColor(OmbolixColors::InfoBlue()))
						.Text(FText::FromString(TEXT("Referans Zinciri Min-Cut Etki Simulatoru (Hangi Tek HardRef Koparilirsa Kac MB Duser?)")))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
						.ContentPadding(FMargin(12.f, 5.f))
						.OnClicked(this, &SOmbolixPanel::OnRunMinCutAnalysisClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("Min-Cut Analizi Calistir")))
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SBox)
					.MinDesiredHeight(180.f)
					.MaxDesiredHeight(320.f)
					[
						SNew(SBorder)
						.BorderImage(SubCardBrush.Get())
						.Padding(6.f)
						[
							SAssignNew(MinCutResultsBox, SScrollBox)
							+ SScrollBox::Slot()
							.Padding(4.f)
							[
								SNew(STextBlock)
								.AutoWrapText(true)
								.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
								.Text(FText::FromString(TEXT("Min-Cut analizi, ortak elmas (diamond) yollarini hesaba katarak yalnizca tek bir Hard Reference baglantisini TSoftObjectPtr/TSoftClassPtr yaptiginizda acilis yukunden net kac MB dusecegini hesaplar.")))
							]
						]
					]
				]
			]
		];
}

TSharedRef<SWidget> SOmbolixPanel::BuildLiveProfilerTab()
{
	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);

	return SNew(SVerticalBox)

		// Controls & Progress Card
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 8.f)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
					.ColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
					.Text(FText::FromString(TEXT("Canli 60-Kare Before / After GPU & CPU Darbogaz Olcumu")))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SWrapBox)
					.UseAllottedSize(true)
					.InnerSlotPadding(FVector2D(8.f, 6.f))
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
						.ContentPadding(FMargin(12.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnCaptureBeforeProfileClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("1. 60 Kare Olc (Before / Optimizasyon Oncesi)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x16, 0x65, 0x34)))
						.ContentPadding(FMargin(12.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnCaptureAfterProfileClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("2. 60 Kare Olc (After / Optimizasyon Sonrasi)")))
						]
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
						.ContentPadding(FMargin(10.f, 6.f))
						.OnClicked(this, &SOmbolixPanel::OnMeasureInstantFrameClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("Anlik 1 Kare Olc")))
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 8.f, 0.f, 0.f)
				[
					SAssignNew(ProfilerProgressBar, SProgressBar)
					.FillColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
					.Percent_Lambda([WeakSelf]() -> TOptional<float>
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						return Panel.IsValid() ? Panel->ProfilerProgress01 : 0.0f;
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 6.f, 0.f, 0.f)
				[
					SAssignNew(ProfilerInstantText, STextBlock)
					.AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
					.Text(FText::FromString(TEXT("Not: En dogru GPU/GameThread ms verisi icin aktif Viewport'ta 'stat unit' acik olabilir veya normal Editör/PIE akisinda 60 kare olcum alabilirsiniz.")))
				]
			]
		]

		// Side-by-Side Before vs After Cards
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SBorder)
				.BorderImage(CardBrush.Get())
				.Padding(12.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::WarnAmber()))
						.Text(FText::FromString(TEXT("BEFORE (OPTIMIZASYON ONCESI)")))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.f, 6.f, 0.f, 0.f)
					[
						SAssignNew(ProfilerBeforeText, STextBlock)
						.AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(TEXT("Henuz olculmedi.")))
					]
				]
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNew(SBorder)
				.BorderImage(CardBrush.Get())
				.Padding(12.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::OkGreen()))
						.Text(FText::FromString(TEXT("AFTER (OPTIMIZASYON SONRASI)")))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.f, 6.f, 0.f, 0.f)
					[
						SAssignNew(ProfilerAfterText, STextBlock)
						.AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(TEXT("Henuz olculmedi.")))
					]
				]
			]
		]

		// Delta Summary Card
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(SubCardBrush.Get())
			.Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
					.Text(FText::FromString(TEXT("NET OLCULMUS PERFORMANS FARKI (BEFORE -> AFTER)")))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 6.f, 0.f, 0.f)
				[
					SAssignNew(ProfilerDeltaText, STextBlock)
					.AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
					.Text(FText::FromString(TEXT("Karsilastirma icin hem Before hem After 60-kare olcumunu calistirin.")))
				]
			]
		];
}

TSharedRef<SWidget> SOmbolixPanel::BuildAiAndVisionTab()
{
	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);

	return SNew(SVerticalBox)

		// Backend Status, Start Button & Daily Budget Card
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(10.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SWrapBox)
					.UseAllottedSize(true)
					.InnerSlotPadding(FVector2D(10.f, 6.f))
					+ SWrapBox::Slot()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.Text_Lambda([WeakSelf]()
						{
							const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
							const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
							return FText::FromString(bOnline ? TEXT("Lokal Sunucu: Bagli (127.0.0.1:8000)") : TEXT("Lokal Sunucu: Kapali"));
						})
						.ColorAndOpacity_Lambda([WeakSelf]()
						{
							const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
							const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
							return FSlateColor(bOnline ? OmbolixColors::OkGreen() : OmbolixColors::CritRed());
						})
					]
					+ SWrapBox::Slot()
					[
						SNew(SButton)
						.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
						.ContentPadding(FMargin(10.f, 5.f))
						.OnClicked(this, &SOmbolixPanel::OnRestartBackendClicked)
						[
							SNew(STextBlock)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
							.Text(FText::FromString(TEXT("Backend Baslat / Yeniden Baslat")))
						]
					]
					+ SWrapBox::Slot()
					.VAlign(VAlign_Center)
					[
						SAssignNew(BudgetStatusText, STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
						.Text(FText::FromString(TEXT("Gunluk Butce: Cevrimdisi")))
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(SBorder)
					.BorderImage(WarningBannerBrush.Get())
					.Padding(8.f)
					.Visibility_Lambda([WeakSelf]()
					{
						const TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin();
						const bool bOnline = Panel.IsValid() && Panel->bBackendOnline;
						return bOnline ? EVisibility::Collapsed : EVisibility::Visible;
					})
					[
						SAssignNew(BackendHintText, STextBlock)
						.AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::WarnAmber()))
						.Text(FText::FromString(TEXT("Not: AI Backend kapali. Denetim, Onarim & Min-Cut ve Canli Profil sekmeleri %100 cevrimdisi calisir. AI/Vision icin 'Backend Baslat' butonuna tiklayin veya Project Settings -> Plugins -> Ombolix altindan BackendDirectory yolunu kontrol edin.")))
					]
				]
			]
		]

		// AI Controls Row
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SWrapBox)
			.UseAllottedSize(true)
			.InnerSlotPadding(FVector2D(8.f, 6.f))
			+ SWrapBox::Slot()
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
				.Text(FText::FromString(TEXT("Mod:")))
			]
			+ SWrapBox::Slot()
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
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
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
			+ SWrapBox::Slot()
			[
				SNew(SButton)
				.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
				.ContentPadding(FMargin(10.f, 5.f))
				.OnClicked(this, &SOmbolixPanel::OnAnalyzeViewportClicked)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
					.Text(FText::FromString(TEXT("Sahneyi Gor (Vision)")))
				]
			]
			+ SWrapBox::Slot()
			[
				SNew(SButton)
				.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
				.ContentPadding(FMargin(10.f, 5.f))
				.OnClicked(this, &SOmbolixPanel::OnGetSceneSummaryClicked)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
					.Text(FText::FromString(TEXT("Sahne Ozeti")))
				]
			]
			+ SWrapBox::Slot()
			[
				SNew(SButton)
				.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
				.ContentPadding(FMargin(10.f, 5.f))
				.OnClicked(this, &SOmbolixPanel::OnScanReferencesClicked)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
					.Text(FText::FromString(TEXT("Hard Ref Tara")))
				]
			]
		]

		// Chat History + Approval Cards
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(SBorder)
			.BorderImage(CardBrush.Get())
			.Padding(8.f)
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
				SNew(SBox)
				.MinDesiredHeight(52.f)
				.MaxDesiredHeight(110.f)
				[
					SAssignNew(PromptInputBox, SMultiLineEditableTextBox)
					.HintText(FText::FromString(TEXT("Ombolix AI'a soru sor veya UE5 sahne aksiyonu iste (orn. PointLight ekle, Outliner duzenle)...")))
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Bottom)
			[
				SNew(SButton)
				.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
				.ContentPadding(FMargin(16.f, 8.f))
				.OnClicked(this, &SOmbolixPanel::OnSendClicked)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
					.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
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
	FOmbolixRuntimeProfiler::CancelCapture(ProfilerCaptureHandle);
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

void SOmbolixPanel::OnSearchTextChanged(const FText& NewText)
{
	SearchQuery = NewText.ToString().TrimStartAndEnd();
	RebuildFilteredFindings();
}

void SOmbolixPanel::SetCategoryFilter(const FString& NewFilter)
{
	ActiveCategoryFilter = NewFilter;
	RebuildFilteredFindings();
}

void SOmbolixPanel::RebuildFilteredFindings()
{
	FilteredFindings.Reset();
	for (const FOmbolixAuditFinding& Item : LastAuditFindings)
	{
		bool bCatMatch = true;
		if (ActiveCategoryFilter.Equals(TEXT("CRITICAL")))
		{
			bCatMatch = (Item.Severity == EOmbolixAuditSeverity::Critical);
		}
		else if (ActiveCategoryFilter.Equals(TEXT("Texture")))
		{
			bCatMatch = Item.Category.Contains(TEXT("Texture"), ESearchCase::IgnoreCase);
		}
		else if (ActiveCategoryFilter.Equals(TEXT("Material")))
		{
			bCatMatch = Item.Category.Contains(TEXT("Material"), ESearchCase::IgnoreCase);
		}
		else if (ActiveCategoryFilter.Equals(TEXT("Blueprint")))
		{
			bCatMatch = Item.Category.Contains(TEXT("Blueprint"), ESearchCase::IgnoreCase);
		}
		else if (ActiveCategoryFilter.Equals(TEXT("Physics")))
		{
			bCatMatch = Item.Category.Contains(TEXT("Physics"), ESearchCase::IgnoreCase)
				|| Item.Category.Contains(TEXT("Packaging"), ESearchCase::IgnoreCase)
				|| Item.Category.Contains(TEXT("Audio"), ESearchCase::IgnoreCase)
				|| Item.Category.Contains(TEXT("StaticMesh"), ESearchCase::IgnoreCase);
		}
		else if (ActiveCategoryFilter.Equals(TEXT("Reference")))
		{
			bCatMatch = Item.Category.Contains(TEXT("Reference"), ESearchCase::IgnoreCase);
		}
		else if (ActiveCategoryFilter.Equals(TEXT("Level")))
		{
			bCatMatch = Item.Category.Contains(TEXT("Lighting"), ESearchCase::IgnoreCase)
				|| Item.Category.Contains(TEXT("Performance"), ESearchCase::IgnoreCase);
		}

		if (!bCatMatch)
		{
			continue;
		}

		if (!SearchQuery.IsEmpty())
		{
			const bool bTextMatch = Item.Summary.Contains(SearchQuery, ESearchCase::IgnoreCase)
				|| Item.AssetPath.Contains(SearchQuery, ESearchCase::IgnoreCase)
				|| Item.Category.Contains(SearchQuery, ESearchCase::IgnoreCase);
			if (!bTextMatch)
			{
				continue;
			}
		}

		FilteredFindings.Add(MakeShared<FOmbolixAuditFinding>(Item));
	}

	if (FilteredCountText.IsValid())
	{
		FilteredCountText->SetText(FText::FromString(FString::Printf(
			TEXT("Gosterilen: %d / %d"), FilteredFindings.Num(), LastAuditFindings.Num())));
	}

	if (FindingsListView.IsValid())
	{
		FindingsListView->RequestListRefresh();
	}
}

TSharedRef<ITableRow> SOmbolixPanel::OnGenerateFindingRow(
	TSharedPtr<FOmbolixAuditFinding> Item,
	const TSharedRef<STableViewBase>& OwnerTable)
{
	if (!Item.IsValid())
	{
		return SNew(STableRow<TSharedPtr<FOmbolixAuditFinding>>, OwnerTable);
	}

	const FOmbolixAuditFinding Finding = *Item;
	const FString SevStr = FOmbolixAssetAuditor::SeverityToString(Finding.Severity);
	const FLinearColor SevColor = (Finding.Severity == EOmbolixAuditSeverity::Critical)
		? OmbolixColors::CritRed()
		: (Finding.Severity == EOmbolixAuditSeverity::Warning ? OmbolixColors::WarnAmber() : OmbolixColors::InfoBlue());
	const FSlateBrush* SevPillBrush = (Finding.Severity == EOmbolixAuditSeverity::Critical)
		? PillCritBrush.Get()
		: (Finding.Severity == EOmbolixAuditSeverity::Warning ? PillWarnBrush.Get() : PillInfoBrush.Get());

	const int32 RowIndex = FilteredFindings.IndexOfByKey(Item);
	const FSlateBrush* RowBg = (RowIndex % 2 == 0) ? RowEvenBrush.Get() : RowOddBrush.Get();

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	const FName PackageName = Finding.PackageName;

	TSharedRef<SHorizontalBox> RowContent = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SBorder)
			.BorderImage(SevPillBrush)
			.Padding(FMargin(6.f, 2.f))
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
				.ColorAndOpacity(FSlateColor(SevColor))
				.Text(FText::FromString(SevStr))
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
				.Text(FText::FromString(FString::Printf(TEXT("[%s] %s"), *Finding.Category, *Finding.Summary)))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 2.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
				.Text(FText::FromString(Finding.AssetPath))
			]
		];

	if (Finding.EstimatedSavingsMB > 0.01f)
	{
		RowContent->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SBorder)
			.BorderImage(PillOkBrush.Get())
			.Padding(FMargin(6.f, 2.f))
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
				.ColorAndOpacity(FSlateColor(OmbolixColors::OkGreen()))
				.Text(FText::FromString(FString::Printf(TEXT("-%.2f MB"), Finding.EstimatedSavingsMB)))
			]
		];
	}

	RowContent->AddSlot()
	.AutoWidth()
	.VAlign(VAlign_Center)
	.Padding(0.f, 0.f, 6.f, 0.f)
	[
		SNew(SButton)
		.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
		.ContentPadding(FMargin(8.f, 4.f))
		.OnClicked_Lambda([PackageName]()
		{
			SOmbolixPanel::FocusAssetInContentBrowser(PackageName);
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
			.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
			.Text(FText::FromString(TEXT("Bul")))
		]
	];

	if (Finding.bCanAutoOptimizeTexture && Finding.TargetMaxTextureSize > 0)
	{
		const FString AssetPath = Finding.AssetPath;
		const int32 TargetSize = Finding.TargetMaxTextureSize;
		TSharedRef<bool> bOptimized = MakeShared<bool>(false);

		RowContent->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(FSlateColor(OmbolixColors::CyanButton()))
			.ContentPadding(FMargin(8.f, 4.f))
			.IsEnabled_Lambda([bOptimized]() { return !(*bOptimized); })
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
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
				.Text(FText::FromString(TEXT("Optimize (Ctrl+Z)")))
			]
		];
	}

	return SNew(STableRow<TSharedPtr<FOmbolixAuditFinding>>, OwnerTable)
		.Padding(FMargin(2.f, 2.f))
		[
			SNew(SBorder)
			.BorderImage(RowBg)
			.Padding(FMargin(8.f, 6.f))
			[
				RowContent
			]
		];
}

FReply SOmbolixPanel::OnRunPerformanceAuditClicked()
{
	if (bIsAuditing)
	{
		if (AuditStatusText.IsValid())
		{
			AuditStatusText->SetText(FText::FromString(TEXT("Durum: Tam proje taramasi zaten devam ediyor...")));
		}
		return FReply::Handled();
	}

	if (SelectedProfile.IsValid())
	{
		FOmbolixRulesConfig::SetActiveRules(FOmbolixRulesConfig::LoadProfile(*SelectedProfile));
	}

	bIsAuditing = true;
	AuditProgress01 = 0.05f;
	if (AuditStatusText.IsValid())
	{
		const FString ProfName = SelectedProfile.IsValid() ? *SelectedProfile : TEXT("Indie_Strict");
		AuditStatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Durum: [%s] profiliyle TUM /Game assetleri (limitsiz), Blueprint'ler, Level, Packaging ve Min-Cut RefGraph taraniyor..."),
			*ProfName)));
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	// Zero-cap (0) full project scan on GameThread via non-blocking FTSTicker batches
	AssetAuditHandle = FOmbolixAssetAuditor::ScanProjectAssetsAsync(
		FOnOmbolixAssetAuditComplete::CreateLambda([WeakSelf](const TArray<FOmbolixAuditFinding>& AssetFindings)
		{
			TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin();
			if (!StrongSelf.IsValid())
			{
				return;
			}
			StrongSelf->AssetAuditHandle.Reset();
			StrongSelf->AuditProgress01 = 0.60f;
			if (StrongSelf->AuditStatusText.IsValid())
			{
				StrongSelf->AuditStatusText->SetText(FText::FromString(TEXT("Durum: Blueprint UEdGraph, Level, Packaging ve Min-Cut RefGraph analiz ediliyor...")));
			}

			TSharedRef<TArray<FOmbolixAuditFinding>> Combined = MakeShared<TArray<FOmbolixAuditFinding>>(AssetFindings);
			StrongSelf->BlueprintAuditHandle = FOmbolixBlueprintAnalyzer::ScanProjectBlueprintsAsync(
				FOnOmbolixAssetAuditComplete::CreateLambda([WeakSelf, Combined](const TArray<FOmbolixAuditFinding>& BpFindings)
				{
					if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
					{
						Panel->BlueprintAuditHandle.Reset();
						Panel->bIsAuditing = false;
						Panel->AuditProgress01 = 1.0f;
						Combined->Append(BpFindings);
						Combined->Append(FOmbolixLevelAuditor::AuditWorld());
						Combined->Append(FOmbolixPackagingAuditor::ScanProjectPackaging(0));
						const TArray<FOmbolixRefChainReport> HeavyChains = FOmbolixReferenceGraph::AnalyzeTopHeavyChains(10, 0);
						Combined->Append(FOmbolixReferenceGraph::ConvertToAuditFindings(HeavyChains));
						const TArray<FOmbolixRefEdgeCutRecommendation> MinCuts = FOmbolixReferenceGraph::AnalyzeBestEdgeCuts(10, 0);
						Combined->Sort([](const FOmbolixAuditFinding& A, const FOmbolixAuditFinding& B)
						{
							if (A.Severity != B.Severity)
							{
								return static_cast<uint8>(A.Severity) < static_cast<uint8>(B.Severity);
							}
							return A.EstimatedSavingsMB > B.EstimatedSavingsMB;
						});
						Panel->PopulateAuditFindings(*Combined, MinCuts);
					}
				}),
				0, // Unlimited Blueprints
				16
			);
		}),
		0, // Unlimited Assets
		16,
		FOnOmbolixAuditProgress::CreateLambda([WeakSelf](int32 Processed, int32 Total)
		{
			if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
			{
				if (Total > 0)
				{
					Panel->AuditProgress01 = 0.05f + 0.55f * (static_cast<float>(Processed) / static_cast<float>(Total));
				}
			}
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

FReply SOmbolixPanel::OnDryRunPreviewClicked()
{
	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	const FOmbolixDryRunSummary NoMip = FOmbolixAssetAuditor::PreviewProjectNoMipmaps();
	const FOmbolixDryRunSummary Oversized = FOmbolixAssetAuditor::PreviewProjectOversizedTextures(Rules.MaxTextureDimension);
	const FOmbolixDryRunSummary ComplexCol = FOmbolixPackagingAuditor::PreviewProjectComplexCollisions();

	const FString PreviewStr = FString::Printf(
		TEXT("DRY-RUN ONIZLEME (0 asset degisti | Profil MaxTex=%dpx, ComplexCol>%d tris):\n")
		TEXT("• NoMipmaps Dunya Dokusu: %d doku %s\n")
		TEXT("• Buyuk Doku (>%dpx): %d doku -> Tahmini Gercek GPU VRAM Tasarrufu: ~%.2f MB %s\n")
		TEXT("• Yuksek Poligon Complex Collision: %d StaticMesh %s"),
		Rules.MaxTextureDimension, Rules.HighPolyComplexCollisionTris,
		NoMip.TargetCount,
		NoMip.SampleAssetNames.Num() > 0 ? *FString::Printf(TEXT("(orn: %s)"), *FString::Join(NoMip.SampleAssetNames, TEXT(", "))) : TEXT(""),
		Rules.MaxTextureDimension, Oversized.TargetCount, Oversized.EstimatedVramSavingsMB,
		Oversized.SampleAssetNames.Num() > 0 ? *FString::Printf(TEXT("(orn: %s)"), *FString::Join(Oversized.SampleAssetNames, TEXT(", "))) : TEXT(""),
		ComplexCol.TargetCount,
		ComplexCol.SampleAssetNames.Num() > 0 ? *FString::Printf(TEXT("(orn: %s)"), *FString::Join(ComplexCol.SampleAssetNames, TEXT(", "))) : TEXT(""));

	if (DryRunPreviewText.IsValid())
	{
		DryRunPreviewText->SetText(FText::FromString(PreviewStr));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnFixNoMipmapsClicked()
{
	const int32 FixedCount = FOmbolixAssetAuditor::FixAllProjectNoMipmaps();
	const FString Msg = (FixedCount > 0)
		? FString::Printf(TEXT("[OK] %d adet NoMipmaps dunya dokusu TMGS_FromTextureGroup yapildi (Tek Ctrl+Z ile geri alinabilir)."), FixedCount)
		: TEXT("[Temiz] Tum /Game tarandi — TMGS_NoMipmaps acik dunya dokusu bulunamadi (0 oge degisti).");

	if (SolverStatusText.IsValid())
	{
		SolverStatusText->SetText(FText::FromString(Msg));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnBatchOptimizeOversizedClicked()
{
	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	const FOmbolixBatchOptimizeResult Res = FOmbolixAssetAuditor::BatchOptimizeAllProjectTextures(Rules.MaxTextureDimension);
	if (SolverStatusText.IsValid())
	{
		SolverStatusText->SetText(FText::FromString(Res.Message));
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
	const FOmbolixAuditRules& Rules = FOmbolixRulesConfig::GetActiveRules();
	const int32 FixedCount = FOmbolixPackagingAuditor::FixAllProjectComplexCollisions();
	const FString Msg = (FixedCount > 0)
		? FString::Printf(TEXT("[OK] %d yuksek poligonlu StaticMesh (>%d ucgen) CTF_UseDefault yapildi (Tek Ctrl+Z ile geri alinabilir)."),
			FixedCount, Rules.HighPolyComplexCollisionTris)
		: FString::Printf(TEXT("[Temiz] Tum /Game tarandi — >%d ucgenli CTF_UseComplexAsSimple StaticMesh bulunamadi (0 mesh degisti)."),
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

FReply SOmbolixPanel::OnRunMinCutAnalysisClicked()
{
	const TArray<FOmbolixRefEdgeCutRecommendation> Cuts = FOmbolixReferenceGraph::AnalyzeBestEdgeCuts(10, 0);
	PopulateMinCutRecommendations(Cuts);
	return FReply::Handled();
}

void SOmbolixPanel::PopulateMinCutRecommendations(const TArray<FOmbolixRefEdgeCutRecommendation>& Cuts)
{
	LastMinCuts = Cuts;

	if (AuditMinCutKpiText.IsValid())
	{
		if (Cuts.Num() > 0)
		{
			AuditMinCutKpiText->SetText(FText::FromString(FString::Printf(TEXT("-%.1f MB"), Cuts[0].ReclaimableMB)));
		}
		else
		{
			AuditMinCutKpiText->SetText(FText::FromString(TEXT("0.0 MB")));
		}
	}

	if (!MinCutResultsBox.IsValid())
	{
		return;
	}

	MinCutResultsBox->ClearChildren();

	if (Cuts.Num() == 0)
	{
		MinCutResultsBox->AddSlot()
		.Padding(6.f)
		[
			SNew(STextBlock)
			.ColorAndOpacity(FSlateColor(OmbolixColors::OkGreen()))
			.Text(FText::FromString(TEXT("Temiz! /Game altinda tek kenardan yuksek MB kazandiracak agir Hard Reference koprusu bulunamadi.")))
		];
		return;
	}

	for (int32 i = 0; i < Cuts.Num(); ++i)
	{
		const FOmbolixRefEdgeCutRecommendation& Cut = Cuts[i];
		const FString RootShort = FPackageName::GetShortName(Cut.RootPackage.ToString());
		const FString FromShort = FPackageName::GetShortName(Cut.EdgeFromPackage.ToString());
		const FString ToShort = FPackageName::GetShortName(Cut.EdgeToPackage.ToString());
		const FName FocusPkg = Cut.EdgeFromPackage;

		MinCutResultsBox->AddSlot()
		.Padding(2.f, 3.f)
		[
			SNew(SBorder)
			.BorderImage((i % 2 == 0) ? RowEvenBrush.Get() : RowOddBrush.Get())
			.Padding(FMargin(8.f, 6.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SBorder)
					.BorderImage(PillOkBrush.Get())
					.Padding(FMargin(6.f, 2.f))
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
						.ColorAndOpacity(FSlateColor(OmbolixColors::OkGreen()))
						.Text(FText::FromString(FString::Printf(TEXT("-%.2f MB (-%d paket)"), Cut.ReclaimableMB, Cut.ReclaimablePackageCount)))
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(FString::Printf(TEXT("%s -> %s baglantisini TSoftObjectPtr/TSoftClassPtr yap"), *FromShort, *ToShort)))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.AutoWrapText(true)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextMuted()))
						.Text(FText::FromString(FString::Printf(TEXT("Etkilenen Kok: %s (Toplam %.2f MB) | Kaynak: %s"),
							*RootShort, Cut.RootTotalWeightMB, *Cut.EdgeFromPackage.ToString())))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
					.ContentPadding(FMargin(8.f, 4.f))
					.OnClicked_Lambda([FocusPkg]()
					{
						SOmbolixPanel::FocusAssetInContentBrowser(FocusPkg);
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(TEXT("Kaynak Bul")))
					]
				]
			]
		];
	}
}

FReply SOmbolixPanel::OnMeasureInstantFrameClicked()
{
	const FOmbolixFrameSample Sample = FOmbolixRuntimeProfiler::CaptureCurrentFrameSample();
	TArray<FOmbolixFrameSample> Samples;
	Samples.Add(Sample);
	const FOmbolixProfileSummary Summary = FOmbolixRuntimeProfiler::AnalyzeSamples(Samples);

	if (ProfilerInstantText.IsValid())
	{
		ProfilerInstantText->SetText(FText::FromString(FString::Printf(
			TEXT("Anlik Kare -> FPS: %.1f | Frame: %.2f ms (GT: %.2f ms | RT: %.2f ms | GPU: %.2f ms) | Darbogaz: %s | TexturePool: %.0f MB"),
			Summary.AvgFps, Sample.FrameTimeMs, Sample.GameThreadMs, Sample.RenderThreadMs,
			Sample.GpuTimeMs, *Summary.BottleneckType, Summary.TexturePoolMB)));
	}
	return FReply::Handled();
}

FReply SOmbolixPanel::OnCaptureBeforeProfileClicked()
{
	StartMultiFrameCapture(true);
	return FReply::Handled();
}

FReply SOmbolixPanel::OnCaptureAfterProfileClicked()
{
	StartMultiFrameCapture(false);
	return FReply::Handled();
}

void SOmbolixPanel::StartMultiFrameCapture(bool bIsBefore)
{
	if (bIsProfiling)
	{
		if (ProfilerInstantText.IsValid())
		{
			ProfilerInstantText->SetText(FText::FromString(TEXT("60-kare olcum zaten devam ediyor...")));
		}
		return;
	}

	bIsProfiling = true;
	ProfilerProgress01 = 0.0f;
	if (ProfilerInstantText.IsValid())
	{
		ProfilerInstantText->SetText(FText::FromString(bIsBefore
			? TEXT("60 kare BEFORE olcumu toplaniyor (Editör serbest kalir)...")
			: TEXT("60 kare AFTER olcumu toplaniyor (Editör serbest kalir)...")));
	}

	TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
	ProfilerCaptureHandle = FOmbolixRuntimeProfiler::CaptureMultiFrameAsync(
		60,
		FOnOmbolixProfileComplete::CreateLambda([WeakSelf, bIsBefore](const FOmbolixProfileSummary& Summary)
		{
			if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
			{
				Panel->ProfilerCaptureHandle.Reset();
				Panel->bIsProfiling = false;
				Panel->ProfilerProgress01 = 1.0f;
				if (bIsBefore)
				{
					Panel->BeforeProfile = Summary;
					Panel->bHasBeforeProfile = true;
				}
				else
				{
					Panel->AfterProfile = Summary;
					Panel->bHasAfterProfile = true;
				}
				Panel->UpdateProfilerComparisonUI();
			}
		}),
		FOnOmbolixProfileProgress::CreateLambda([WeakSelf](int32 Captured, int32 Total)
		{
			if (TSharedPtr<SOmbolixPanel> Panel = WeakSelf.Pin())
			{
				Panel->ProfilerProgress01 = (Total > 0) ? (static_cast<float>(Captured) / static_cast<float>(Total)) : 1.0f;
			}
		})
	);
}

void SOmbolixPanel::UpdateProfilerComparisonUI()
{
	auto FormatSummary = [](const FOmbolixProfileSummary& S) -> FString
	{
		return FString::Printf(
			TEXT("Ortalama FPS: %.1f\nOrtalama Kare: %.2f ms\nP95 Kare: %.2f ms\n>16.67ms Spike: %d / %d kare\nDarbogaz: %s\nTexture Pool: %.0f MB"),
			S.AvgFps, S.AvgFrameMs, S.P95FrameMs, S.SpikeCount, S.SampleCount, *S.BottleneckType, S.TexturePoolMB);
	};

	if (bHasBeforeProfile && ProfilerBeforeText.IsValid())
	{
		ProfilerBeforeText->SetText(FText::FromString(FormatSummary(BeforeProfile)));
	}
	if (bHasAfterProfile && ProfilerAfterText.IsValid())
	{
		ProfilerAfterText->SetText(FText::FromString(FormatSummary(AfterProfile)));
	}
	if (ProfilerInstantText.IsValid())
	{
		ProfilerInstantText->SetText(FText::FromString(TEXT("60-kare olcum tamamlandi.")));
	}

	if (bHasBeforeProfile && bHasAfterProfile && ProfilerDeltaText.IsValid())
	{
		const FOmbolixProfileDelta Delta = FOmbolixRuntimeProfiler::CompareProfiles(BeforeProfile, AfterProfile);
		ProfilerDeltaText->SetText(FText::FromString(FString::Printf(
			TEXT("FPS Farki: %+.1f FPS | Ortalama Kare: %+.2f ms | P95: %+.2f ms | Spike Farki: %+d kare"),
			Delta.FpsDelta, Delta.AvgFrameMsDelta, Delta.P95FrameMsDelta, Delta.SpikeDelta)));
		ProfilerDeltaText->SetColorAndOpacity(FSlateColor(
			Delta.AvgFrameMsDelta <= 0.0f ? OmbolixColors::OkGreen() : OmbolixColors::WarnAmber()));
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

	if (!bBackendOnline)
	{
		AppendMessage(TEXT("AI Backend [Kapali]"),
			TEXT("Lokal AI sunucusu (127.0.0.1:8000) su an kapali. Yukaridaki 'Backend Baslat' butonuna tiklayin. Denetim, Onarim & Min-Cut ve Canli Profil sekmeleri cevrimdisi calismaya devam eder."));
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

void SOmbolixPanel::PopulateAuditFindings(
	const TArray<FOmbolixAuditFinding>& Findings,
	const TArray<FOmbolixRefEdgeCutRecommendation>& MinCuts)
{
	if (!IsInGameThread())
	{
		TWeakPtr<SOmbolixPanel> WeakSelf = SharedThis(this);
		AsyncTask(ENamedThreads::GameThread, [WeakSelf, Findings, MinCuts]()
		{
			if (TSharedPtr<SOmbolixPanel> StrongSelf = WeakSelf.Pin())
			{
				StrongSelf->PopulateAuditFindings(Findings, MinCuts);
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
		const FLinearColor ScoreColor = (Snap.HealthScore >= 75)
			? OmbolixColors::OkGreen()
			: (Snap.HealthScore >= 40 ? OmbolixColors::WarnAmber() : OmbolixColors::CritRed());
		AuditScoreText->SetColorAndOpacity(FSlateColor(ScoreColor));
		AuditScoreText->SetText(FText::FromString(FString::Printf(TEXT("%d / 100"), Snap.HealthScore)));
	}

	if (AuditCountsText.IsValid())
	{
		AuditCountsText->SetText(FText::FromString(FString::Printf(
			TEXT("%d / %d / %d"), Snap.CriticalCount, Snap.WarningCount, Snap.InfoCount)));
	}

	if (AuditVramText.IsValid())
	{
		AuditVramText->SetText(FText::FromString(FString::Printf(TEXT("~%.2f MB"), Snap.EstimatedPotentialSavingsMB)));
	}

	if (AuditStatusText.IsValid())
	{
		const FString ProfName = SelectedProfile.IsValid() ? *SelectedProfile : TEXT("Indie_Strict");
		AuditStatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Durum: Tam proje taramasi tamamlandi (Profil: %s | Toplam Bulgu: %d). Filtre/arama ile suzebilir veya 'Bul'/'Optimize (Ctrl+Z)' butonlarini kullanabilirsiniz."),
			*ProfName, Findings.Num())));
	}

	PopulateMinCutRecommendations(MinCuts);
	RebuildFilteredFindings();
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
	.Padding(4.f, 6.f)
	[
		SNew(SBorder)
		.BorderImage(SubCardBrush.Get())
		.Padding(10.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(FSlateColor(OmbolixColors::CyanAccent()))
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
					.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x16, 0x65, 0x34)))
					.ContentPadding(FMargin(10.f, 5.f))
					.IsEnabled_Lambda([bActionResolved]() { return !(*bActionResolved); })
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
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(TEXT("Uygula (Ctrl+Z ile Geri Alinabilir)")))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x7F, 0x1D, 0x1D)))
					.ContentPadding(FMargin(10.f, 5.f))
					.IsEnabled_Lambda([bActionResolved]() { return !(*bActionResolved); })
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
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
						.Text(FText::FromString(TEXT("Reddet")))
					]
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
		.Padding(8.f, 2.f)
		[
			SNew(SButton)
			.ButtonColorAndOpacity(FSlateColor(OmbolixColors::Hex(0x1E, 0x29, 0x3B)))
			.OnClicked_Lambda([PackageName]()
			{
				SOmbolixPanel::FocusAssetInContentBrowser(PackageName);
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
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

	const bool bIsUser = Sender.StartsWith(TEXT("Sen"));
	const FLinearColor SenderColor = bIsUser ? OmbolixColors::CyanAccent() : OmbolixColors::OkGreen();

	ChatHistoryBox->AddSlot()
	.Padding(4.f, 4.f)
	[
		SNew(SBorder)
		.BorderImage(bIsUser ? RowOddBrush.Get() : RowEvenBrush.Get())
		.Padding(FMargin(10.f, 7.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
				.ColorAndOpacity(FSlateColor(SenderColor))
				.Text(FText::FromString(Sender))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 3.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
				.ColorAndOpacity(FSlateColor(OmbolixColors::TextPrimary()))
				.Text(FText::FromString(Message))
			]
		]
	];
	ChatHistoryBox->ScrollToEnd();
}
