#include "CallowayUi.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayMode.h"
#include "Core/CallowayLage.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace CallowayUi
{
	const FLinearColor Bone(.87f, .79f, .69f), Dim(.45f, .4f, .37f), Red(.45f, .012f, .025f), Ink(.006f, .005f, .007f, .97f), Card(.025f, .02f, .024f), Green(.02f, .32f, .1f), Gold(.75f, .42f, .09f);
	/** Dieselben Schriften wie im Launcher (Content/Schriften, OFL). Fehlt eine Datei, nimmt das Spiel die Unreal-Schrift. */
	FSlateFontInfo FontFile(const TCHAR* Name, int32 Size, bool bBold, int32 Spacing)
	{
		static TMap<FString, bool> Known; const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()) / TEXT("Schriften") / Name;
		bool* Has = Known.Find(Path); if (!Has) Has = &Known.Add(Path, FPaths::FileExists(Path));
		FSlateFontInfo F = *Has ? FSlateFontInfo(Path, static_cast<float>(Size)) : FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size); F.LetterSpacing = Spacing; return F;
	}
	FSlateFontInfo Font(int32 Size, bool bBold = false, int32 Spacing = 0) { return FontFile(bBold ? TEXT("LibreFranklinFett.ttf") : TEXT("LibreFranklin.ttf"), Size, bBold, Spacing); }
	FSlateFontInfo Fancy(int32 Size, int32 Spacing = 0) { return FontFile(TEXT("Limelight.ttf"), Size, true, Spacing); }
	/** Brushes muessen laenger leben als die Widgets, deshalb ein dauerhafter Vorrat. */
	const FSlateBrush* Round(const FLinearColor& C, float Radius)
	{
		static TMap<FString, TSharedPtr<FSlateRoundedBoxBrush>> Pool;
		TSharedPtr<FSlateRoundedBoxBrush>& B = Pool.FindOrAdd(C.ToString() + FString::SanitizeFloat(Radius));
		if (!B.IsValid()) B = MakeShared<FSlateRoundedBoxBrush>(C, Radius);
		return B.Get();
	}
	const FButtonStyle* Style(const FLinearColor& C, float Radius)
	{
		static TMap<FString, TSharedPtr<FButtonStyle>> Pool;
		TSharedPtr<FButtonStyle>& S = Pool.FindOrAdd(C.ToString() + FString::SanitizeFloat(Radius));
		if (!S.IsValid())
		{
			S = MakeShared<FButtonStyle>();
			S->SetNormal(*Round(C, Radius)).SetHovered(*Round(C * 1.6f + FLinearColor(.02f, .02f, .02f, 0), Radius)).SetPressed(*Round(C * .7f, Radius)).SetDisabled(*Round(FLinearColor(.03f, .03f, .03f), Radius));
			S->SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
		}
		return S.Get();
	}
	TSharedRef<STextBlock> Label(const FString& T, int32 Size, const FLinearColor& C = Bone, bool bBold = false, bool bWrap = true) { return SNew(STextBlock).Text(FText::FromString(T)).Font(Font(Size, bBold)).ColorAndOpacity(C).AutoWrapText(bWrap); }
	const TCHAR* const CallowayKeys = TEXT("Zu Fuß: WASD gehen, Umschalt rennen. Rechte Maustaste zielen, linke schießen, V zuschlagen, R nachladen, Q nächste Waffe.\n\nIm Wagen: WASD fahren, Leertaste bremsen.\n\nE sprechen, abheben, Laden oder Versteck betreten. F ein- und aussteigen, auch in fremde Wagen. C den eigenen Wagen rufen.\n\nTab Telefon, Escape Pause mit Einstellungen, F5 speichern. In Gesprächen Leertaste weiter, 1 bis 3 antworten.\n\nEin Controller geht auch, nur in den Menüs brauchst du die Maus.");
	/** 1234567 wird 1.234.567. Unreal trennt je nach Sprache mit einem schmalen Leerzeichen, das unsere Schrift nicht hat. */
	FString Digits(int64 M)
	{
		FString T = FString::Printf(TEXT("%lld"), static_cast<long long>(M < 0 ? -M : M));
		for (int32 I = T.Len() - 3; I > 0; I -= 3) T.InsertAt(I, TEXT("."));
		return M < 0 ? TEXT("-") + T : T;
	}
	FString Mark(int64 M) { return Digits(M) + TEXT(" Mark"); }
}
using namespace CallowayUi;

void SCallowayUi::Construct(const FArguments& InArgs)
{
	Mode = InArgs._Mode;
	const auto Vis = [this](TFunction<bool(const ACallowayMode&)> Test, bool bHit) { return TAttribute<EVisibility>::CreateLambda([this, Test, bHit]() { return Mode.IsValid() && Test(*Mode) ? (bHit ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible) : EVisibility::Collapsed; }); };
	SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot
	[
		SNew(SOverlay)
		// Kinobalken oben und unten, sie fahren in Szenen weich herein
		+ SOverlay::Slot().VAlign(VAlign_Top)[SNew(SBox).HeightOverride_Lambda([this]() { return FOptionalSize(Mode.IsValid() ? 118.f * Mode->Bars() : 0.f); })[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(FLinearColor::Black))]]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride_Lambda([this]() { return FOptionalSize(Mode.IsValid() ? 118.f * Mode->Bars() : 0.f); })[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(FLinearColor::Black))]]
		+ SOverlay::Slot()[SNew(SBox).Visibility(Vis([](const ACallowayMode& M) { return M.Ui != ECallowayUi::Menu; }, false))[Hud()]]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 54, 36)[SNew(SBox).Visibility(Vis([](const ACallowayMode& M) { return M.Ui == ECallowayUi::Phone || M.Ringing() || M.OnPhoneCall(); }, true))
			// Klingeln und Telefonate klein in der Ecke, gross nur, wenn der Spieler das Telefon selbst oeffnet
			[SNew(SDPIScaler).DPIScale_Lambda([this]() { return Mode.IsValid() && Mode->Ui != ECallowayUi::Phone ? .56f : 1.f; })[Phone()]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 90)[SAssignNew(ChoiceBox, SBox).WidthOverride(820).Visibility(Vis([](const ACallowayMode& M) { return M.ShowsChoices(); }, true))]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(54, 0)
		[
			SNew(SBox).WidthOverride(560).HeightOverride(760).Visibility(Vis([](const ACallowayMode& M) { return M.Ui == ECallowayUi::Place; }, true))
			[SNew(SBorder).BorderImage(Round(FLinearColor(.01f, .008f, .01f, .95f), 22.f)).Padding(FMargin(24, 20))[SAssignNew(PlaceBox, SBox)]]
		]
		+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).Visibility(EVisibility::HitTestInvisible).ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(0, 0, 0, Mode.IsValid() ? Mode->Fade() : 0.f)); })]
		+ SOverlay::Slot()[SNew(SBox).Visibility(Vis([](const ACallowayMode& M) { return M.Ui == ECallowayUi::Menu; }, true))[Menu()]]
	];
	Refresh();
}

TSharedRef<SWidget> SCallowayUi::Menu()
{
	// Von links weich abdunkeln, damit Titel und Knoepfe lesbar sind und Lucian rechts frei steht
	TSharedRef<SHorizontalBox> Shade = SNew(SHorizontalBox);
	for (int32 I = 0; I < 60; ++I) { const float Q = 1.f - I / 60.f; Shade->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(17)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(FLinearColor(.002f, .003f, .006f, .86f * Q * Q * (3.f - 2.f * Q))))]]; }
	return SNew(SOverlay)
	+ SOverlay::Slot()[Shade]
	+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110, 0)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("The Calloway"))).Font(Fancy(66, 20)).ColorAndOpacity(Bone).ShadowOffset(FVector2D(0, 3)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .7f))]
		+ SVerticalBox::Slot().AutoHeight().Padding(4, 14, 0, 16)[SNew(SBox).WidthOverride(264).HeightOverride(1).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(264)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(Gold))]]]
		+ SVerticalBox::Slot().AutoHeight()[SAssignNew(MenuBox, SBox)]
	];
}
TSharedRef<SWidget> SCallowayUi::MenuContent()
{
	const auto Entry = [](const TCHAR* Text, bool bMain, bool bEnabled, TFunction<void()> Run)
	{
		// Schmaler dunkler Knopf mit feiner Goldkante, der wichtigste in Dunkelrot
		return SNew(SBox).WidthOverride(264).HeightOverride(56).Padding(FMargin(0, 5))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(2)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(bEnabled ? Gold : FLinearColor(.1f, .09f, .08f)))]]
			+ SHorizontalBox::Slot().FillWidth(1)
			[SNew(SButton).IsFocusable(false).ButtonStyle(Style(bMain ? FLinearColor(.19f, .008f, .016f, .92f) : FLinearColor(.012f, .011f, .015f, .72f), 1.f)).IsEnabled(bEnabled).HAlign(HAlign_Left).VAlign(VAlign_Center).ContentPadding(FMargin(20, 0)).OnClicked_Lambda([Run]() { Run(); return FReply::Handled(); })
				[SNew(STextBlock).Text(FText::FromString(Text)).Font(Font(14, bMain, 60)).ColorAndOpacity(bEnabled ? Bone : Dim)]]
		];
	};
	const auto Go = [this](EMenu To) { return [this, To]() { MenuPage = To; if (Mode.IsValid()) Mode->Blip(TEXT("Tippen")); Refresh(); }; };
	TSharedRef<SVerticalBox> B = SNew(SVerticalBox);
	const auto Put = [&B](TSharedRef<SWidget> W, float Below = 0.f) { B->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4, 0, 0, Below)[W]; };
	const auto Wide = [](TSharedRef<SWidget> W, float Width) { return SNew(SBox).WidthOverride(Width)[W]; };
	const bool bSave = Mode.IsValid() && Mode->Instance().HasSave(), bOld = Mode.IsValid() && Mode->Instance().HasOldSave();
	switch (MenuPage)
	{
	case EMenu::Fresh:
		Put(Wide(Label(TEXT("Wirklich neu anfangen? Dein jetziger Spielstand wird zur Seite gelegt. Du kannst ihn unter Einstellungen zurückholen, bis du das nächste Mal neu anfängst."), 14, Bone), 560.f), 26.f);
		Put(Entry(TEXT("Neu anfangen"), true, true, [this]() { MenuPage = EMenu::Start; if (Mode.IsValid()) Mode->StartGame(true); }));
		Put(Entry(TEXT("Zurück"), false, true, Go(EMenu::Start))); break;
	case EMenu::Options:
	{
		TSharedRef<SScrollBox> List = SNew(SScrollBox); OptionRows([&List](TSharedRef<SWidget> W) { List->AddSlot()[W]; });
		if (bOld) List->AddSlot()[Row(TEXT("Alter Spielstand"), TEXT("Tauscht den jetzigen Stand mit dem, der beim letzten neuen Spiel zur Seite gelegt wurde. Keiner geht verloren."), TEXT("Tauschen"), true, [this]() { Mode->RestoreSave(); Mode->Blip(TEXT("Erfolg")); }, false)];
		Put(SNew(SBox).WidthOverride(560).HeightOverride(430)[List], 14.f); Put(Entry(TEXT("Zurück"), false, true, Go(EMenu::Start))); break;
	}
	case EMenu::Keys:
		Put(Wide(Label(CallowayKeys, 14, Bone), 620.f), 26.f); Put(Entry(TEXT("Zurück"), false, true, Go(EMenu::Start))); break;
	default:
		Put(Label(TEXT("Zwölf Jahre warst du tot. Jetzt holst du dir Port Halden zurück."), 14, Bone, false, false), 40.f);
		Put(Entry(TEXT("Weiterspielen"), bSave, bSave, [this]() { if (Mode.IsValid()) Mode->StartGame(false); }));
		Put(Entry(TEXT("Neues Spiel"), !bSave, true, [this, bSave, Go]() { if (bSave) Go(EMenu::Fresh)(); else if (Mode.IsValid()) Mode->StartGame(true); }));
		Put(Entry(TEXT("Einstellungen"), false, true, Go(EMenu::Options))); Put(Entry(TEXT("Steuerung"), false, true, Go(EMenu::Keys)));
		Put(Entry(TEXT("Beenden"), false, true, [this]() { if (Mode.IsValid()) Mode->Quit(); }));
	}
	return B;
}
TSharedRef<SWidget> SCallowayUi::Step(const FString& Title, const FString& Value, TFunction<void(int32)> Run)
{
	const auto Knob = [this, Run](const TCHAR* Sign, int32 Way) { return SNew(SBox).WidthOverride(40).HeightOverride(34)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Red, 10.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(0)).OnClicked_Lambda([this, Run, Way]() { Run(Way); if (Mode.IsValid()) { UCallowayInstance::SaveOptions(); Mode->SoundCheck(); Mode->Blip(TEXT("Tippen")); } Refresh(); return FReply::Handled(); })[Label(Sign, 16, Bone, true, false)]]; };
	return SNew(SBox).Padding(FMargin(0, 0, 0, 8))[SNew(SBorder).BorderImage(Round(Card, 14.f)).Padding(FMargin(14, 8))[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Title, 13, Bone, true, false)]
		+ SHorizontalBox::Slot().AutoWidth()[Knob(TEXT("-"), -1)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(92).HAlign(HAlign_Center)[Label(Value, 12, Gold, true, false)]]
		+ SHorizontalBox::Slot().AutoWidth()[Knob(TEXT("+"), 1)]
	]];
}
void SCallowayUi::OptionRows(TFunction<void(TSharedRef<SWidget>)> Add)
{
	const FCallowayOptions& O = UCallowayInstance::Options();
	const auto Loud = [this, &Add](const TCHAR* Title, int32 FCallowayOptions::* Which) { Add(Step(Title, FString::Printf(TEXT("%d %%"), UCallowayInstance::Options().*Which), [Which](int32 Way) { int32& V = UCallowayInstance::Options().*Which; V = FMath::Clamp(V + Way * 10, 0, 100); })); };
	Loud(TEXT("Lautstärke"), &FCallowayOptions::Master); Loud(TEXT("Stimmen"), &FCallowayOptions::Voices); Loud(TEXT("Musik"), &FCallowayOptions::Music); Loud(TEXT("Stadt und Regen"), &FCallowayOptions::World);
	Add(Step(TEXT("Maustempo"), FString::Printf(TEXT("%d %%"), O.Mouse), [](int32 Way) { int32& V = UCallowayInstance::Options().Mouse; V = FMath::Clamp(V + Way * 10, 20, 300); }));
	Add(Step(TEXT("Hoch und runter"), O.bInvert ? TEXT("Umgekehrt") : TEXT("Normal"), [](int32) { bool& V = UCallowayInstance::Options().bInvert; V = !V; }));
	UGameUserSettings* S = UGameUserSettings::GetGameUserSettings(); if (!S) return;
	static const TCHAR* Names[] = {TEXT("Niedrig"), TEXT("Mittel"), TEXT("Hoch"), TEXT("Sehr hoch"), TEXT("Kino")}; const int32 Level = S->GetOverallScalabilityLevel();
	Add(Step(TEXT("Grafik"), Level < 0 || Level > 4 ? TEXT("Gemischt") : Names[Level], [Level](int32 Way) { if (UGameUserSettings* X = UGameUserSettings::GetGameUserSettings()) { X->SetOverallScalabilityLevel(FMath::Clamp((Level < 0 ? 3 : Level) + Way, 0, 4)); X->ApplySettings(false); } }));
	Add(Step(TEXT("Bild"), S->GetFullscreenMode() == EWindowMode::Windowed ? TEXT("Fenster") : TEXT("Vollbild"), [](int32) { if (UGameUserSettings* X = UGameUserSettings::GetGameUserSettings()) { const bool bWindow = X->GetFullscreenMode() == EWindowMode::Windowed; X->SetFullscreenMode(bWindow ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed); X->SetScreenResolution(bWindow ? X->GetDesktopResolution() : FIntPoint(1600, 900)); X->ApplySettings(false); } }));
}

/** App-Icon oder Bild zu einem Beitrag im Hafenblick, aus Rohdaten/Bilder importiert. nullptr, wenn es keins gibt. */
static const FSlateBrush* CallowayPhoto(const FString& Id)
{
	static TMap<FString, TSharedPtr<FSlateBrush>> Pool;
	if (const TSharedPtr<FSlateBrush>* Old = Pool.Find(Id)) return Old->Get();
	TSharedPtr<FSlateBrush> B;
	if (UTexture2D* T = UCallowayInstance::Photo(Id)) { T->AddToRoot(); B = MakeShared<FSlateBrush>(); B->SetResourceObject(T); B->ImageSize = FVector2D(320, 190); }
	return Pool.Add(Id, B).Get();
}
/** Messingrahmen ueber einer Karte. Fehlt das Bild, bleibt die Karte ohne Rahmen. */
static TSharedRef<SWidget> Frame(const TCHAR* Picture)
{
	const FSlateBrush* B = CallowayPhoto(Picture); if (!B) return SNew(SBox).Visibility(EVisibility::HitTestInvisible);
	return SNew(SImage).Image(B).Visibility(EVisibility::HitTestInvisible);
}
TSharedRef<SWidget> SCallowayUi::Hud()
{
	const auto Live = [this](TFunction<FString(ACallowayMode&)> Get, int32 Size, const FLinearColor& C, bool bBold, bool bWrap = false, bool bCenter = false)
	{
		// Umbrechen nur, wo der Kasten eine feste Breite hat. Sonst bricht Slate nach jedem zweiten Wort um.
		return SNew(STextBlock).Justification(bCenter ? ETextJustify::Center : ETextJustify::Left).Font(Font(Size, bBold)).ColorAndOpacity(C).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .8f)).AutoWrapText(bWrap).Text_Lambda([this, Get]() { return Mode.IsValid() ? FText::FromString(Get(*Mode)) : FText::GetEmpty(); });
	};
	const auto Bar = [this](TFunction<float(ACallowayMode&)> Get, float Width, float Height, const FLinearColor& C)
	{
		return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Round(FLinearColor(0, 0, 0, .6f), 3.f))]
			+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride_Lambda([this, Get, Width]() { return FOptionalSize(Mode.IsValid() ? FMath::Clamp(Get(*Mode), 0.f, 1.f) * Width : 0.f); })[SNew(SImage).Image(Round(C, 3.f))]]
		];
	};
	const auto NoScene = [this]() { return Mode.IsValid() && Mode->Bars() > .05f ? EVisibility::Collapsed : EVisibility::HitTestInvisible; };
	TSharedRef<SVerticalBox> Team = SNew(SVerticalBox);
	for (int32 I = 0; I < 4; ++I)
	{
		Team->AddSlot().AutoHeight().Padding(0, 0, 0, 7)
		[
			SNew(SBox).Visibility_Lambda([this, I]() { return Mode.IsValid() && Mode->GetGuards().IsValidIndex(I) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Live([I](ACallowayMode& M) { return M.GetGuards().IsValidIndex(I) ? M.GetGuards()[I]->DisplayName : FString(); }, 11, Bone, false)]
				+ SVerticalBox::Slot().AutoHeight()[Bar([I](ACallowayMode& M) { return M.GetGuards().IsValidIndex(I) ? M.GetGuards()[I]->Health / M.GetGuards()[I]->Stats.Health : 0.f; }, 170, 5, Gold)]
			]
		];
	}
	TSharedRef<SHorizontalBox> Lamps = SNew(SHorizontalBox);
	for (int32 I = 0; I < calloway::kMaxWanted; ++I) Lamps->AddSlot().AutoWidth().Padding(4, 0, 0, 0)
	[SNew(SBox).WidthOverride(26).HeightOverride(12)[SNew(SImage).Image(Round(FLinearColor::White, 4.f)).ColorAndOpacity_Lambda([this, I]() { return FSlateColor(Mode.IsValid() && Mode->Game().Wanted() > I ? FLinearColor(.05f, .3f, 1.f) : FLinearColor(.03f, .04f, .07f, .7f)); })]];
	return SNew(SOverlay)
	+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(48, 44)
	[
		SNew(SVerticalBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Ui == ECallowayUi::Play && !Mode->Driving() && !Mode->Ringing() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { return UStr(M.Game().Gun().Name); }, 13, Gold, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { const calloway::FGame& G = M.Game(); return G.ReloadLeft() > 0.f ? FString(TEXT("Lädt nach")) : G.AmmoLeft() < 0 ? FString::Printf(TEXT("%d"), G.MagLeft()) : FString::Printf(TEXT("%d / %d"), G.MagLeft(), G.AmmoLeft()); }, 24, Bone, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 5, 0, 0)[Bar([](ACallowayMode& M) { const calloway::FGame& G = M.Game(); return G.ReloadLeft() > 0.f ? 1.f - G.ReloadLeft() * 1000.f / static_cast<float>(G.Gun().ReloadMs) : static_cast<float>(G.MagLeft()) / static_cast<float>(G.Gun().Magazine); }, 150, 5, Bone)]
	]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 40)
	[
		SNew(SVerticalBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Game().Wanted() > 0 && (Mode->Ui == ECallowayUi::Play || Mode->Ui == ECallowayUi::Phone) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Lamps]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)[Live([](ACallowayMode& M) { return FString(M.Game().Seen() ? TEXT("GESUCHT. Sie sehen dich.") : TEXT("GESUCHT. Außer Sicht.")); }, 14, Bone, true)]
	]
	+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(48, 40)
	[
		SNew(SBox).WidthOverride(480).Visibility_Lambda(NoScene)
		[SNew(SBorder).BorderImage(Round(FLinearColor(.003f, .004f, .007f, .58f), 8.f)).Padding(FMargin(18, 13))[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode& M) { return UStr(M.Game().Mission().Title); }, 13, Gold, true, true)]
			+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode& M) { return UStr(M.Game().Objective()); }, 17, Bone, true, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)[Live([](ACallowayMode& M) { return M.Hint(); }, 12, Bone, false, true)]
		]]
	]
	+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(48, 40)
	[SNew(SBorder).Visibility_Lambda(NoScene).BorderImage(Round(FLinearColor(.003f, .004f, .007f, .58f), 8.f)).Padding(FMargin(18, 13))[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { return Mark(M.Game().Money); }, 24, Bone, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { return UStr(M.Game().RankTitle()); }, 14, Gold, false)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { const int32 C = M.BossCell(); return C < 0 ? FString() : UStr(calloway::Districts()[static_cast<size_t>(calloway::DistrictAt(C % ACallowayCity::CellsX, C / ACallowayCity::CellsX))].Name); }, 13, Bone, false)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 5, 0, 0)[SNew(SBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Driving() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Live([](ACallowayMode& M) { return M.Driving() ? FString::Printf(TEXT("%d km/h"), FMath::RoundToInt32(FMath::Abs(M.GetCar()->Speed) * .036f)) : FString(); }, 20, Bone, true)]]
	]]
	+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(48, 44)
	[
		SNew(SVerticalBox).Visibility_Lambda(NoScene)
		// Navi: nur im Wagen und nur beim Fahren. Zu Fuss gibt es die Karte im Handy.
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 14)
		[
			SNew(SBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Driving() && Mode->Ui == ECallowayUi::Play ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[SNew(SBorder).BorderImage(Round(FLinearColor(.003f, .004f, .007f, .86f), 10.f)).Padding(FMargin(5, 5, 5, 7))[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(320).HeightOverride(210)[SNew(SOverlay) + SOverlay::Slot()[SNew(SCallowayMap).Mode(Mode.Get()).Kind(SCallowayMap::EKind::Navi).Clipping(EWidgetClipping::ClipToBounds)] + SOverlay::Slot()[Frame(TEXT("Karte_Rahmen_Navi"))]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(7, 6, 7, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)[Live([](ACallowayMode& M) { const float W = M.RouteMeters(); return W < 0.f ? FString(TEXT("Freie Fahrt")) : W < 950.f ? FString::Printf(TEXT("%d m"), FMath::RoundToInt32(W / 10.f) * 10) : FString::Printf(TEXT("%d,%d km"), FMath::RoundToInt32(W / 100.f) / 10, FMath::RoundToInt32(W / 100.f) % 10); }, 13, Bone, true)]
					+ SHorizontalBox::Slot().AutoWidth()[Live([](ACallowayMode& M) { return M.Clock() + TEXT("  ") + M.Sky(); }, 12, Gold, false)]
				]
			]]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Team]
		+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode&) { return FString(TEXT("Lucian Calloway")); }, 13, Bone, true)]
		+ SVerticalBox::Slot().AutoHeight()[Bar([](ACallowayMode& M) { return M.GetBoss() ? M.GetBoss()->Health / M.GetBoss()->Stats.Health : 0.f; }, 270, 10, FLinearColor(.6f, .02f, .04f))]
	]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
	[SNew(SBox).WidthOverride(5).HeightOverride(5).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Ui == ECallowayUi::Play && !Mode->Driving() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })[SNew(SImage).Image(Round(FLinearColor(1, 1, 1, .85f), 2.5f))]]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 120)
	[SNew(STextBlock).Font(Font(24, true)).Justification(ETextJustify::Center).ColorAndOpacity(Bone).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .9f)).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Toast()) : FText::GetEmpty(); })]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 24)
	[
		// Breite Zeile mit weichem Hintergrund, nur solange jemand spricht
		SNew(SBox).WidthOverride(1080).Visibility_Lambda([this]() { return Mode.IsValid() && (Mode->CanTalk() || !Mode->Speaker().IsEmpty()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[SNew(SBorder).BorderImage(Round(FLinearColor(.002f, .003f, .005f, .5f), 10.f)).Padding(FMargin(28, 12))[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode& M) { return M.CanTalk() ? FString(TEXT("[E] Sprechen")) : M.Speaker(); }, 13, Gold, true, true, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[Live([](ACallowayMode& M) { return M.Subtitle(); }, 20, Bone, false, true, true)]
		]]
	];
}

void SCallowayUi::Open(EApp In, int32 InPage) { App = In; Page = InPage; if (Mode.IsValid()) Mode->Blip(TEXT("Tippen")); Refresh(); }
void SCallowayUi::Refresh()
{
	if (MenuBox.IsValid()) MenuBox->SetContent(MenuContent());
	if (PhoneScreen.IsValid()) PhoneScreen->SetContent(Screen());
	if (ChoiceBox.IsValid()) ChoiceBox->SetContent(Choices());
	if (PlaceBox.IsValid()) PlaceBox->SetContent(Place());
}

TSharedRef<SWidget> SCallowayUi::Choices()
{
	TSharedRef<SVerticalBox> B = SNew(SVerticalBox);
	if (!Mode.IsValid() || !Mode->ShowsChoices()) return B;
	int32 I = 0;
	for (const calloway::FChoice& C : Mode->Game().Step().Choices)
	{
		const int32 Index = I++;
		B->AddSlot().AutoHeight().Padding(0, 5)
		[SNew(SButton).IsFocusable(false).ButtonStyle(Style(FLinearColor(.02f, .012f, .015f, .92f), 6.f)).ContentPadding(FMargin(24, 14)).OnClicked_Lambda([this, Index]() { if (Mode.IsValid()) Mode->Choose(Index); return FReply::Handled(); })
			[Label(FString::Printf(TEXT("%d   %s"), Index + 1, *UStr(C.Text)), 18, Bone, true)]];
	}
	return B;
}

// ---------------------------------------------------------------- Telefon
TSharedRef<SWidget> SCallowayUi::Phone()
{
	const auto Calling = [this]() { return Mode.IsValid() && ((Mode->Ringing() && Mode->Ui != ECallowayUi::Phone) || Mode->OnPhoneCall()); };
	// Fuer die Karte liegt das Telefon quer
	const auto Wide = [this, Calling]() { return App == EApp::Map && !Calling(); };
	return SNew(SBox).WidthOverride_Lambda([Wide]() { return FOptionalSize(Wide() ? 1080.f : 384.f); }).HeightOverride_Lambda([Wide]() { return FOptionalSize(Wide() ? 590.f : 780.f); })
	[
		SNew(SBorder).BorderImage(Round(FLinearColor(.21f, .195f, .18f), 48.f)).Padding(3)   // Titanrahmen
		[
			SNew(SBorder).BorderImage(Round(Ink, 45.f)).Padding(FMargin(20, 16))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(8, 0, 8, 12)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Font(Font(16, true)).ColorAndOpacity(Bone).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Clock()) : FText::GetEmpty(); })]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(15).HeightOverride(15)[SNew(SBorder).BorderImage(Round(FLinearColor(.03f, .03f, .04f), 7.5f))[SNew(SBox)]]]
					+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right)[Label(TEXT("Halden Mobil"), 14, FLinearColor(.62f, .56f, .5f), false, false)]
				]
				// Klingelt es, waehrend das Telefon offen ist, bleiben die Apps sichtbar und der Anruf steht als Leiste darueber
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).Padding(FMargin(4, 0, 4, 8)).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Ringing() && Mode->Ui == ECallowayUi::Phone ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
					[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Green, 16.f)).ContentPadding(FMargin(16, 11)).OnClicked_Lambda([this]() { if (Mode.IsValid()) Mode->Interact(); return FReply::Handled(); })
						[SNew(STextBlock).Font(Font(13, true)).ColorAndOpacity(FLinearColor::White).Text_Lambda([this]() { return FText::FromString(Mode.IsValid() ? Mode->Caller() + TEXT(" ruft an  [E]") : FString()); })]]
				]
				+ SVerticalBox::Slot().FillHeight(1)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SAssignNew(PhoneScreen, SBox).Visibility_Lambda([Calling]() { return Calling() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })]
					+ SOverlay::Slot()
					[
						SNew(SVerticalBox).Visibility_Lambda([Calling]() { return Calling() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 90, 0, 20)[SNew(SBox).WidthOverride(130).HeightOverride(130)[SNew(SBorder).BorderImage(Round(Red, 65.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Font(Font(52, true)).ColorAndOpacity(Bone).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Caller().Left(1)) : FText::GetEmpty(); })]]]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Font(Font(24, true)).ColorAndOpacity(Bone).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Caller()) : FText::GetEmpty(); })]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)[SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Dim).Text_Lambda([this]() { return FText::FromString(Mode.IsValid() && Mode->Ringing() ? TEXT("Eingehender Anruf") : TEXT("Verbunden")); })]
						+ SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0, 0, 0, 50)
						[SNew(SBox).WidthOverride(220).HeightOverride(62)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Green, 31.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked_Lambda([this]() { if (Mode.IsValid()) Mode->Interact(); return FReply::Handled(); })
							[SNew(STextBlock).Font(Font(16, true)).ColorAndOpacity(FLinearColor::White).Text_Lambda([this]() { return FText::FromString(Mode.IsValid() && Mode->Ringing() ? TEXT("Annehmen [E]") : TEXT("Weiter [E]")); })]]]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)
				[SNew(SBox).WidthOverride(140).HeightOverride(18)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Dim, 9.f)).OnClicked_Lambda([this]() { if (App == EApp::Home) { if (Mode.IsValid()) Mode->TogglePhone(); } else if (Page >= 0) Open(App); else Open(EApp::Home); return FReply::Handled(); })]]
			]
		]
	];
}

TSharedRef<SWidget> SCallowayUi::HomeScreen()
{
	struct FEntry { EApp Id; const TCHAR* Name; const TCHAR* Picture; FLinearColor Color; };
	const FEntry Apps[] = {{EApp::Jobs, TEXT("Aufträge"), TEXT("App_Auftraege"), Red}, {EApp::Messages, TEXT("Nachrichten"), TEXT("App_Nachrichten"), Green}, {EApp::Social, TEXT("Hafenblick"), TEXT("App_Hafenblick"), FLinearColor(.55f, .06f, .2f)}, {EApp::Radio, TEXT("Radio"), TEXT("App_Radio"), FLinearColor(.45f, .12f, .02f)}, {EApp::Estate, TEXT("Immobilien"), TEXT("App_Immobilien"), FLinearColor(.03f, .1f, .24f)}, {EApp::Map, TEXT("Karte"), TEXT("App_Karte"), FLinearColor(.02f, .12f, .4f)}, {EApp::Guards, TEXT("Bodyguards"), TEXT("App_Bodyguards"), FLinearColor(.05f, .05f, .06f)}, {EApp::Empire, TEXT("Imperium"), TEXT("App_Imperium"), FLinearColor(.5f, .24f, .03f)}, {EApp::Gear, TEXT("Schneider"), TEXT("App_Schneider"), FLinearColor(.2f, .03f, .28f)}, {EApp::Garage, TEXT("Garage"), TEXT("App_Garage"), FLinearColor(.02f, .2f, .2f)}, {EApp::City, TEXT("Stadt"), TEXT("App_Stadt"), FLinearColor(.3f, .08f, .02f)}, {EApp::Settings, TEXT("System"), TEXT("App_System"), Dim}};
	int32 Unread = Mode->Game().ChatsWaiting(); for (const calloway::FSms& S : Mode->Game().Inbox) Unread += S.Read ? 0 : 1;
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(6, 3));
	int32 I = 0;
	for (const FEntry& E : Apps)
	{
		const EApp Id = E.Id; const FString Name(E.Name); const FSlateBrush* Icon = CallowayPhoto(E.Picture);
		// Echtes Bild als Kachel. Fehlt es, bleibt die Farbflaeche mit dem Anfangsbuchstaben.
		TSharedRef<SOverlay> Tile = SNew(SOverlay);
		if (Icon) Tile->AddSlot()[SNew(SImage).Image(Icon)]; else Tile->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(Name.Left(1), 28, FLinearColor::White, true, false)];
		TSharedRef<SOverlay> Whole = SNew(SOverlay)
		+ SOverlay::Slot().Padding(FMargin(3, 3, 3, 3))[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Icon ? FLinearColor(0.f, 0.f, 0.f, 0.f) : E.Color, 20.f)).ContentPadding(FMargin(0)).HAlign(HAlign_Fill).VAlign(VAlign_Fill).OnClicked_Lambda([this, Id]() { Open(Id); return FReply::Handled(); })[Tile]];
		if (Id == EApp::Messages && Unread > 0) Whole->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top)[SNew(SBorder).BorderImage(Round(FLinearColor(.85f, .02f, .03f), 11.f)).Padding(FMargin(7, 2))[Label(FString::FromInt(Unread), 11, FLinearColor::White, true, false)]];
		Grid->AddSlot(I % 3, I / 3)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).WidthOverride(78).HeightOverride(78)[Whole]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Label(Name, 10, Bone, false, false)]
		];
		++I;
	}
	return SNew(SVerticalBox)
	+ SVerticalBox::Slot().AutoHeight().Padding(8, 8, 0, 0)[Label(UStr(Mode->Game().RankTitle()), 22, Bone, true)]
	+ SVerticalBox::Slot().AutoHeight().Padding(8, 4, 0, 0)[SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Gold).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Clock() + TEXT(" Uhr, ") + Mode->Sky()) : FText::GetEmpty(); })]
	+ SVerticalBox::Slot().AutoHeight().Padding(8, 4, 0, 14)[Label(FString::Printf(TEXT("%s, +%s pro Minute\n%d von %d Bezirken, %d von %d Buchseiten\n%.0f %% geschafft, Sammlung %.0f %%"), *Mark(Mode->Game().Money), *Mark(Mode->Game().IncomePerMinute()), Mode->Game().DistrictsOwned(), calloway::kDistricts, static_cast<int32>(Mode->Game().Pages.size()), calloway::kPages, Mode->Game().Completion(), Mode->Game().Collection()), 12, Gold)]
	+ SVerticalBox::Slot().AutoHeight()[Grid];
}

TSharedRef<SWidget> SCallowayUi::Row(const FString& Title, const FString& Info, const FString& Action, bool bEnabled, TFunction<void()> Run, bool bPay)
{
	TSharedRef<SVerticalBox> B = SNew(SVerticalBox)
	+ SVerticalBox::Slot().AutoHeight()[Label(Title, 14, Bone, true)]
	+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[Label(Info, 12, FLinearColor(.6f, .54f, .48f))];
	if (!Action.IsEmpty()) B->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
	[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Red, 10.f)).IsEnabled(bEnabled).HAlign(HAlign_Center).ContentPadding(FMargin(12, 9)).OnClicked_Lambda([this, Run, bPay]() { Run(); if (bPay && Mode.IsValid()) { Mode->Blip(TEXT("Kasse")); Mode->Save(); } Refresh(); return FReply::Handled(); })[Label(Action, 12, Bone, true, false)]];
	return SNew(SBox).Padding(FMargin(0, 0, 0, 10))[SNew(SBorder).BorderImage(Round(Card, 16.f)).Padding(FMargin(16, 13))[B]];
}

calloway::FKartenblick SCallowayMap::Look(const FGeometry& Geo) const
{
	const FVector2f Size(Geo.GetLocalSize()); calloway::FKartenblick B; B.Breite = Size.X; B.Hoehe = Size.Y; Mode->MapView(B); B.bBild = CallowayPhoto(TEXT("Karte_Stadt")) && CallowayPhoto(TEXT("Karte_Plan"));
	if (Kind == EKind::Navi || !Plan.IsValid())
	{
		// Vorausschauend: Die Stadt dreht sich mit, der Wagen steht unten im Bild
		const float A = FMath::DegreesToRadians(B.Blick); B.Mass = .95f; B.Dreh = calloway::NaviDreh(B.Blick); B.Mitte = {B.Ich.X + FMath::Cos(A) * 45.f, B.Ich.Y + FMath::Sin(A) * 45.f}; B.Bezirk = -1; B.bKompass = true; return B;
	}
	B.bNamen = true; B.Mass = Plan->Zoom; B.Mitte = {Plan->X, Plan->Y}; calloway::Einpassen(B); return B;
}
FReply SCallowayMap::OnMouseWheel(const FGeometry& Geo, const FPointerEvent& Event)
{
	if (Kind != EKind::Plan || !Plan.IsValid() || !Mode.IsValid()) return FReply::Unhandled();
	const FVector2f P(Geo.AbsoluteToLocal(Event.GetScreenSpacePosition())); calloway::FKartenblick B = Look(Geo); const calloway::FPoint Before = calloway::Aufgedeckt(B, P.X, P.Y);
	B.Mass *= FMath::Pow(1.22f, Event.GetWheelDelta()); calloway::Einpassen(B); const calloway::FPoint After = calloway::Aufgedeckt(B, P.X, P.Y); B.Mitte = {B.Mitte.X + Before.X - After.X, B.Mitte.Y + Before.Y - After.Y}; calloway::Einpassen(B);
	Plan->X = B.Mitte.X; Plan->Y = B.Mitte.Y; Plan->Zoom = B.Mass; return FReply::Handled();
}
FReply SCallowayMap::OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event)
{
	if (Kind != EKind::Plan || !Plan.IsValid() || !Mode.IsValid()) return FReply::Unhandled();
	if (Event.GetEffectingButton() == EKeys::RightMouseButton) { Mode->ClearWaypoint(); return FReply::Handled(); }
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
	Grip = FVector2f(Geo.AbsoluteToLocal(Event.GetScreenSpacePosition())); bGrip = true; bDragged = false; return FReply::Handled().CaptureMouse(AsShared());
}
FReply SCallowayMap::OnMouseMove(const FGeometry& Geo, const FPointerEvent& Event)
{
	if (!bGrip || !HasMouseCapture() || !Plan.IsValid() || !Mode.IsValid()) return FReply::Unhandled();
	const FVector2f P(Geo.AbsoluteToLocal(Event.GetScreenSpacePosition())); if (!bDragged && FMath::Abs(P.X - Grip.X) + FMath::Abs(P.Y - Grip.Y) < 6.f) return FReply::Handled();
	calloway::FKartenblick B = Look(Geo); B.Mitte = {B.Mitte.X - (P.X - Grip.X) / B.Mass, B.Mitte.Y - (P.Y - Grip.Y) / B.Mass}; calloway::Einpassen(B); Plan->X = B.Mitte.X; Plan->Y = B.Mitte.Y; Plan->Zoom = B.Mass; Grip = P; bDragged = true; return FReply::Handled();
}
FReply SCallowayMap::OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event)
{
	if (!bGrip || Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
	bGrip = false;
	if (!bDragged && Mode.IsValid())
	{
		// Ein Ziel liegt immer an Land, das Navi sucht den Weg dorthin
		const FVector2f P(Geo.AbsoluteToLocal(Event.GetScreenSpacePosition())); const calloway::FPoint T = calloway::Aufgedeckt(Look(Geo), P.X, P.Y);
		if (calloway::AnLand(T)) { Mode->SetWaypoint(FVector(T.X * 100.0, T.Y * 100.0, 0.0), TEXT("zu deinem Ziel")); Mode->Blip(TEXT("Tippen")); }
	}
	return FReply::Handled().ReleaseMouseCapture();
}
int32 SCallowayMap::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	if (!Mode.IsValid()) return Layer;
	const calloway::FKartenblick B = Look(Geo);
	const auto At = [&Geo](float X, float Y, float W, float H) { return Geo.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y))); };
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush"); using EArt = calloway::FKartenform::EArt; EArt Last = EArt::Feld; float LastThick = -1.f; TArray<FVector2f> Line; Line.SetNum(2);
	for (const calloway::FKartenform& F : calloway::Karte(Mode->Game(), B))
	{
		// Was spaeter kommt, liegt oben. Eine neue Ebene braucht Slate nur, wenn sich die Art der Form aendert.
		if (F.Art != Last || F.Dick != LastThick) { ++Layer; Last = F.Art; LastThick = F.Dick; }
		const FLinearColor Color(FColor(static_cast<uint8>(F.Farbe >> 24), static_cast<uint8>((F.Farbe >> 16) & 255u), static_cast<uint8>((F.Farbe >> 8) & 255u), static_cast<uint8>(F.Farbe & 255u)));
		switch (F.Art)
		{
		case EArt::Linie: Line[0] = FVector2f(F.X, F.Y); Line[1] = FVector2f(F.X2, F.Y2); FSlateDrawElement::MakeLines(Out, static_cast<uint32>(Layer), Geo.ToPaintGeometry(), Line, ESlateDrawEffect::None, Color, true, F.Dick); break;
		case EArt::Kreis: FSlateDrawElement::MakeBox(Out, static_cast<uint32>(Layer), At(F.X - F.X2, F.Y - F.X2, F.X2 * 2.f, F.X2 * 2.f), Round(FLinearColor::White, F.X2), ESlateDrawEffect::None, Color); break;
		case EArt::Feld:
		{
			if (FMath::Abs(F.Dreh) < .01f) { FSlateDrawElement::MakeBox(Out, static_cast<uint32>(Layer), At(F.X - F.X2 * .5f, F.Y - F.Y2 * .5f, F.X2, F.Y2), White, ESlateDrawEffect::None, Color); break; }
			// Gedrehtes Rechteck als dicker Strich, das geht ohne eigene Dreiecke
			const float A = FMath::DegreesToRadians(F.Dreh), X = FMath::Cos(A) * F.X2 * .5f, Y = FMath::Sin(A) * F.X2 * .5f; Line[0] = FVector2f(F.X - X, F.Y - Y); Line[1] = FVector2f(F.X + X, F.Y + Y);
			++Layer; FSlateDrawElement::MakeLines(Out, static_cast<uint32>(Layer), Geo.ToPaintGeometry(), Line, ESlateDrawEffect::None, Color, true, F.Y2); break;
		}
		case EArt::Bild:
			if (const FSlateBrush* Picture = CallowayPhoto(UStr(F.Text))) FSlateDrawElement::MakeRotatedBox(Out, static_cast<uint32>(Layer), At(F.X - F.X2 * .5f, F.Y - F.X2 * .5f, F.X2, F.X2), Picture, ESlateDrawEffect::None, FMath::DegreesToRadians(F.Dreh));
			break;
		case EArt::Text:
		{
			const FSlateFontInfo Type = Font(FMath::Max(6, FMath::RoundToInt32(F.Dick * .75f)), true); const FString Name = UStr(F.Text); const FVector2f S(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Name, Type));
			FSlateDrawElement::MakeText(Out, static_cast<uint32>(Layer), At(F.X - S.X * .5f, F.Y - S.Y * .5f, S.X, S.Y), Name, Type, ESlateDrawEffect::None, Color); break;
		}
		}
	}
	return Layer;
}
TSharedRef<SWidget> SCallowayUi::MapScreen()
{
	const calloway::FGame& G = Mode->Game(); if (!MapPlan.IsValid()) { MapPlan = MakeShared<FCallowayPlan>(); MapPlan->X = calloway::kBildX; MapPlan->Y = calloway::kBildY; }
	const auto Zoom = [this](const TCHAR* Text, TFunction<void()> Run) { return SNew(SBox).WidthOverride(38).HeightOverride(38)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Ink, 19.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked_Lambda([this, Run]() { Run(); if (Mode.IsValid()) Mode->Blip(TEXT("Tippen")); return FReply::Handled(); })[Label(Text, Text[1] ? 11 : 17, Gold, true, false)]]; };
	const auto Scale = [this](float Q) { MapPlan->Zoom = FMath::Clamp(FMath::Max(MapPlan->Zoom, .172f) * Q, .1f, 1.6f); };
	TSharedRef<SHorizontalBox> Key = SNew(SHorizontalBox);
	const auto Note = [&Key](const TCHAR* Text, const FLinearColor& Color) { Key->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(7, 0, 5, 0)[SNew(SBox).WidthOverride(9).HeightOverride(9)[SNew(SImage).Image(Round(Color, 4.5f))]]; Key->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(Text, 10, Bone, false, false)]; };
	Note(TEXT("Ziel"), FLinearColor(FColor(229, 38, 63))); Note(TEXT("Deins"), FLinearColor(FColor(224, 166, 58))); Note(TEXT("Laden"), FLinearColor(FColor(30, 140, 125))); Note(TEXT("Wohnung"), FLinearColor(FColor(122, 58, 160))); Note(TEXT("Versteck"), FLinearColor(FColor(51, 89, 127)));
	TSharedRef<SScrollBox> Side = SNew(SScrollBox);
	for (int32 D = 0; D < calloway::kDistricts; ++D)
	{
		const calloway::FDistrict& X = calloway::Districts()[static_cast<size_t>(D)]; int32 Found = 0; for (const int I : G.Pages) Found += I / calloway::kPagesPerDistrict == D ? 1 : 0;
		Side->AddSlot()[Row(UStr(X.Name), G.OwnsDistrict(D) ? FString::Printf(TEXT("Gehört dir. Buchseiten: %d von %d"), Found, calloway::kPagesPerDistrict) : FString::Printf(TEXT("%s unter %s. Buchseiten: %d von %d"), *UStr(X.Gang), *UStr(X.Chief), Found, calloway::kPagesPerDistrict), TEXT(""), false, []() {})];
	}
	return SNew(SHorizontalBox)
	+ SHorizontalBox::Slot().AutoWidth()
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).WidthOverride(700).HeightOverride(440)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SCallowayMap).Mode(Mode.Get()).Kind(SCallowayMap::EKind::Plan).Plan(MapPlan).Clipping(EWidgetClipping::ClipToBounds)]
				+ SOverlay::Slot()[Frame(TEXT("Karte_Rahmen_Plan"))]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 20, 20)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Zoom(TEXT("+"), [Scale]() { Scale(1.5f); })]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[Zoom(TEXT("-"), [Scale]() { Scale(1.f / 1.5f); })]
					+ SVerticalBox::Slot().AutoHeight()[Zoom(TEXT("Ich"), [this]() { calloway::FKartenblick B; Mode->MapView(B); MapPlan->X = B.Ich.X; MapPlan->Y = B.Ich.Y; MapPlan->Zoom = FMath::Max(MapPlan->Zoom, .8f); })]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Key]
			+ SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right)[Label(TEXT("Rad: Zoom   Klick: Ziel   Rechtsklick: Ziel weg"), 10, Dim, false, false)]
		]
	]
	+ SHorizontalBox::Slot().FillWidth(1).Padding(18, 0, 0, 0)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 12)[Label(TEXT("Port Halden"), 22, Bone, true)]
		+ SVerticalBox::Slot().FillHeight(1)[Side]
	];
}

static const TCHAR* CallowayKinds[calloway::kJobKinds] = {TEXT("Hauptgeschichte"), TEXT("Bezirke erobern"), TEXT("Einzelaufträge"), TEXT("Bodyguard-Geschichten"), TEXT("Geschäfte"), TEXT("Gesucht"), TEXT("Kurierfahrten"), TEXT("Große Coups"), TEXT("Straßenrennen"), TEXT("Kampfabende")};
void SCallowayUi::JobsScreen(SScrollBox& List)
{
	calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const auto Go = [this](TFunction<void()> Do) { return [this, Do]() { Do(); if (Mode.IsValid()) Mode->SetUi(ECallowayUi::Play); }; };
	const auto Head = [&Add](const FString& T) { Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(T, 24, Bone, true)]); };
	const std::vector<int> OpenNow = G.OpenJobs();
	if (Page >= 0)
	{
		Head(CallowayKinds[Page]);
		for (const int J : OpenNow)
		{
			const calloway::FMission& M = calloway::Jobs()[static_cast<size_t>(J)]; if (M.Kind != Page) continue;
			const FString Where = M.District >= 0 ? UStr(calloway::Districts()[static_cast<size_t>(M.District)].Name) + TEXT(". ") : FString();
			Add(Row(UStr(M.Title), FString::Printf(TEXT("%s%s\n%s, %d Respekt"), *Where, *UStr(M.Brief), *Mark(M.Money), M.Respect), J == G.Active ? TEXT("Läuft gerade") : TEXT("Annehmen"), J != G.Active && !Mode->InCombat(), Go([this, J]() { Mode->Game().StartJob(J); }), false));
		}
		return;
	}
	Head(TEXT("Aufträge"));
	const calloway::FMission& Now = G.Mission(); const bool bFree = G.Step().Kind == calloway::EStep::Free;
	Add(Row(UStr(Now.Title), UStr(Now.Brief) + TEXT("\n") + UStr(G.Objective()), TEXT(""), false, []() {}));
	if (G.Active != -1) Add(Row(TEXT("Auftrag abbrechen"), G.StoryDone() || G.StoryLocked() ? TEXT("Kostet nichts. Zurück zum freien Spiel.") : TEXT("Kostet nichts. Die Hauptgeschichte wartet genau dort, wo du warst."), TEXT("Abbrechen"), !Mode->InCombat(), Go([this]() { Mode->Game().LeaveJob(); }), false));
	if (G.StoryLocked()) Add(Label(FString::Printf(TEXT("  Die Geschichte geht weiter, wenn dir %d Bezirke gehören. Du hast %d."), G.DistrictsNeeded(), G.DistrictsOwned()), 12, Gold));
	else if (!G.StoryDone() && !bFree) { const int32 Ch = calloway::Missions()[static_cast<size_t>(G.MissionIndex)].Chapter; Add(Label(FString::Printf(TEXT("  Kapitel %d: %s"), Ch, *UStr(calloway::Chapters()[static_cast<size_t>(Ch - 1)])), 12, Gold)); }
	Add(Row(TEXT("Wagen"), TEXT("Isaak stellt ihn direkt neben dir ab. Taste C geht schneller."), TEXT("Wagen rufen"), !Mode->Driving(), Go([this]() { Mode->CallCar(); }), false));
	for (int32 K = 1; K < calloway::kJobKinds; ++K)
	{
		int32 N = 0, Total = 0; for (const int J : OpenNow) N += calloway::Jobs()[static_cast<size_t>(J)].Kind == K ? 1 : 0;
		int32 Finished = 0; for (const calloway::FMission& M : calloway::Jobs()) if (M.Kind == K) { ++Total; Finished += G.Done.count(M.Id) ? 1 : 0; }
		Add(Row(CallowayKinds[K], FString::Printf(TEXT("%d offen, %d von %d erledigt"), N, Finished, Total), N > 0 ? TEXT("Ansehen") : TEXT(""), true, [this, K]() { Open(EApp::Jobs, K); }, false));
	}
	if (G.DistrictsOwned() > 0) Add(Row(TEXT("Immer was los"), TEXT("Kleine Aufträge ohne Ende, jedes Mal ein anderer."), TEXT("Annehmen"), G.Active != -2 && !Mode->InCombat(), Go([this]() { Mode->Game().StartEndless(); }), false));
}
void SCallowayUi::EmpireScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const bool bDistrict = Page >= 0 && Page < calloway::kDistricts;
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(bDistrict ? UStr(calloway::Districts()[static_cast<size_t>(Page)].Name) : FString(TEXT("Imperium")), 24, Bone, true)]);
	if (!bDistrict)
	{
		Add(Label(TEXT("  Einnahmen: ") + Mark(G.IncomePerMinute()) + TEXT(" pro Minute"), 12, Gold));
		for (int32 D = 0; D < calloway::kDistricts; ++D)
		{
			int32 Own = 0, Income = 0; for (const auto& B : G.Businesses) if (calloway::Locations()[static_cast<size_t>(B.first)].District == D) { ++Own; Income += calloway::Locations()[static_cast<size_t>(B.first)].Income * B.second; }
			Add(Row(UStr(calloway::Districts()[static_cast<size_t>(D)].Name), FString::Printf(TEXT("%d von 5 Geschäften, +%s pro Minute%s"), Own, *Mark(Income), G.OwnsDistrict(D) ? TEXT("") : TEXT("\nErobere den Bezirk, um hier frei zu kaufen.")), Own > 0 || G.OwnsDistrict(D) ? TEXT("Ansehen") : TEXT(""), true, [this, D]() { Open(EApp::Empire, D); }, false));
		}
		return;
	}
	for (int32 L = 0; L < calloway::kLocations; ++L)
	{
		const calloway::FLocation& X = calloway::Locations()[static_cast<size_t>(L)]; if (X.District != Page) continue;
		const auto Own = G.Businesses.find(L); const int32 Cost = G.BusinessCost(L);
		if (Own == G.Businesses.end()) { Add(Row(UStr(X.Name), FString::Printf(TEXT("%s, bringt %s pro Minute"), *UStr(X.Business), *Mark(X.Income)), Cost > 0 ? TEXT("Kaufen: ") + Mark(Cost) : TEXT(""), G.Money >= Cost, [this, L]() { Mode->Game().UpgradeBusiness(L); })); continue; }
		const bool bCapped = Cost == 0 && Own->second < calloway::kMaxBusiness;
		Add(Row(UStr(X.Name), FString::Printf(TEXT("%s, Stufe %d, +%s pro Minute%s"), *UStr(X.Business), Own->second, *Mark(X.Income * Own->second), bCapped ? TEXT("\nMehr Stufen gibt es über die Aufträge dieses Geschäfts.") : TEXT("")), Cost > 0 ? TEXT("Ausbauen: ") + Mark(Cost) : TEXT(""), G.Money >= Cost, [this, L]() { Mode->Game().UpgradeBusiness(L); }));
		Add(Row(TEXT("Hinfahren lassen"), TEXT("Schnellreise zu deinem Geschäft."), TEXT("Los"), !Mode->InCombat(), [this, L]() { Mode->Ride(L); }, false));
	}
}

// ---------------------------------------------------------------- Offene Stadt
static const TCHAR* CallowayShopKinds[] = {TEXT("Schuhladen"), TEXT("Herrenschneider"), TEXT("Hutsalon"), TEXT("Barbier"), TEXT("Waffen"), TEXT("Wagen"), TEXT("Essen"), TEXT("Kiosk"), TEXT("Apotheke"), TEXT("Blumen")};
static int32 CallowaySlot(calloway::EGood K) { return K == calloway::EGood::Anzug ? 0 : K == calloway::EGood::Hut ? 1 : K == calloway::EGood::Schuhe ? 2 : -1; }
static FString CallowayDistrict(int32 X, int32 Y) { return UStr(calloway::Districts()[static_cast<size_t>(calloway::DistrictAt(X, Y))].Name); }

void SCallowayUi::GarageScreen(SScrollBox& List, bool bAtHideout)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(TEXT("Garage"), 24, Bone, true)]);
	for (const calloway::FCarType& C : calloway::Cars())
	{
		const bool bOwn = G.Owns(C.Id), bNow = G.Car == C.Id; if (bAtHideout && !bOwn) continue;
		FString Dealer; if (!bOwn) for (const calloway::FShop& S : calloway::Shops()) for (const int I : S.Goods) if (calloway::Goods()[static_cast<size_t>(I)].Id == C.Id) Dealer = UStr(S.Name);
		const std::string Id = C.Id;
		Add(Row(UStr(C.Name), FString::Printf(TEXT("%d km/h, Auftreten %d%s"), C.TopKmh, C.Style, bOwn ? TEXT("") : *(TEXT("\n") + Mark(C.Price) + TEXT(" bei ") + Dealer)), bNow ? TEXT("Gewählt") : bOwn ? TEXT("Nehmen") : TEXT(""), !bNow && !Mode->InCombat(), [this, Id]() { if (Mode->Game().SelectCar(Id) && !Mode->Driving()) Mode->CallCar(); }, false));
	}
	Add(Label(TEXT("  Neuen Lack gibt es in den Werkstätten."), 12, Gold));
}
void SCallowayUi::CityScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const auto Head = [&Add](const FString& T, int32 Size) { Add(SNew(SBox).Padding(FMargin(6, 8, 0, 12))[Label(T, Size, Bone, true)]); };
	const auto Go = [this](const FVector& At, const FString& Name) { return [this, At, Name]() { Mode->SetWaypoint(At, Name); Mode->SetUi(ECallowayUi::Play); }; };
	Head(TEXT("Stadt"), 24);
	if (G.Wanted() > 0) Add(Row(FString::Printf(TEXT("Gesucht, Stufe %d von %d"), G.Wanted(), calloway::kMaxWanted), G.CanBribe() ? TEXT("Helene Falk kann die Akte verschwinden lassen.") : TEXT("Fahr außer Sicht oder geh ungesehen in ein Versteck."), G.CanBribe() ? TEXT("Anrufen: ") + Mark(G.BribeCost()) : TEXT(""), G.Money >= G.BribeCost(), [this]() { Mode->BribePolice(); }));
	Add(Row(TEXT("Überraschende Anrufe"), G.Quiet ? TEXT("Aus. Niemand stört dich.") : TEXT("An. Ab und zu klingelt es unterwegs."), G.Quiet ? TEXT("Einschalten") : TEXT("Nicht stören"), true, [this]() { Mode->Game().Quiet = !Mode->Game().Quiet; Mode->Save(); }, false));
	Add(Row(TEXT("Sammlung"), FString::Printf(TEXT("%.0f %% gesammelt. Auftreten: %d"), G.Collection(), G.Style()), TEXT(""), false, []() {}));
	if (Mode->HasWaypoint()) Add(Row(TEXT("Navi"), TEXT("Führt gerade zu deinem eigenen Ziel."), TEXT("Navi zurücksetzen"), true, [this]() { Mode->ClearWaypoint(); }, false));
	Head(TEXT("Läden"), 18);
	for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) { const calloway::FShop& S = calloway::Shops()[static_cast<size_t>(I)]; Add(Row(UStr(S.Name), FString::Printf(TEXT("%s, %s"), CallowayShopKinds[static_cast<int32>(S.Kind)], *CallowayDistrict(S.CellX, S.CellY)), TEXT("Navi"), true, Go(ACallowayCity::ShopPoint(I), UStr(S.Name)), false)); }
	Head(TEXT("Verstecke"), 18);
	for (int32 I = 0; I < static_cast<int32>(calloway::Hideouts().size()); ++I) { const calloway::FHideout& H = calloway::Hideouts()[static_cast<size_t>(I)]; const calloway::FLocation& L = calloway::Locations()[static_cast<size_t>(H.Location)]; Add(Row(UStr(H.Name), CallowayDistrict(L.CellX, L.CellY) + (G.Home == H.Id ? TEXT(". Dein Zuhause.") : G.Owns(H.Id) ? TEXT(". Gehört dir.") : TEXT(". Zu verkaufen, sobald dir das Geschäft dort gehört.")), TEXT("Navi"), true, Go(ACallowayCity::HideoutPoint(I), UStr(H.Name)), false)); }
}
// ---------------------------------------------------------------- Chats, Hafenblick, Radio, Immobilien
TSharedRef<SWidget> SCallowayUi::Avatar(const FString& Name, float Size)
{
	uint32 H = 7; for (const TCHAR C : Name) H = H * 31 + static_cast<uint32>(C);
	const FLinearColor Tone = Name.StartsWith(TEXT("Lucian")) ? Red : FLinearColor::MakeFromHSV8(static_cast<uint8>(H % 256), 130, 95);
	return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[SNew(SBorder).BorderImage(Round(Tone, Size * .5f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(Name.Left(1), FMath::RoundToInt32(Size * .38f), FLinearColor::White, true, false)]];
}
TSharedRef<SWidget> SCallowayUi::Bubble(const FString& Text, bool bMine)
{
	return SNew(SBox).Padding(FMargin(bMine ? 46 : 0, 4, bMine ? 0 : 46, 4)).HAlign(bMine ? HAlign_Right : HAlign_Left)
		[SNew(SBorder).BorderImage(Round(bMine ? FLinearColor(.02f, .16f, .42f) : FLinearColor(.045f, .042f, .05f), 18.f)).Padding(FMargin(15, 10))[Label(Text, 13, bMine ? FLinearColor::White : Bone)]];
}
TSharedRef<SWidget> SCallowayUi::Tap(const FString& Text, const FLinearColor& Color, bool bEnabled, TFunction<void()> Run)
{
	return SNew(SButton).IsFocusable(false).ButtonStyle(Style(Color, 16.f)).IsEnabled(bEnabled).ContentPadding(FMargin(14, 9)).OnClicked_Lambda([this, Run]() { Run(); if (Mode.IsValid()) { Mode->Blip(TEXT("Tippen")); Mode->Save(); } Refresh(); return FReply::Handled(); })[Label(Text, 12, Bone, true)];
}
void SCallowayUi::ChatScreen(SScrollBox& List)
{
	calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const auto& All = calloway::Chats();
	if (Page >= 0 && G.ChatOpen(Page))
	{
		const calloway::FChat& C = All[static_cast<size_t>(Page)]; const auto Answer = G.Answers.find(C.Id);
		Add(SNew(SBox).HAlign(HAlign_Center).Padding(FMargin(0, 6, 0, 4))[Avatar(UStr(C.Who), 62.f)]);
		Add(SNew(SBox).HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 18))[Label(UStr(C.Who), 15, Bone, true)]);
		Add(Bubble(UStr(C.Text), false));
		if (Answer != G.Answers.end()) { const calloway::FChatReply& X = C.Replies[static_cast<size_t>(Answer->second)]; Add(Bubble(UStr(X.Text), true)); Add(Bubble(UStr(X.Answer), false)); return; }
		Add(SNew(SBox).Padding(FMargin(4, 26, 0, 8))[Label(TEXT("Antworten"), 11, Dim)]);
		const int32 Chat = Page;
		for (int32 I = 0; I < static_cast<int32>(C.Replies.size()); ++I) Add(SNew(SBox).Padding(FMargin(0, 0, 0, 8))[Tap(UStr(C.Replies[static_cast<size_t>(I)].Text), FLinearColor(.02f, .16f, .42f), true, [this, Chat, I]() { Mode->Game().AnswerChat(Chat, I); })]);
		return;
	}
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(TEXT("Nachrichten"), 24, Bone, true)]);
	for (int32 I = static_cast<int32>(All.size()); I-- > 0;)
	{
		if (!G.ChatOpen(I)) continue;
		const calloway::FChat& C = All[static_cast<size_t>(I)]; const auto A = G.Answers.find(C.Id); const bool bNew = A == G.Answers.end();
		const FString Last = UStr(bNew ? C.Text : C.Replies[static_cast<size_t>(A->second)].Answer);
		Add(SNew(SBox).Padding(FMargin(0, 0, 0, 6))[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Card, 16.f)).ContentPadding(FMargin(12, 10)).OnClicked_Lambda([this, I]() { Open(EApp::Messages, I); return FReply::Handled(); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Avatar(UStr(C.Who), 44.f)]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(12, 0, 0, 0)[SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Label(UStr(C.Who) + (bNew ? TEXT("  neu") : TEXT("")), 14, bNew ? FLinearColor::White : Bone, true)] + SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[Label(Last.Len() > 58 ? Last.Left(56) + TEXT(" …") : Last, 11, Dim)]]
		]]);
	}
	for (size_t I = G.Inbox.size(); I-- > 0;) { Add(Row(UStr(G.Inbox[I].Who), UStr(G.Inbox[I].Text), TEXT(""), false, []() {})); G.Inbox[I].Read = true; }
}
void SCallowayUi::SocialScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const auto& All = calloway::Posts(); const int32 N = static_cast<int32>(All.size());
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 2))[Label(TEXT("Hafenblick"), 26, Bone, true)]);
	Add(SNew(SBox).Padding(FMargin(6, 0, 0, 16))[Label(FString::Printf(TEXT("lucian.calloway, %s Follower"), *Digits(G.Followers())), 12, Gold)]);
	for (int32 I = 0; I < N; ++I) if (G.CanPublish(I)) { const calloway::FPost& P = All[static_cast<size_t>(I)]; Add(Row(TEXT("Neuer Beitrag: ") + UStr(P.Picture), UStr(P.Text), TEXT("Posten"), true, [this, I]() { Mode->Game().Publish(I); Mode->Blip(TEXT("Erfolg")); Mode->Save(); }, false)); }
	const auto Post = [&](int32 I)
	{
		const calloway::FPost& P = All[static_cast<size_t>(I)]; const bool bLiked = G.Social.count("herz_" + P.Id) != 0, bSaid = G.Social.count("wort_" + P.Id) != 0;
		TSharedRef<SVerticalBox> B = SNew(SVerticalBox);
		B->AddSlot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Avatar(UStr(P.Who), 34.f)] + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(10, 0, 0, 0)[Label(UStr(P.Who), 13, Bone, true)]];
		// Das Bild: liegt es als Datei vor, wird es gezeigt, sonst eine Farbflaeche mit Titel.
		const FSlateBrush* Photo = CallowayPhoto(UStr(P.Id)); uint32 H = 3; for (const char C : P.Id) H = H * 33 + static_cast<uint32>(static_cast<uint8>(C));
		B->AddSlot().AutoHeight().Padding(0, 10)[SNew(SBox).HeightOverride(190)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SBorder).BorderImage(Photo ? Photo : Round(FLinearColor::MakeFromHSV8(static_cast<uint8>(H % 256), 120, 60), 14.f))[SNew(SBox)]]
			+ SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Left).Padding(FMargin(14, 12))[Label(UStr(P.Picture), Photo ? 11 : 17, FLinearColor(1.f, 1.f, 1.f, .85f), true)]
		]];
		B->AddSlot().AutoHeight()[Label(UStr(P.Text), 13, Bone)];
		if (P.Own) B->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Label(FString::Printf(TEXT("%s Herzen"), *Digits(G.Likes(I))), 12, Gold, true)];
		else B->AddSlot().AutoHeight().Padding(0, 10, 0, 0).HAlign(HAlign_Left)[Tap(FString::Printf(TEXT("♥ %s"), *Digits(G.Likes(I))), bLiked ? Red : FLinearColor(.05f, .045f, .05f), true, [this, I]() { Mode->Game().Like(I); })];
		for (const calloway::FLine& C : P.Comments) B->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Label(UStr(C.Who) + TEXT(": ") + UStr(C.Text), 12, FLinearColor(.6f, .54f, .48f))];
		if (bSaid) B->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[Label(TEXT("Du: ") + UStr(P.Reply), 12, Bone, true)];
		else if (!P.Reply.empty()) B->AddSlot().AutoHeight().Padding(0, 10, 0, 0)[Tap(TEXT("Schreiben: ") + UStr(P.Reply), FLinearColor(.05f, .045f, .05f), true, [this, I]() { Mode->Game().Comment(I); })];
		Add(SNew(SBox).Padding(FMargin(0, 0, 0, 14))[SNew(SBorder).BorderImage(Round(Card, 18.f)).Padding(FMargin(14, 13))[B]]);
	};
	for (int32 I = N; I-- > 0;) if (G.PostVisible(I)) Post(I);
}
void SCallowayUi::RadioScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(TEXT("Radio"), 24, Bone, true)]);
	for (const calloway::FStation& S : calloway::Stations()) { const bool bOn = G.Radio == S.Id; const std::string Id = S.Id; Add(Row(UStr(S.Name) + (bOn ? TEXT("  läuft") : TEXT("")), UStr(S.Text) + TEXT(" Mit ") + UStr(S.Host) + TEXT("."), bOn ? TEXT("Läuft gerade") : TEXT("Einschalten"), !bOn, [this, Id]() { Mode->Tune(Id); }, false)); }
	Add(Row(TEXT("Stille"), TEXT("Nur der Regen und die Stadt."), G.Radio.empty() ? TEXT("Radio ist aus") : TEXT("Ausschalten"), !G.Radio.empty(), [this]() { Mode->Tune(""); }, false));
}
void SCallowayUi::EstateRows(SScrollBox& List, int32 I, bool bHere)
{
	const calloway::FGame& G = Mode->Game(); const calloway::FEstate& E = calloway::Estates()[static_cast<size_t>(I)]; const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const bool bHas = G.Holds(I); const auto H = G.Property.find(E.Id); const int32 Share = bHas ? H->second.Share : 0, Cost = G.ShareCost(I);
	Add(SNew(SBox).Padding(FMargin(6, 4, 0, 4))[Label(UStr(E.Name), 26, Bone, true)]);
	Add(SNew(SBox).Padding(FMargin(6, 0, 0, 12))[Label(UStr(E.Text), 13, Gold)]);
	if (!bHere) Add(Row(CallowayDistrict(E.CellX, E.CellY), TEXT("Unterschreiben kannst du hier am Telefon."), TEXT("Navi"), true, [this, I]() { Mode->SetWaypoint(ACallowayCity::EstatePoint(I), UStr(calloway::Estates()[static_cast<size_t>(I)].Name)); Mode->SetUi(ECallowayUi::Play); }, false));
	if (E.Club)
	{
		if (bHas) Add(Row(Share > 0 ? FString::Printf(TEXT("Dir gehören %d %%"), Share) : FString(TEXT("Du hast den Laden gepachtet")), FString::Printf(TEXT("Stufe %d von %d. Bringt dir im Schnitt %s je Abend."), H->second.Level, calloway::kMaxClubLevel, *Mark(G.EstateBalance(I))), TEXT(""), false, []() {}));
		else Add(Row(TEXT("Pachten"), FString::Printf(TEXT("Kostet %s je Abend, der ganze Gewinn ist deiner. Im Schnitt bleiben %s."), *Mark(E.Rent), *Mark(E.Profit - E.Rent)), TEXT("Pachten"), true, [this, I]() { Mode->Game().RentEstate(I); }));
		if (Cost > 0) Add(Row(FString::Printf(TEXT("%d %% kaufen"), calloway::kShareStep), Share > 0 ? TEXT("Mehr Anteil, mehr Gewinn.") : bHas ? TEXT("Dann wirst du Teilhaber statt Pächter. Der Gewinn richtet sich nach deinem Anteil.") : TEXT("Du wirst Teilhaber und bekommst jeden Abend deinen Anteil am Gewinn."), Mark(Cost), G.Money >= Cost, [this, I]() { Mode->Game().BuyShare(I); }));
		if (const int32 Up = G.ClubUpgradeCost(I)) Add(Row(TEXT("Ausbauen"), TEXT("Bessere Band, besseres Licht: ein Viertel mehr Gewinn."), Mark(Up), G.Money >= Up, [this, I]() { Mode->Game().UpgradeClub(I); }));
		if (bHas && bHere) Add(Row(TEXT("Runde aufs Haus"), TEXT("Einmal je Abend. Davon redet morgen die Stadt."), TEXT("Feiern"), true, [this, I]() { Mode->Game().Party(I); }));
	}
	else
	{
		if (bHas && bHere) Add(Row(TEXT("Schlafen"), TEXT("Speichert, heilt und macht diese Wohnung zu deinem Zuhause."), TEXT("Hinlegen"), true, [this]() { Mode->SleepHere(); }, false));
		if (bHas) Add(Row(Share > 0 ? TEXT("Gehört dir") : TEXT("Gemietet"), Share > 0 ? FString(TEXT("Keine Miete, kein Vermieter, keine Hausordnung.")) : Mark(E.Rent) + TEXT(" je Abend"), TEXT(""), false, []() {}));
		else Add(Row(TEXT("Mieten"), TEXT("Einziehen, schlafen, untertauchen. Bezahlt wird abends."), Mark(E.Rent) + TEXT(" je Abend"), true, [this, I]() { Mode->Game().RentEstate(I); }));
		if (Cost > 0) Add(Row(TEXT("Kaufen"), TEXT("Danach zahlst du nie wieder Miete."), Mark(Cost), G.Money >= Cost, [this, I]() { Mode->Game().BuyShare(I); }));
	}
	if (bHas) Add(Row(Share > 0 ? TEXT("Verkaufen") : TEXT("Kündigen"), Share > 0 ? TEXT("Neun Zehntel des Kaufpreises bekommst du zurück.") : TEXT("Kostet nichts."), Share > 0 ? Mark(G.LeaveValue(I)) : FString(TEXT("Kündigen")), true, [this, I]() { Mode->Game().LeaveEstate(I); }));
}
void SCallowayUi::EstateScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	if (Page >= 0) { EstateRows(List, Page, false); return; }
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 4))[Label(TEXT("Immobilien"), 24, Bone, true)]);
	const int32 Sum = G.EveningBalance(); Add(SNew(SBox).Padding(FMargin(6, 0, 0, 12))[Label(Sum >= 0 ? TEXT("Im Schnitt +") + Mark(Sum) + TEXT(" je Abend. Ein Abend dauert zehn Minuten.") : TEXT("Miete: ") + Mark(-Sum) + TEXT(" je Abend. Ein Abend dauert zehn Minuten."), 12, Gold)]);
	for (const bool bClub : {true, false})
	{
		Add(SNew(SBox).Padding(FMargin(6, 8, 0, 12))[Label(bClub ? TEXT("Clubs") : TEXT("Wohnungen"), 18, Bone, true)]);
		for (int32 I = 0; I < static_cast<int32>(calloway::Estates().size()); ++I)
		{
			const calloway::FEstate& E = calloway::Estates()[static_cast<size_t>(I)]; if (E.Club != bClub) continue;
			const auto H = G.Property.find(E.Id); const FString State = H == G.Property.end() ? TEXT("Ab ") + Mark(E.Rent) + TEXT(" je Abend") : H->second.Share == 0 ? FString(TEXT("Gemietet")) : FString::Printf(TEXT("Dir gehören %d %%"), H->second.Share);
			Add(Row(UStr(E.Name), CallowayDistrict(E.CellX, E.CellY) + TEXT(". ") + State, TEXT("Ansehen"), true, [this, I]() { Page = I; }, false));
		}
	}
}
void SCallowayUi::ShopScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const int32 Shop = Mode->OpenShop(); const calloway::FShop& S = calloway::Shops()[static_cast<size_t>(Shop)];
	const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	Add(SNew(SBox).Padding(FMargin(6, 4, 0, 4))[Label(UStr(S.Name), 26, Bone, true)]);
	Add(SNew(SBox).Padding(FMargin(6, 0, 0, 14))[Label(UStr(S.Keeper) + (G.OwnsDistrict(calloway::DistrictAt(S.CellX, S.CellY)) ? TEXT(". Dein Bezirk: 20 % Rabatt.") : TEXT("")), 13, Gold)]);
	for (const int I : S.Goods)
	{
		const calloway::FGood& X = calloway::Goods()[static_cast<size_t>(I)]; const int32 Slot = CallowaySlot(X.Kind); const bool bOnce = Slot >= 0 || X.Kind == calloway::EGood::Waffe || X.Kind == calloway::EGood::Wagen, bOwn = bOnce && G.Owns(X.Id);
		FString Info;
		switch (X.Kind)
		{
		case calloway::EGood::Waffe: { const calloway::FWeapon& W = calloway::Weapons()[static_cast<size_t>(calloway::FindWeapon(X.Ref))]; Info = FString::Printf(TEXT("%d Schuss im Magazin%s. Eine Packung Munition liegt bei."), W.Magazine, W.Noise == 0 ? TEXT(", macht keinen Lärm") : TEXT("")); break; }
		case calloway::EGood::Munition: { const calloway::FWeapon& W = calloway::Weapons()[static_cast<size_t>(calloway::FindWeapon(X.Ref))]; const auto A = G.Ammo.find(X.Ref); Info = G.Owns(X.Ref) ? FString::Printf(TEXT("%d Schuss. Du hast %d von %d."), W.Pack, A == G.Ammo.end() ? 0 : A->second, W.MaxAmmo) : FString(TEXT("Dafür brauchst du erst die Waffe.")); break; }
		case calloway::EGood::Wagen: { const calloway::FCarType& C = calloway::Cars()[static_cast<size_t>(calloway::FindCar(X.Ref))]; Info = FString::Printf(TEXT("%d km/h, Auftreten %d"), C.TopKmh, C.Style); break; }
		case calloway::EGood::Essen: Info = TEXT("Füllt dein Leben wieder auf."); break;
		case calloway::EGood::Lack: Info = TEXT("Neuer Lack für den Wagen, den du gerade fährst."); break;
		case calloway::EGood::Dienst: Info = X.Id == "zeitung" ? TEXT("In den Kleinanzeigen steht, wo eine Buchseite liegt.") : X.Id == "rasur" ? TEXT("Danach erkennt dich so schnell keiner.") : TEXT(""); break;
		default: Info = FString::Printf(TEXT("Auftreten %d"), X.Style); break;
		}
		const std::string Id = X.Id;
		if (bOwn && Slot >= 0) { const bool bWorn = G.Worn[Slot] == X.Id; Add(Row(UStr(X.Name), Info, bWorn ? TEXT("Trägst du") : TEXT("Anziehen"), !bWorn, [this, Slot, Id]() { Mode->Game().Wear(Slot, Id); }, false)); continue; }
		Add(Row(UStr(X.Name), Info, bOwn ? FString(TEXT("Gehört dir")) : Mark(G.Price(Shop, I)), G.CanBuy(Shop, I), [this, I]() { Mode->BuyHere(I); }));
	}
}
void SCallowayUi::HideoutScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const int32 Here = Mode->OpenHideout(); const calloway::FHideout& H = calloway::Hideouts()[static_cast<size_t>(Here)];
	const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; }; const auto Head = [&Add](const FString& T) { Add(SNew(SBox).Padding(FMargin(6, 10, 0, 12))[Label(T, 20, Bone, true)]); };
	Add(SNew(SBox).Padding(FMargin(6, 4, 0, 14))[Label(UStr(H.Name), 26, Bone, true)]);
	if (!G.Owns(H.Id))
	{
		const int32 Cost = G.HideoutCost(Here);
		Add(Row(TEXT("Neues Versteck"), Cost > 0 ? TEXT("Schlafen, umziehen, untertauchen.") : TEXT("Erst muss dir das Geschäft hier gehören."), Cost > 0 ? TEXT("Kaufen: ") + Mark(Cost) : TEXT(""), G.Money >= Cost, [this, Here]() { Mode->Game().BuyHideout(Here); }));
		return;
	}
	Add(Row(TEXT("Schlafen"), G.Wanted() > 0 && G.Seen() ? TEXT("Sie haben dich gesehen. Die Fahndung läuft weiter.") : TEXT("Speichert, heilt und lässt die Polizei dich vergessen."), TEXT("Hinlegen"), true, [this]() { Mode->SleepHere(); }, false));
	Head(TEXT("Waffenschrank"));
	for (int32 K = 1; K < calloway::kCarry; ++K)
	{
		Add(Label(FString::Printf(TEXT("  Platz %d: %s"), K + 1, G.Carry[K].empty() ? TEXT("leer") : *UStr(calloway::Weapons()[static_cast<size_t>(calloway::FindWeapon(G.Carry[K]))].Name)), 13, Gold));
		for (const calloway::FWeapon& W : calloway::Weapons()) if (W.Pack > 0 && G.Owns(W.Id) && G.Carry[K] != W.Id) { const std::string Id = W.Id; const auto A = G.Ammo.find(Id); Add(Row(UStr(W.Name), FString::Printf(TEXT("%d Schuss"), A == G.Ammo.end() ? 0 : A->second), FString::Printf(TEXT("Auf Platz %d"), K + 1), true, [this, K, Id]() { Mode->Game().SetCarry(K, Id); Mode->Save(); }, false)); }
	}
	Head(TEXT("Kleiderschrank"));
	static const TCHAR* Slots[] = {TEXT("Alter Anzug"), TEXT("Alter Hut"), TEXT("Alte Schuhe")};
	for (int32 K = 0; K < 3; ++K) if (!G.Worn[K].empty()) Add(Row(Slots[K], TEXT("So bist du zurückgekommen."), TEXT("Anziehen"), true, [this, K]() { Mode->Game().Wear(K, ""); }, false));
	for (const calloway::FGood& X : calloway::Goods()) { const int32 Slot = CallowaySlot(X.Kind); if (Slot < 0 || !G.Owns(X.Id)) continue; const bool bWorn = G.Worn[Slot] == X.Id; const std::string Id = X.Id; Add(Row(UStr(X.Name), FString::Printf(TEXT("Auftreten %d"), X.Style), bWorn ? TEXT("Trägst du") : TEXT("Anziehen"), !bWorn, [this, Slot, Id]() { Mode->Game().Wear(Slot, Id); }, false)); }
	GarageScreen(List, true);
}
TSharedRef<SWidget> SCallowayUi::Place()
{
	if (!Mode.IsValid() || Mode->Ui != ECallowayUi::Place) return SNew(SBox);
	TSharedRef<SScrollBox> List = SNew(SScrollBox);
	if (Mode->OpenShop() >= 0) ShopScreen(*List); else if (Mode->OpenHideout() >= 0) HideoutScreen(*List); else if (Mode->OpenEstate() >= 0) EstateRows(*List, Mode->OpenEstate(), true);
	return SNew(SVerticalBox)
	+ SVerticalBox::Slot().FillHeight(1)[List]
	+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Card, 10.f)).HAlign(HAlign_Center).ContentPadding(FMargin(12, 11)).OnClicked_Lambda([this]() { if (Mode.IsValid()) Mode->TogglePhone(); return FReply::Handled(); })[Label(TEXT("Gehen [Tab]"), 13, Bone, true, false)]];
}

TSharedRef<SWidget> SCallowayUi::Screen()
{
	if (!Mode.IsValid()) return SNew(SBox);
	if (App == EApp::Home) return HomeScreen();
	if (App == EApp::Map) return MapScreen();
	calloway::FGame& G = Mode->Game();
	TSharedRef<SScrollBox> List = SNew(SScrollBox);
	const auto Add = [&List](TSharedRef<SWidget> W) { List->AddSlot()[W]; };
	const auto Head = [&Add](const TCHAR* T) { Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(T, 24, Bone, true)]); };
	switch (App)
	{
	case EApp::Jobs: JobsScreen(*List); break;
	case EApp::Messages: ChatScreen(*List); break;
	case EApp::Social: SocialScreen(*List); break;
	case EApp::Radio: RadioScreen(*List); break;
	case EApp::Estate: EstateScreen(*List); break;
	case EApp::Guards:
	{
		Head(TEXT("Bodyguards")); Add(Label(FString::Printf(TEXT("  %d von %d Plätzen an deiner Seite"), G.ActiveGuards(), G.MaxActiveGuards()), 12, Gold));
		for (size_t I = 0; I < G.Guards.size(); ++I)
		{
			const calloway::FGuard& X = G.Guards[I]; const int32 Cost = G.GuardUpgradeCost(I);
			Add(Row(UStr(X.Name), FString::Printf(TEXT("%s, Stufe %d"), *UStr(calloway::GuardClassName(X.Class)), X.Level), Cost > 0 ? TEXT("Trainieren: ") + Mark(Cost) : TEXT(""), G.Money >= Cost, [this, I]() { Mode->Game().UpgradeGuard(I); }));
			Add(Row(X.Active ? TEXT("Ist an deiner Seite") : TEXT("Hat frei"), TEXT(""), X.Active ? TEXT("Freigeben") : TEXT("Mitnehmen"), X.Active || G.ActiveGuards() < G.MaxActiveGuards(), [this, I]() { Mode->Game().ToggleGuard(I); }));
		}
		if (G.GuardCost() > 0) Add(Row(TEXT("Neuen Bodyguard anheuern"), TEXT("Isaak sucht jemanden aus, dem er vertraut."), Mark(G.GuardCost()), G.Money >= G.GuardCost(), [this]() { Mode->Game().HireGuard(); }));
		break;
	}
	case EApp::Empire: EmpireScreen(*List); break;
	case EApp::Gear:
		Head(TEXT("Schneider"));
		Add(Row(TEXT("Waffenpflege, für alle Waffen"), FString::Printf(TEXT("Stufe %d, %d Schaden"), G.Weapon, FMath::RoundToInt32(G.BossStats().Damage)), G.WeaponCost() > 0 ? TEXT("Verbessern: ") + Mark(G.WeaponCost()) : TEXT(""), G.Money >= G.WeaponCost(), [this]() { Mode->Game().UpgradeWeapon(); }));
		Add(Row(TEXT("Anzug mit Schutzfutter"), FString::Printf(TEXT("Stufe %d, %d Leben"), G.Vest, FMath::RoundToInt32(G.BossStats().Health)), G.VestCost() > 0 ? TEXT("Verbessern: ") + Mark(G.VestCost()) : TEXT(""), G.Money >= G.VestCost(), [this]() { Mode->Game().UpgradeVest(); }));
		for (const calloway::FWeapon& W : calloway::Weapons()) if (G.Owns(W.Id)) { const auto A = G.Ammo.find(W.Id); Add(Row(UStr(W.Name), W.Pack == 0 ? FString(TEXT("Immer genug Munition")) : FString::Printf(TEXT("%d von %d Schuss. Nachschub gibt es beim Händler."), A == G.Ammo.end() ? 0 : A->second, W.MaxAmmo), TEXT(""), false, []() {})); }
		break;
	case EApp::Garage: GarageScreen(*List, false); break;
	case EApp::City: CityScreen(*List); break;
	default:
		Head(TEXT("System"));
		Add(Row(TEXT("Spielstand"), TEXT("Das Spiel speichert nach jedem Schritt von selbst."), TEXT("Jetzt speichern"), true, []() {}));
		Add(Row(TEXT("Feierabend"), TEXT("Speichert und beendet das Spiel."), TEXT("Beenden"), true, [this]() { Mode->Quit(); }));
		OptionRows(Add);
		Add(Row(TEXT("Steuerung"), CallowayKeys, TEXT(""), false, []() {}));
	}
	return List;
}
