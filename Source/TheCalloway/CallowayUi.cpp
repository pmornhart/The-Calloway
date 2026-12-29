#include "CallowayUi.h"
#include <array>
#include <map>
#include "Brushes/SlateRoundedBoxBrush.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayMode.h"
#include "Core/CallowayLage.h"
#include "Core/CallowayNavi.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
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
#include "Engine/World.h"
#include "Components/PointLightComponent.h"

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
	/** Kleiner als 13 (17 Bildpunkte bei 1080) liest es am Bildschirm keiner. */
	FSlateFontInfo Font(int32 Size, bool bBold = false, int32 Spacing = 0) { Size = FMath::Max(Size, 13); return FontFile(bBold ? TEXT("LibreFranklinFett.ttf") : TEXT("LibreFranklin.ttf"), Size, bBold, Spacing); }
	FSlateFontInfo Fancy(int32 Size, int32 Spacing = 0) { return FontFile(TEXT("Limelight.ttf"), Size, true, Spacing); }
	/** Brushes muessen laenger leben als die Widgets, deshalb ein dauerhafter Vorrat. */
	const FSlateBrush* Round(const FLinearColor& C, float Radius)
	{
		// Wird in jedem Bild hundertfach gefragt, deshalb Zahlen statt Text als Schluessel
		static std::map<std::array<float, 5>, TSharedPtr<FSlateRoundedBoxBrush>> Pool;
		TSharedPtr<FSlateRoundedBoxBrush>& B = Pool[{C.R, C.G, C.B, C.A, Radius}];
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
	const TCHAR* const CallowayPads = TEXT("Controller: linker Stick gehen und lenken, rechter Stick schauen. LT zielen und bremsen, RT schießen und Gas. X sprechen, B ein- und aussteigen, Y Telefon, RB zuschlagen und Handbremse, L3 im Wagen Hupe, LB nächste Waffe, Steuerkreuz rechts nachladen, runter Wagen rufen. Menü-Taste: Pause.");
	/** Taste fuer Hinweise, zum Beispiel „E“. */
	FString Hot(ECallowayKey A) { return UCallowayInstance::Options().KeyName(A); }
	/** 1234567 wird 1.234.567. Unreal trennt je nach Sprache mit einem schmalen Leerzeichen, das unsere Schrift nicht hat. */
	FString Digits(int64 M)
	{
		FString T = FString::Printf(TEXT("%lld"), static_cast<long long>(M < 0 ? -M : M));
		for (int32 I = T.Len() - 3; I > 0; I -= 3) T.InsertAt(I, TEXT("."));
		return M < 0 ? TEXT("-") + T : T;
	}
	/** Anzeige in km/h. Die Stadt ist verkleinert, die Zahl im Tacho passt deshalb zu echten Wagen von 2015. */
	int32 Tacho(float Kmh) { return FMath::RoundToInt32(FMath::Abs(Kmh) * 2.4f); }
	FString Mark(int64 M) { return Digits(M) + TEXT(" Mark"); }
}
using namespace CallowayUi;

/** Liegt ueber allem, solange auf eine neue Taste gewartet wird, und faengt dabei die Maustasten ab. */
class SCallowayCatch : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCallowayCatch) {}
		SLATE_ARGUMENT(TFunction<void(const FKey&)>, Run)
		SLATE_ARGUMENT(TSharedPtr<SWidget>, Inside)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs) { Run = InArgs._Run; ChildSlot[InArgs._Inside.ToSharedRef()]; }
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event) override { if (Run) Run(Event.GetEffectingButton()); return FReply::Handled(); }
private:
	TFunction<void(const FKey&)> Run;
};

void SCallowayUi::Construct(const FArguments& InArgs)
{
	Mode = InArgs._Mode; for (float& B : Born) B = -1.f;
	const auto Vis = [this](TFunction<bool(const ACallowayMode&)> Test, bool bHit) { return TAttribute<EVisibility>::CreateLambda([this, Test, bHit]() { return Mode.IsValid() && Test(*Mode) ? (bHit ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible) : EVisibility::Collapsed; }); };
	SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot
	[
		SNew(SOverlay)
		// Kinobalken oben und unten, sie fahren in Szenen weich herein
		+ SOverlay::Slot().VAlign(VAlign_Top)[SNew(SBox).HeightOverride_Lambda([this]() { return FOptionalSize(Mode.IsValid() ? 118.f * Mode->Bars() : 0.f); })[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(FLinearColor::Black))]]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)[SNew(SBox).HeightOverride_Lambda([this]() { return FOptionalSize(Mode.IsValid() ? 118.f * Mode->Bars() : 0.f); })[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(FLinearColor::Black))]]
		+ SOverlay::Slot()[SNew(SBox).Visibility(Vis([](const ACallowayMode& M) { return M.Ui != ECallowayUi::Menu; }, false))[Hud()]]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 54, 36)[SNew(SBox).Visibility(Vis([](const ACallowayMode& M) { return M.Ui == ECallowayUi::Phone || M.Ringing() || M.Dialing() || M.OnPhoneCall() || M.AsideCall(); }, true))
			// Klingeln und Telefonate klein in der Ecke, gross nur, wenn der Spieler das Telefon selbst oeffnet
			[SNew(SDPIScaler).DPIScale_Lambda([this]() { return Mode.IsValid() && Mode->Ui != ECallowayUi::Phone ? .56f : 1.f; })[Phone()]]]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 90)[SAssignNew(ChoiceBox, SBox).WidthOverride(820).Visibility(Vis([](const ACallowayMode& M) { return M.ShowsChoices(); }, true))]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(54, 0)
		[
			SNew(SBox).WidthOverride(560).HeightOverride(760).Visibility(Vis([](const ACallowayMode& M) { return M.Ui == ECallowayUi::Place; }, true))
			[SNew(SBorder).BorderImage(Round(FLinearColor(.01f, .008f, .01f, .95f), 22.f)).Padding(FMargin(24, 20))[SAssignNew(PlaceBox, SBox)]]
		]
		+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).Visibility(EVisibility::HitTestInvisible).ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(0, 0, 0, Mode.IsValid() ? Mode->Fade() : 0.f)); })]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 60, 48)[SNew(STextBlock).Visibility(EVisibility::HitTestInvisible).Font(Font(16)).ColorAndOpacity(Bone).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->LoadText()) : FText::GetEmpty(); })]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			// Titel auf Schwarz nach einem Zeitsprung
			SNew(SBox).WidthOverride(900).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Ui != ECallowayUi::Menu && !Mode->Paused() && !Mode->Card(true).IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Fancy(44, 60)).Justification(ETextJustify::Center).ColorAndOpacity(Gold).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Card(true)) : FText::GetEmpty(); })]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 18, 0, 0)[SNew(STextBlock).Font(Font(20)).Justification(ETextJustify::Center).AutoWrapText(true).ColorAndOpacity(Bone).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Card(false)) : FText::GetEmpty(); })]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 54, 46)[SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Dim).Visibility(EVisibility::HitTestInvisible).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->ReelHint()) : FText::GetEmpty(); })]
		// In der Pause liegt ein Schleier ueber dem Bild, der auch alle Klicks auf das Telefon darunter abhaelt
		+ SOverlay::Slot()[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(FLinearColor(.002f, .003f, .006f, .55f))).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Paused() ? EVisibility::Visible : EVisibility::Collapsed; })]
		+ SOverlay::Slot()[SNew(SBox).Visibility(Vis([](const ACallowayMode& M) { return M.Ui == ECallowayUi::Menu || M.Paused(); }, true))[Menu()]]
		+ SOverlay::Slot()
		[
			SNew(SCallowayCatch).Run([this](const FKey& K) { Caught(K); }).Visibility_Lambda([this]() { return Listening >= 0 ? EVisibility::Visible : EVisibility::Collapsed; })
			.Inside(SNew(SBorder).BorderImage(Round(FLinearColor(0, 0, 0, .8f), 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Font(Font(26, true)).ColorAndOpacity(Bone).Text_Lambda([this]() { return FText::FromString(CallowayActions().IsValidIndex(Listening) ? FString(CallowayActions()[Listening].Name) : FString()); })]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 14)[Label(TEXT("Drück jetzt die neue Taste oder Maustaste. Esc bricht ab."), 15, Gold, false, false)]
			])
		]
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
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Mode.IsValid() && Mode->Paused() ? TEXT("Pause") : TEXT("The Calloway")); }).Font(Fancy(66, 20)).ColorAndOpacity(Bone).ShadowOffset(FVector2D(0, 3)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .7f))]
		+ SVerticalBox::Slot().AutoHeight().Padding(4, 14, 0, 16)[SNew(SBox).WidthOverride(264).HeightOverride(1).HAlign(HAlign_Left)[SNew(SBox).WidthOverride(264)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(Gold))]]]
		+ SVerticalBox::Slot().AutoHeight()[SAssignNew(MenuBox, SBox)]
	];
}
// ---------------------------------------------------------------- Haupt- und Pausemenue
SCallowayUi::EMenu SCallowayUi::Root() const { return Mode.IsValid() && Mode->Paused() ? EMenu::Pause : EMenu::Start; }
void SCallowayUi::OpenMenu() { MenuPage = Root(); Picked = Listening = -1; MenuNote.Reset(); Refresh(); }
void SCallowayUi::Go(EMenu To)
{
	MenuPage = To; Picked = -1; MenuNote.Reset(); if (Mode.IsValid()) { Mode->Blip(TEXT("Tippen")); if (To == EMenu::Options) Mode->AskDevices(); }
	Refresh();
}
void SCallowayUi::Back()
{
	if (MenuPage == EMenu::Pause) { if (Mode.IsValid()) Mode->SetPause(false); }
	else if (MenuPage != EMenu::Start) Go(Root());
}
void SCallowayUi::Move(int32 Way)
{
	if (Picks.Num() == 0) return;
	Picked = Picked < 0 ? (Way > 0 ? 0 : Picks.Num() - 1) : (Picked + Way + Picks.Num()) % Picks.Num();
	if (MenuList.IsValid() && MenuPage == EMenu::Options) MenuList->ScrollDescendantIntoView(Picks[Picked].Widget);
}
void SCallowayUi::Turn(int32 Way) { if (Picks.IsValidIndex(Picked) && Picks[Picked].Turn) { const TFunction<void(int32)> Run = Picks[Picked].Turn; Run(Way); } }
void SCallowayUi::Confirm() { if (Picks.IsValidIndex(Picked) && Picks[Picked].Run) { const TFunction<void()> Run = Picks[Picked].Run; Run(); } } // Kopie, denn die Liste wird dabei oft neu gebaut
void SCallowayUi::Caught(const FKey& Key)
{
	if (Listening < 0) return;
	const int32 At = Listening; Listening = -1; if (!Key.IsValid() || Key == EKeys::Escape) return;
	const FString Other = UCallowayInstance::Options().Bind(static_cast<ECallowayKey>(At), Key); UCallowayInstance::SaveOptions(); if (Mode.IsValid()) Mode->Blip(TEXT("Tippen"));
	MenuNote = Other.IsEmpty() ? FString() : FString::Printf(TEXT("Getauscht: „%s“ liegt jetzt auf der alten Taste."), *Other);
}
TSharedRef<SWidget> SCallowayUi::Pickable(TSharedRef<SWidget> In, TFunction<void()> Run, TFunction<void(int32)> Turner)
{
	if (!bPicking) return In;
	const int32 At = Picks.Num();
	TSharedRef<SWidget> W = SNew(SOverlay)
	+ SOverlay::Slot()[In]
	+ SOverlay::Slot().VAlign(VAlign_Bottom).Padding(2, 0, 2, 6)[SNew(SBox).HeightOverride(2).Visibility_Lambda([this, At]() { return Picked == At ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(Gold))]];
	Picks.Add({Run, Turner, W}); return W;
}
TSharedRef<SWidget> SCallowayUi::MenuContent()
{
	Picks.Reset(); MenuList.Reset(); bPicking = true;
	const auto Entry = [this](const TCHAR* Text, bool bMain, bool bEnabled, TFunction<void()> Run) -> TSharedRef<SWidget>
	{
		// Schmaler dunkler Knopf mit feiner Goldkante, der wichtigste in Dunkelrot
		TSharedRef<SWidget> W = SNew(SBox).WidthOverride(284).HeightOverride(56).Padding(FMargin(0, 5))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(2)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FSlateColor(bEnabled ? Gold : FLinearColor(.1f, .09f, .08f)))]]
			+ SHorizontalBox::Slot().FillWidth(1)
			[SNew(SButton).IsFocusable(false).ButtonStyle(Style(bMain ? FLinearColor(.19f, .008f, .016f, .92f) : FLinearColor(.012f, .011f, .015f, .72f), 1.f)).IsEnabled(bEnabled).HAlign(HAlign_Left).VAlign(VAlign_Center).ContentPadding(FMargin(20, 0)).OnClicked_Lambda([Run]() { const TFunction<void()> Now = Run; Now(); return FReply::Handled(); })
				[SNew(STextBlock).Text(FText::FromString(Text)).Font(Font(14, bMain, 60)).ColorAndOpacity(bEnabled ? Bone : Dim)]]
		];
		return bEnabled ? Pickable(W, Run) : W;
	};
	const auto To = [this](EMenu Next) { return [this, Next]() { Go(Next); }; };
	const auto Keys = [this]() { Tab = ETab::Keys; Go(EMenu::Options); };
	TSharedRef<SVerticalBox> B = SNew(SVerticalBox);
	const auto Put = [&B](TSharedRef<SWidget> W, float Below = 0.f) { B->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4, 0, 0, Below)[W]; };
	const auto Wide = [](TSharedRef<SWidget> W, float Width) { return SNew(SBox).WidthOverride(Width)[W]; };
	const auto Note = [this]() { return SNew(STextBlock).Font(Font(13, true)).ColorAndOpacity(Gold).Text_Lambda([this]() { return FText::FromString(MenuNote); }); };
	const bool bSave = Mode.IsValid() && Mode->Instance().HasSave(), bOld = Mode.IsValid() && Mode->Instance().HasOldSave();
	switch (MenuPage)
	{
	case EMenu::Fresh:
		Put(Wide(Label(TEXT("Wirklich neu anfangen? Dein jetziger Spielstand wird zur Seite gelegt. Du kannst ihn unter Einstellungen zurückholen, bis du das nächste Mal neu anfängst."), 14, Bone), 560.f), 26.f);
		Put(Entry(TEXT("Neu anfangen"), true, true, [this]() { MenuPage = EMenu::Start; if (Mode.IsValid()) Mode->StartGame(true); }));
		Put(Entry(TEXT("Zurück"), false, true, To(EMenu::Start))); break;
	case EMenu::Pause:
	{
		const bool bMission = Mode.IsValid() && Mode->Game().CanRestart();
		Put(Label(Mode.IsValid() ? UStr(Mode->Game().Mission().Title) + TEXT("   ") + Mode->Clock() + TEXT(" Uhr") : FString(), 14, Bone, false, false), 30.f);
		Put(Entry(TEXT("Weiter"), true, true, [this]() { if (Mode.IsValid()) Mode->SetPause(false); }));
		Put(Entry(TEXT("Spiel speichern"), false, true, [this]() { if (!Mode.IsValid()) return; const bool bOk = Mode->Save(); Mode->Blip(bOk ? TEXT("Erfolg") : TEXT("Tippen")); MenuNote = bOk ? TEXT("Gespeichert.") : TEXT("Speichern hat nicht geklappt. Ist die Festplatte voll?"); }));
		Put(Entry(TEXT("Mission neu starten"), false, bMission, To(EMenu::Again)));
		Put(Entry(TEXT("Einstellungen"), false, true, To(EMenu::Options))); Put(Entry(TEXT("Steuerung"), false, true, Keys));
		Put(Entry(TEXT("Zum Hauptmenü"), false, true, To(EMenu::Home)));
		Put(Entry(TEXT("Spiel verlassen"), false, true, To(EMenu::Leave)), 12.f); Put(Note()); break;
	}
	case EMenu::Again:
		Put(Wide(Label(FString::Printf(TEXT("„%s“ von vorn beginnen? Deine Antworten aus dieser Mission zählen dann nicht mehr. Wagen, Geschäfte und alles, was du gekauft hast, behältst du."), Mode.IsValid() ? *UStr(Mode->Game().Mission().Title) : TEXT("")), 14, Bone), 560.f), 26.f);
		Put(Entry(TEXT("Von vorn beginnen"), true, true, [this]() { if (Mode.IsValid()) Mode->RestartMission(); })); Put(Entry(TEXT("Zurück"), false, true, To(Root()))); break;
	case EMenu::Home:
	case EMenu::Leave:
	{
		const bool bQuit = MenuPage == EMenu::Leave;
		Put(Wide(Label(FString(bQuit ? TEXT("Spiel verlassen?") : TEXT("Zurück ins Hauptmenü?")) + TEXT(" Vorher wird gespeichert. Nur die Aufgabe, in der du gerade steckst, beginnt beim nächsten Mal von vorn."), 14, Bone), 560.f), 26.f);
		Put(Entry(bQuit ? TEXT("Speichern und beenden") : TEXT("Speichern und zurück"), true, true, [this, bQuit]() { if (!Mode.IsValid()) return; if (bQuit) Mode->Quit(); else Mode->ToMenu(); })); Put(Entry(TEXT("Doch weiterspielen"), false, true, To(Root()))); break;
	}
	case EMenu::Options:
	{
		static const TCHAR* Names[] = {TEXT("Ton"), TEXT("Bild"), TEXT("Steuerung"), TEXT("Spielstand")}; TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
		for (int32 I = 0; I < 4; ++I) Bar->AddSlot().AutoWidth().Padding(0, 0, 8, 10)[SNew(SBox).WidthOverride(140).HeightOverride(40)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(static_cast<int32>(Tab) == I ? FLinearColor(.19f, .008f, .016f, .92f) : FLinearColor(.012f, .011f, .015f, .72f), 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(4, 0)).OnClicked_Lambda([this, I]() { Tab = static_cast<ETab>(I); Go(EMenu::Options); return FReply::Handled(); })[Label(Names[I], 13, Bone, static_cast<int32>(Tab) == I, false)]]];
		Put(Pickable(Bar, nullptr, [this](int32 Way) { Tab = static_cast<ETab>((static_cast<int32>(Tab) + Way + 4) % 4); Go(EMenu::Options); Picked = 0; }));
		TSharedRef<SScrollBox> List = SNew(SScrollBox); MenuList = List; const auto Add = [&List](TSharedRef<SWidget> W) { List->AddSlot()[W]; };
		if (Tab == ETab::Keys) { OptionRows(Add, Tab); KeyRows(Add); }
		else if (Tab != ETab::Saves) OptionRows(Add, Tab);
		else
		{
			if (Mode.IsValid() && Mode->Paused()) Add(Row(TEXT("Spielstand"), TEXT("Das Spiel speichert nach jedem Schritt von selbst."), TEXT("Jetzt speichern"), true, [this]() { MenuNote = Mode->Save() ? TEXT("Gespeichert.") : TEXT("Speichern hat nicht geklappt."); }, false));
			else if (bOld) Add(Row(TEXT("Alter Spielstand"), TEXT("Tauscht den jetzigen Stand mit dem, der beim letzten neuen Spiel zur Seite gelegt wurde. Keiner geht verloren."), TEXT("Tauschen"), true, [this]() { Mode->RestoreSave(); Mode->Blip(TEXT("Erfolg")); MenuNote = TEXT("Getauscht. Weiterspielen lädt jetzt den anderen Stand."); }, false));
			else Add(Label(TEXT("Hier liegt noch kein alter Spielstand. Fängst du neu an, kannst du den vorigen hier zurückholen."), 14, Bone));
		}
		Put(SNew(SBox).WidthOverride(620).HeightOverride(430)[List], 8.f); Put(Note(), 8.f); Put(Entry(TEXT("Zurück"), false, true, To(Root()))); break;
	}
	case EMenu::Credits:
	{
		// Pflichtangaben von Epic (woertlich) und Herkunft von allem, was nicht selbst gemacht ist. Einzelheiten: Rohdaten/*/QUELLEN.txt
		static const TCHAR* Rows[][2] = {
			{TEXT("Spiel"), TEXT("THE CALLOWAY. Verfasst mit Claude.")},
			{TEXT("Stimmen"), TEXT("Künstlich erzeugt mit ElevenLabs.")},
			{TEXT("Figuren"), TEXT("Körper, Haare und Kleidung auf Grundlage von MakeHuman und MPFB, CC0.")},
			{TEXT("Geräusche"), TEXT("Aufnahmen von freesound.org, CC0. Danke an BonnyOrbit, felix.blume, Gniffelbaf, florianreichelt, JohnsonBrandEditing, unfa und alle anderen.")},
			{TEXT("Schriften"), TEXT("Limelight und Libre Franklin, SIL Open Font License 1.1.")},
			{TEXT("Technik"), TEXT("The Calloway uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.")},
			{TEXT("Hinweis"), TEXT("Port Halden, alle Personen, Firmen und Marken im Spiel sind erfunden.")}};
		for (const auto& R : Rows) { Put(Label(R[0], 12, Gold, true, false), 2.f); Put(Wide(Label(R[1], 13, Bone), 600.f), 12.f); }
		Put(SNew(SBox).HeightOverride(10)); Put(Entry(TEXT("Zurück"), true, true, To(Root()))); break;
	}
	default:
		Put(Label(TEXT("Zwölf Jahre warst du tot. Jetzt holst du dir Port Halden zurück."), 14, Bone, false, false), 40.f);
		Put(Entry(TEXT("Weiterspielen"), bSave, bSave, [this]() { if (Mode.IsValid()) Mode->StartGame(false); }));
		Put(Entry(TEXT("Neues Spiel"), !bSave, true, [this, bSave]() { if (bSave) Go(EMenu::Fresh); else if (Mode.IsValid()) Mode->StartGame(true); }));
		Put(Entry(TEXT("Einstellungen"), false, true, To(EMenu::Options))); Put(Entry(TEXT("Steuerung"), false, true, Keys));
		Put(Entry(TEXT("Mitwirkende"), false, true, To(EMenu::Credits)));
		Put(Entry(TEXT("Beenden"), false, true, [this]() { if (Mode.IsValid()) Mode->Quit(); }));
	}
	bPicking = false; return B;
}
TSharedRef<SWidget> SCallowayUi::Step(const FString& Title, TFunction<FString()> Value, TFunction<void(int32)> Run, float Width)
{
	const TFunction<void(int32)> Do = [this, Run](int32 Way) { Run(Way); UCallowayInstance::SaveOptions(); if (Mode.IsValid()) { Mode->SoundCheck(); Mode->Blip(TEXT("Tippen")); } };
	const auto Knob = [Do](const TCHAR* Sign, int32 Way) { return SNew(SBox).WidthOverride(40).HeightOverride(34)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Red, 10.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(0)).OnClicked_Lambda([Do, Way]() { Do(Way); return FReply::Handled(); })[Label(Sign, 16, Bone, true, false)]]; };
	return Pickable(SNew(SBox).Padding(FMargin(0, 0, 0, 8))[SNew(SBorder).BorderImage(Round(Card, 14.f)).Padding(FMargin(14, 8))[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(Title, 13, Bone, true, false)]
		+ SHorizontalBox::Slot().AutoWidth()[Knob(TEXT("-"), -1)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(Width).HAlign(HAlign_Center)[SNew(STextBlock).Font(Font(12, true)).ColorAndOpacity(Gold).Text_Lambda([Value]() { return FText::FromString(Value()); })]]
		+ SHorizontalBox::Slot().AutoWidth()[Knob(TEXT("+"), 1)]
	]], nullptr, Do);
}
void SCallowayUi::OptionRows(TFunction<void(TSharedRef<SWidget>)> Add, ETab Of)
{
	const auto Percent = [this, &Add](const TCHAR* Title, int32 FCallowayOptions::* Which, int32 By, int32 Low, int32 High) { Add(Step(Title, [Which]() { return FString::Printf(TEXT("%d %%"), UCallowayInstance::Options().*Which); }, [this, Which, By, Low, High](int32 Way) { int32& V = UCallowayInstance::Options().*Which; V = FMath::Clamp(V + Way * By, Low, High); if (Mode.IsValid()) Mode->ApplyBrightness(); })); };
	const auto Switch = [this, &Add](const TCHAR* Title, bool FCallowayOptions::* Which, const TCHAR* On, const TCHAR* Off) { Add(Step(Title, [Which, On, Off]() { return FString(UCallowayInstance::Options().*Which ? On : Off); }, [Which](int32) { bool& V = UCallowayInstance::Options().*Which; V = !V; })); };
	if (Of == ETab::Sound)
	{
		Add(Step(TEXT("Ton kommt aus"), [this]()
		{
			const FString& Id = UCallowayInstance::Options().Output; if (Id.IsEmpty()) return FString(TEXT("Wie in Windows"));
			if (Mode.IsValid()) for (const FAudioOutputDeviceInfo& D : Mode->Devices()) if (D.DeviceId == Id) return D.Name.Len() > 30 ? D.Name.Left(29) + TEXT("…") : D.Name;
			return FString(TEXT("Nicht angeschlossen"));
		}, [this](int32 Way)
		{
			if (!Mode.IsValid() || Mode->Devices().Num() == 0) return;
			const TArray<FAudioOutputDeviceInfo>& All = Mode->Devices(); FString& Id = UCallowayInstance::Options().Output; int32 At = 0; // 0: wie in Windows
			for (int32 I = 0; I < All.Num(); ++I) if (All[I].DeviceId == Id) At = I + 1;
			At = (At + Way + All.Num() + 1) % (All.Num() + 1); Id = At == 0 ? FString() : All[At - 1].DeviceId; Mode->UseDevice(Id);
		}, bPicking ? 270.f : 150.f));
		Percent(TEXT("Lautstärke"), &FCallowayOptions::Master, 10, 0, 100); Percent(TEXT("Stimmen"), &FCallowayOptions::Voices, 10, 0, 100); Percent(TEXT("Musik"), &FCallowayOptions::Music, 10, 0, 100); Percent(TEXT("Stadt und Regen"), &FCallowayOptions::World, 10, 0, 100);
		Switch(TEXT("Untertitel"), &FCallowayOptions::bSubtitles, TEXT("An"), TEXT("Aus")); return;
	}
	if (Of == ETab::Keys)
	{
		Percent(TEXT("Maustempo"), &FCallowayOptions::Mouse, 10, 20, 300); Switch(TEXT("Hoch und runter"), &FCallowayOptions::bInvert, TEXT("Umgekehrt"), TEXT("Normal")); return;
	}
	const auto Set = []() { return UGameUserSettings::GetGameUserSettings(); };
	Percent(TEXT("Helligkeit"), &FCallowayOptions::Bright, 5, 70, 140); if (!Set()) return;
	Add(Step(TEXT("Grafik"), [Set]() { static const TCHAR* Names[] = {TEXT("Niedrig"), TEXT("Mittel"), TEXT("Hoch"), TEXT("Sehr hoch"), TEXT("Kino")}; const int32 Level = Set()->GetOverallScalabilityLevel(); return FString(Level < 0 || Level > 4 ? TEXT("Gemischt") : Names[Level]); },
		[Set](int32 Way) { const int32 Level = Set()->GetOverallScalabilityLevel(); Set()->SetOverallScalabilityLevel(FMath::Clamp((Level < 0 ? 3 : Level) + Way, 0, 4)); Set()->ApplySettings(false); }));
	Add(Step(TEXT("Anzeige"), [Set]() { return FString(Set()->GetFullscreenMode() == EWindowMode::Windowed ? TEXT("Fenster") : TEXT("Vollbild")); },
		[Set](int32) { const bool bWindow = Set()->GetFullscreenMode() == EWindowMode::Windowed; Set()->SetFullscreenMode(bWindow ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed); Set()->SetScreenResolution(bWindow ? Set()->GetDesktopResolution() : FIntPoint(1600, 900)); Set()->ApplySettings(false); }));
	Add(Step(TEXT("Bilder pro Sekunde"), [Set]() { const int32 F = FMath::RoundToInt32(Set()->GetFrameRateLimit()); return F <= 0 ? FString(TEXT("Ohne Grenze")) : FString::Printf(TEXT("Höchstens %d"), F); },
		[Set](int32 Way) { static const float Caps[] = {0.f, 60.f, 90.f, 120.f, 144.f}; int32 At = 0; for (int32 I = 0; I < 5; ++I) if (FMath::Abs(Caps[I] - Set()->GetFrameRateLimit()) < 1.f) At = I; Set()->SetFrameRateLimit(Caps[(At + Way + 5) % 5]); Set()->ApplySettings(false); }));
	Add(Step(TEXT("VSync"), [Set]() { return FString(Set()->IsVSyncEnabled() ? TEXT("An") : TEXT("Aus")); }, [Set](int32) { Set()->SetVSyncEnabled(!Set()->IsVSyncEnabled()); Set()->ApplySettings(false); }));
}
void SCallowayUi::KeyRows(TFunction<void(TSharedRef<SWidget>)> Add)
{
	for (int32 I = 0; I < CallowayActions().Num(); ++I)
	{
		const TFunction<void()> Wait = [this, I]() { MenuNote.Reset(); Listening = I; };
		Add(Pickable(SNew(SBox).Padding(FMargin(0, 0, 0, 8))[SNew(SBorder).BorderImage(Round(Card, 14.f)).Padding(FMargin(14, 8))[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label(CallowayActions()[I].Name, 13, Bone, true, false)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(200).HeightOverride(34)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(FLinearColor(.055f, .045f, .04f), 10.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(0)).OnClicked_Lambda([Wait]() { Wait(); return FReply::Handled(); })
				[SNew(STextBlock).Font(Font(12, true)).ColorAndOpacity(Gold).Text_Lambda([I]() { return FText::FromString(Hot(static_cast<ECallowayKey>(I))); })]]]
		]], Wait));
	}
	const TFunction<void()> Reset = [this]() { UCallowayInstance::Options().ResetKeys(); UCallowayInstance::SaveOptions(); MenuNote = TEXT("Alle Tasten sind wieder wie am Anfang."); if (Mode.IsValid()) Mode->Blip(TEXT("Tippen")); };
	Add(Pickable(Row(TEXT("Alles zurücksetzen"), TEXT("Legt alle Tasten wieder auf den Anfang."), TEXT("Zurücksetzen"), true, Reset, false), Reset));
	Add(SNew(SBox).Padding(FMargin(6, 8, 12, 8))[Label(FString(TEXT("Fest: Esc Pause. In Gesprächen Leertaste oder Klick weiter, 1 bis 3 antworten. In Menüs gehen auch Pfeile und Eingabe.\n\n")) + CallowayPads, 12, Dim)]);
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
	const auto Bar = [this](TFunction<float(ACallowayMode&)> Get, float Width, float Height, const FLinearColor& C, bool bGround = true)
	{
		return SNew(SBox).WidthOverride(Width).HeightOverride(Height)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(Round(FLinearColor(0, 0, 0, bGround ? .6f : 0.f), 3.f))]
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
	// Die grosse Ansage blendet am Ende weich aus
	const auto Big = [this](TFunction<FString(ACallowayMode&)> Get, int32 Size, const FLinearColor& C)
	{
		return SNew(STextBlock).Font(Font(Size, true)).AutoWrapText(true).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .8f)).ColorAndOpacity_Lambda([this, C]() { return FSlateColor(FLinearColor(C.R, C.G, C.B, Mode.IsValid() ? Mode->News() : 0.f)); }).Text_Lambda([this, Get]() { return Mode.IsValid() ? FText::FromString(Get(*Mode)) : FText::GetEmpty(); });
	};
	const auto Goal = [](ACallowayMode& M) { const FString Plan = M.PlanText(); const ACallowayFighter* By = M.Beside(); return By ? By->DisplayName + TEXT(" will dir etwas sagen") : Plan.IsEmpty() ? M.GoalLine() : Plan; };
	const auto Fresh = [this]() { return Mode.IsValid() && Mode->News() > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; };
	const auto Usual = [this]() { return Mode.IsValid() && Mode->News() > 0.f ? EVisibility::Collapsed : EVisibility::HitTestInvisible; };
	return SNew(SOverlay)
	// Verdacht: nur da, wenn beim Beobachten jemand etwas merkt. Er wird von Gold zu Rot.
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 84)
	[
		SNew(SVerticalBox).Visibility_Lambda([this]() { return Mode.IsValid() && (Mode->Watching() || Mode->Sneaks()) && Mode->Suspicion() > .04f && Mode->Bars() < .05f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Live([](ACallowayMode& M) { return M.SuspicionText(); }, 15, Bone, true, false, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 5, 0, 0)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[Bar([](ACallowayMode& M) { return M.Suspicion(); }, 260, 7, Gold)]
			+ SOverlay::Slot()[Bar([](ACallowayMode& M) { return M.Noticed() || M.Suspicion() > .55f ? M.Suspicion() : 0.f; }, 260, 7, Red, false)]
		]
	]
	+ SOverlay::Slot()[SNew(SCallowayMarks).Mode(Mode.Get()).Visibility(EVisibility::HitTestInvisible)]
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
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)[Live([](ACallowayMode& M) { return M.LawText(); }, 14, Bone, true)]
	]
	+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(48, 40)
	[
		SNew(SBox).WidthOverride(480).Visibility_Lambda(NoScene)
		[SNew(SBorder).BorderImage(Round(FLinearColor(.003f, .004f, .007f, .58f), 8.f)).Padding(FMargin(18, 13))[
			SNew(SVerticalBox)
			// Neuer Schritt: ein paar Sekunden gross, was zu tun ist und wie weit es ist. Danach dieselben Zeilen klein.
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda(Fresh)[Big([](ACallowayMode& M) { return M.GoalTitle(); }, 17, Gold)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 4)[SNew(SBox).Visibility_Lambda(Fresh)[Big(Goal, 26, Bone)]]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda(Fresh)[Big([](ACallowayMode& M) { return M.GoalWay(); }, 17, Gold)]]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda(Usual)[Live([](ACallowayMode& M) { return M.GoalTitle(); }, 13, Gold, true, true)]]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda(Usual)[Live(Goal, 17, Bone, true, true)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[Live([](ACallowayMode& M) { return M.HowTo(); }, 13, FLinearColor(.62f, .60f, .56f), false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)[Live([](ACallowayMode& M) { return M.Hint(); }, 12, Bone, false, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 9, 0, 2)
			[
				SNew(SVerticalBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Watching() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode& M) { return FString::Printf(TEXT("Herausgefunden: %d %%"), FMath::RoundToInt32(M.Learned() * 100.f)); }, 12, Gold, true)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[Bar([](ACallowayMode& M) { return M.Learned(); }, 444, 6, Gold)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[Live([](ACallowayMode& M) { return M.WatchNote(); }, 15, Bone, true, true)]
			]
		]]
	]
	+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(48, 40)
	[SNew(SBorder).Visibility_Lambda(NoScene).BorderImage(Round(FLinearColor(.003f, .004f, .007f, .58f), 8.f)).Padding(FMargin(18, 13))[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { return Mark(M.Game().ShownMoney()); }, 24, Bone, true)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { return UStr(M.Game().RankTitle()); }, 14, Gold, false)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Live([](ACallowayMode& M) { const int32 C = M.BossDistrict(); return C < 0 ? FString(TEXT("Umland")) : UStr(calloway::Districts()[static_cast<size_t>(C)].Name); }, 13, Bone, false)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 5, 0, 0)[SNew(SBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Driving() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Live([](ACallowayMode& M) { return M.Driving() ? FString::Printf(TEXT("%d km/h"), Tacho(M.GetCar()->Speed * .036f)) : FString(); }, 20, Bone, true)]]
	]]
	+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(48, 44)
	[
		SNew(SVerticalBox).Visibility_Lambda(NoScene)
		// Navi: nur im Wagen und nur beim Fahren. Zu Fuss gibt es die Karte im Handy.
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 14)
		[
			SNew(SBox).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Driving() && (Mode->Ui == ECallowayUi::Play || Mode->OnPhoneCall()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[SNew(SBorder).BorderImage(Round(FLinearColor(.003f, .004f, .007f, .86f), 10.f)).Padding(FMargin(5, 5, 5, 7))[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(320).HeightOverride(210)[SNew(SOverlay) + SOverlay::Slot()[SNew(SCallowayMap).Mode(Mode.Get()).Kind(SCallowayMap::EKind::Navi).Clipping(EWidgetClipping::ClipToBounds)] + SOverlay::Slot()[Frame(TEXT("Karte_Rahmen_Navi"))]]]
				+ SVerticalBox::Slot().AutoHeight().Padding(7, 6, 7, 0)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode& M) { return M.TurnText(); }, 15, Bone, true)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1)[Live([](ACallowayMode& M) { return M.RouteMeters() < 0.f || M.Turn() == 0 ? FString() : TEXT("Noch ") + M.FarText(); }, 12, Dim, false)]
						+ SHorizontalBox::Slot().AutoWidth()[Live([](ACallowayMode& M) { return M.Clock() + TEXT("  ") + M.Sky(); }, 12, Gold, false)]
					]
				]
			]]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[Team]
		+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode&) { return FString(TEXT("Lucian Calloway")); }, 13, Bone, true)]
		+ SVerticalBox::Slot().AutoHeight()[Bar([](ACallowayMode& M) { return M.GetBoss() ? M.GetBoss()->Health / M.GetBoss()->Stats.Health : 0.f; }, 270, 10, FLinearColor(.6f, .02f, .04f))]
	]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
	[SNew(SBox).WidthOverride(5).HeightOverride(5).Visibility_Lambda([this]() { return Mode.IsValid() && Mode->Ui == ECallowayUi::Play && (!Mode->Driving() || Mode->Aims()) ? EVisibility::HitTestInvisible : EVisibility::Hidden; })[SNew(SImage).Image(Round(FLinearColor(1, 1, 1, .85f), 2.5f))]]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 120)
	[SNew(STextBlock).Font(Font(24, true)).Justification(ETextJustify::Center).ColorAndOpacity(Bone).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, .9f)).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Toast()) : FText::GetEmpty(); })]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 24)
	[
		// Breite Zeile mit weichem Hintergrund, nur solange jemand spricht
		SNew(SBox).WidthOverride(1080).Visibility_Lambda([this]() { return Mode.IsValid() && (Mode->CanTalk() || (!Mode->Speaker().IsEmpty() && UCallowayInstance::Options().bSubtitles)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[SNew(SBorder).BorderImage(Round(FLinearColor(.002f, .003f, .005f, .5f), 10.f)).Padding(FMargin(28, 12))[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Live([](ACallowayMode& M) { return M.CanTalk() ? TEXT("[") + Hot(ECallowayKey::Interact) + TEXT("] Sprechen") : M.Speaker(); }, 13, Gold, true, true, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)[Live([](ACallowayMode& M) { return M.Subtitle(); }, 20, Bone, false, true, true)]
		]]
	];
}

bool SCallowayUi::Has(EApp In) const { return Mode.IsValid() && Mode->Game().HasApp(In); }
void SCallowayUi::Open(EApp In, int32 InPage)
{
	App = Has(In) ? In : EApp::Home; Page = App == In ? InPage : -1;
	if (Mode.IsValid()) { Mode->Blip(TEXT("Tippen")); if (Mode->Game().SeeApp(App)) Mode->Save(); }
	Refresh();
}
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
	const auto Calling = [this]() { return Mode.IsValid() && ((Mode->Ringing() && Mode->Ui != ECallowayUi::Phone) || Mode->Dialing() || Mode->OnPhoneCall() || Mode->AsideCall()); };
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
						[SNew(STextBlock).Font(Font(13, true)).ColorAndOpacity(FLinearColor::White).Text_Lambda([this]() { return FText::FromString(Mode.IsValid() ? Mode->Caller() + TEXT(" ruft an  [") + Hot(ECallowayKey::Interact) + TEXT("]") : FString()); })]]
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
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6)[SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Dim).Text_Lambda([this]() { return FText::FromString(Mode.IsValid() && (Mode->Ringing() || Mode->AsideRings()) ? TEXT("Eingehender Anruf") : Mode.IsValid() && Mode->Dialing() ? TEXT("Es klingelt …") : TEXT("Verbunden")); })]
						+ SVerticalBox::Slot().FillHeight(1).VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0, 0, 0, 50)
						[SNew(SBox).WidthOverride(220).HeightOverride(62).Visibility_Lambda([this]() { return Mode.IsValid() && (Mode->Dialing() || (Mode->AsideCall() && !Mode->Ringing())) ? EVisibility::Hidden : EVisibility::SelfHitTestInvisible; })[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Green, 31.f)).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked_Lambda([this]() { if (Mode.IsValid()) Mode->Interact(); return FReply::Handled(); })
							[SNew(STextBlock).Font(Font(16, true)).ColorAndOpacity(FLinearColor::White).Text_Lambda([this]() { return FText::FromString(FString(Mode.IsValid() && Mode->Ringing() ? TEXT("Annehmen [") : TEXT("Weiter [")) + Hot(ECallowayKey::Interact) + TEXT("]")); })]]]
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
	// Kommen nach und nach dazu, in der Reihenfolge von calloway::Apps(). Die Schnellreise hat keine Kachel
	const FEntry Looks[] = {{EApp::Jobs, TEXT("Aufträge"), TEXT("App_Auftraege"), Red}, {EApp::Messages, TEXT("Nachrichten"), TEXT("App_Nachrichten"), Green}, {EApp::Social, TEXT("Hafenblick"), TEXT("App_Hafenblick"), FLinearColor(.55f, .06f, .2f)}, {EApp::Radio, TEXT("Radio"), TEXT("App_Radio"), FLinearColor(.45f, .12f, .02f)}, {EApp::Estate, TEXT("Immobilien"), TEXT("App_Immobilien"), FLinearColor(.03f, .1f, .24f)}, {EApp::Map, TEXT("Karte"), TEXT("App_Karte"), FLinearColor(.02f, .12f, .4f)}, {EApp::Guards, TEXT("Bodyguards"), TEXT("App_Bodyguards"), FLinearColor(.05f, .05f, .06f)}, {EApp::Empire, TEXT("Imperium"), TEXT("App_Imperium"), FLinearColor(.5f, .24f, .03f)}, {EApp::Gear, TEXT("Schneider"), TEXT("App_Schneider"), FLinearColor(.2f, .03f, .28f)}, {EApp::Garage, TEXT("Garage"), TEXT("App_Garage"), FLinearColor(.02f, .2f, .2f)}, {EApp::City, TEXT("Stadt"), TEXT("App_Stadt"), FLinearColor(.3f, .08f, .02f)}, {EApp::Settings, TEXT("System"), TEXT("App_System"), Dim}};
	int32 Unread = Mode->Game().ChatsWaiting(); for (const calloway::FSms& S : Mode->Game().Inbox) Unread += S.Read ? 0 : 1;
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(6, 3));
	int32 I = 0;
	for (const calloway::FApp& One : calloway::Apps()) for (const FEntry& E : Looks)
	{
		if (E.Id != One.Id) continue;
		float& Since = Born[static_cast<int32>(E.Id)]; const bool bNew = Mode->Game().AppIsNew(E.Id); if (!bNew) Since = -1.f;
		if (!Mode->Game().HasApp(E.Id)) continue;
		const EApp Id = E.Id; const FString Name(E.Name); const FSlateBrush* Icon = CallowayPhoto(E.Picture);
		// Echtes Bild als Kachel. Fehlt es, bleibt die Farbflaeche mit dem Anfangsbuchstaben.
		TSharedRef<SOverlay> Tile = SNew(SOverlay);
		if (Icon) Tile->AddSlot()[SNew(SImage).Image(Icon)]; else Tile->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(Name.Left(1), 28, FLinearColor::White, true, false)];
		TSharedRef<SOverlay> Whole = SNew(SOverlay)
		+ SOverlay::Slot().Padding(FMargin(3, 3, 3, 3))[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Icon ? FLinearColor(0.f, 0.f, 0.f, 0.f) : E.Color, 20.f)).ContentPadding(FMargin(0)).HAlign(HAlign_Fill).VAlign(VAlign_Fill).OnClicked_Lambda([this, Id]() { Open(Id); return FReply::Handled(); })[Tile]];
		if (Id == EApp::Messages && Unread > 0) Whole->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top)[SNew(SBorder).BorderImage(Round(FLinearColor(.85f, .02f, .03f), 11.f)).Padding(FMargin(7, 2))[Label(FString::FromInt(Unread), 11, FLinearColor::White, true, false)]];
		// Im Imperium steckt auch die Schnellreise. Der Punkt bleibt, bis die App einmal offen war
		if (bNew || (Id == EApp::Empire && Mode->Game().AppIsNew(EApp::Travel))) Whole->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top)[SNew(SBorder).BorderImage(Round(Gold, 9.f)).Padding(FMargin(7, 2))[Label(TEXT("Neu"), 9, FLinearColor(.02f, .015f, .01f), true, false)]];
		// Eine neue Kachel waechst herein, sobald der Startbildschirm wirklich zu sehen ist
		const auto Size = [this, Id, bNew]()
		{
			if (!bNew || !Mode.IsValid()) return FOptionalSize(78.f);
			float& From = Born[static_cast<int32>(Id)]; const float Now = Mode->GetWorld()->GetTimeSeconds(); if (From < 0.f && Mode->Ui == ECallowayUi::Phone) From = Now;
			const float Rest = 1.f - FMath::Clamp((Now - From - .3f) / .45f, 0.f, 1.f); return FOptionalSize(From < 0.f ? 0.f : 78.f * (1.f - Rest * Rest * Rest));
		};
		Grid->AddSlot(I % 3, I / 3)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).WidthOverride(78).HeightOverride(78).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride_Lambda(Size).HeightOverride_Lambda(Size)[Whole]]]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 4)[Label(Name, 10, Bone, false, false)]
		];
		++I;
	}
	return SNew(SVerticalBox)
	+ SVerticalBox::Slot().AutoHeight().Padding(8, 8, 0, 0)[Label(UStr(Mode->Game().RankTitle()), 22, Bone, true)]
	+ SVerticalBox::Slot().AutoHeight().Padding(8, 4, 0, 0)[SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Gold).Text_Lambda([this]() { return Mode.IsValid() ? FText::FromString(Mode->Clock() + TEXT(" Uhr, ") + Mode->Sky()) : FText::GetEmpty(); })]
	+ SVerticalBox::Slot().AutoHeight().Padding(8, 4, 0, 14)[Label(Mode->Game().InPast() ? Mark(Mode->Game().ShownMoney()) : FString::Printf(TEXT("%s, in den Kassen liegen %s\n%d von %d Bezirken, %d von %d Buchseiten\n%.0f %% geschafft, Sammlung %.0f %%"), *Mark(Mode->Game().Money), *Mark(Mode->Game().TillTotal()), Mode->Game().DistrictsOwned(), calloway::kDistricts, static_cast<int32>(Mode->Game().Pages.size()), calloway::kPages, Mode->Game().Completion(), Mode->Game().Collection()), 12, Gold)]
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
int32 SCallowayMarks::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	if (!Mode.IsValid()) return Layer;
	APlayerController* PC = Mode->GetWorld()->GetFirstPlayerController(); const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(PC, 0); if (!PC || !Cam) return Layer;
	TArray<FCallowayMark> All; Mode->Marks(All); if (All.Num() == 0) return Layer;
	const FVector2f Size(Geo.GetLocalSize()); int32 PX = 0, PY = 0; PC->GetViewportSize(PX, PY); if (PX <= 0 || Size.X < 10.f) return Layer;
	const float Scale = Size.X / static_cast<float>(PX), MX = Size.X * .5f, MY = Size.Y * .5f; const FVector Eye = Cam->GetCameraLocation(); const FRotator Look = Cam->GetCameraRotation();
	TArray<FVector2f> Line; const uint32 L = static_cast<uint32>(Layer);
	const auto Shape = [&](std::initializer_list<FVector2f> Points, const FLinearColor& C, float Thick) { Line.Reset(); for (const FVector2f& P : Points) Line.Add(P); FSlateDrawElement::MakeLines(Out, L + 1u, Geo.ToPaintGeometry(), Line, ESlateDrawEffect::None, C, true, Thick); };
	const auto Dot = [&](float X, float Y, float R, const FLinearColor& C, uint32 On) { FSlateDrawElement::MakeBox(Out, On, Geo.ToPaintGeometry(FVector2f(R * 2.f, R * 2.f), FSlateLayoutTransform(FVector2f(X - R, Y - R))), Round(FLinearColor::White, R), ESlateDrawEffect::None, C); };
	// Kleine Schrift am Zeichen: wie weit noch, oder wer das ist
	const auto Words = [&](const FString& Text, float X, float Y, const FLinearColor& C)
	{
		const FSlateFontInfo Type = Font(11, true); const FVector2f S(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Type));
		for (const float Back : {1.f, 0.f}) FSlateDrawElement::MakeText(Out, L + (Back > 0.f ? 0u : 1u), Geo.ToPaintGeometry(S, FSlateLayoutTransform(FVector2f(X - S.X * .5f + Back, Y - S.Y * .5f + Back))), Text, Type, ESlateDrawEffect::None, Back > 0.f ? FLinearColor(0.f, 0.f, 0.f, C.A * .8f) : C);
	};
	const auto Metres = [](float Far) { return UStr(calloway::navi::Text(Far < 20.f ? 0 : Far < 100.f ? FMath::RoundToInt32(Far / 5.f) * 5 : Far < 950.f ? FMath::RoundToInt32(Far / 10.f) * 10 : FMath::RoundToInt32(Far / 100.f) * 100)); };
	for (const FCallowayMark& M : All)
	{
		const float Far = static_cast<float>(FVector::Dist(Eye, M.At)) / 100.f; const bool bEnemy = M.Kind == ECallowayMark::Enemy, bGoal = M.Kind == ECallowayMark::Goal;
		FLinearColor C = bEnemy ? FLinearColor(.85f, .05f, .04f) : M.Kind == ECallowayMark::Thing ? FLinearColor(.16f, .5f, .95f) : M.Kind == ECallowayMark::MyCar ? FLinearColor(.72f, .7f, .66f) : FLinearColor(1.f, .62f, .16f);
		if (M.Kind == ECallowayMark::Person && (Mode->Watching() || Mode->Sneaks())) { const float Hot01 = FMath::Clamp(Mode->Suspicion(), 0.f, 1.f); C = FLinearColor(FMath::Lerp(1.f, .85f, Hot01), FMath::Lerp(.62f, .05f, Hot01), FMath::Lerp(.16f, .04f, Hot01)); }
		// Nah am Ziel wird das Zeichen durchsichtig, damit es nie im Weg steht
		C.A = bGoal ? FMath::Clamp((Far - 9.f) / 10.f, 0.f, .92f) : FMath::Clamp((Far - 1.5f) / 2.f, .25f, .92f); if (M.Kind == ECallowayMark::MyCar) C.A *= .6f; if (C.A < .02f) continue;
		FLinearColor Shade(0.f, 0.f, 0.f, C.A * .55f); FVector2D Pixel; float X = 0.f, Y = 0.f;
		const bool bFront = UGameplayStatics::ProjectWorldToScreen(PC, M.At, Pixel, true); if (bFront) { X = static_cast<float>(Pixel.X) * Scale; Y = static_cast<float>(Pixel.Y) * Scale; }
		const bool bIn = bFront && X > 40.f && X < Size.X - 40.f && Y > 40.f && Y < Size.Y - 60.f;
		if (bIn)
		{
			const float S = bGoal ? 11.f : FMath::Lerp(9.f, 5.5f, FMath::Clamp((Far - 4.f) / 41.f, 0.f, 1.f));
			if (bEnemy || M.Kind == ECallowayMark::Person)
			{	// Spitze nach unten ueber dem Kopf
				Shape({{X - S, Y - S * .8f}, {X, Y + S * .5f}, {X + S, Y - S * .8f}}, Shade, 6.5f); Shape({{X - S, Y - S * .8f}, {X, Y + S * .5f}, {X + S, Y - S * .8f}}, C, 3.f);
			}
			else if (bGoal)
			{	// Raute mit Punkt
				Shape({{X, Y - S}, {X + S, Y}, {X, Y + S}, {X - S, Y}, {X, Y - S}}, Shade, 6.f); Shape({{X, Y - S}, {X + S, Y}, {X, Y + S}, {X - S, Y}, {X, Y - S}}, C, 2.6f); Dot(X, Y, 3.f, C, L + 1u); if (Far >= 20.f) Words(Metres(Far), X, Y + S + 13.f, C);
			}
			else { Dot(X, Y, S * .75f + 2.f, Shade, L); Dot(X, Y, S * .75f, C, L + 1u); }
			if (!M.Text.IsEmpty() && Far < 70.f) Words(M.Text, X, Y - S - 11.f, FLinearColor(1.f, .62f, .16f, C.A));
			continue;
		}
		if (M.Kind == ECallowayMark::MyCar || M.Kind == ECallowayMark::Thing) continue;
		// Ausserhalb: Pfeil auf einem Oval, in die Richtung, in die man sich drehen muss
		const FVector To = Look.UnrotateVector(M.At - Eye); float DX = static_cast<float>(To.Y), DY = static_cast<float>(-To.Z) * .6f; if (To.X < 0.) DY = FMath::Abs(DX) * .35f + 1.f;
		const float Len = FMath::Max(.001f, FMath::Sqrt(DX * DX + DY * DY)); DX /= Len; DY /= Len; const float EX = MX + DX * MX * .62f, EY = MY + DY * MY * .62f, S = bEnemy ? 10.f : 12.f;
		const std::initializer_list<FVector2f> Arrow = {{EX - DX * S - DY * S, EY - DY * S + DX * S}, {EX, EY}, {EX - DX * S + DY * S, EY - DY * S - DX * S}}; C.A *= .85f; Shape(Arrow, Shade, 7.f); Shape(Arrow, C, 3.5f); if (bGoal && Far >= 20.f) Words(Metres(Far), EX - DX * 48.f, EY - DY * 28.f, C);
	}
	return Layer + 1;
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

static const TCHAR* CallowayKinds[calloway::kJobKinds] = {TEXT("Hauptgeschichte"), TEXT("Bezirke erobern"), TEXT("Einzelaufträge"), TEXT("Bodyguard-Geschichten"), TEXT("Geschäfte"), TEXT("Gesucht"), TEXT("Kurierfahrten"), TEXT("Große Coups"), TEXT("Straßenrennen"), TEXT("Kampfabende"), TEXT("Nebengeschichten")};
void SCallowayUi::JobsScreen(SScrollBox& List)
{
	calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const auto Go = [this](TFunction<void()> Do) { return [this, Do]() { Do(); if (Mode.IsValid()) Mode->SetUi(ECallowayUi::Play); }; };
	const auto Head = [&Add](const FString& T) { Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(T, 24, Bone, true)]); };
	const std::vector<int> OpenNow = G.OpenJobs();
	if (Page >= 0)
	{
		Head(CallowayKinds[Page]);
		if (G.Begun()) Add(Label(TEXT("  Erst „") + UStr(G.Mission().Title) + TEXT("“ zu Ende bringen. Danach geht das hier."), 12, Gold));
		for (const int J : OpenNow)
		{
			const calloway::FMission& M = calloway::Jobs()[static_cast<size_t>(J)]; if (M.Kind != Page) continue;
			const FString Where = M.District >= 0 ? UStr(calloway::Districts()[static_cast<size_t>(M.District)].Name) + TEXT(". ") : FString();
			Add(Row(UStr(M.Title), FString::Printf(TEXT("%s%s\n%s, %d Respekt"), *Where, *UStr(M.Brief), *Mark(M.Money), M.Respect), J == G.Active ? TEXT("Läuft gerade") : G.Begun() ? TEXT("Später") : TEXT("Annehmen"), !G.Begun() && !Mode->InCombat(), Go([this, J]() { Mode->Game().StartJob(J); }), false));
		}
		return;
	}
	Head(TEXT("Aufträge"));
	const calloway::FMission& Now = G.Mission(); const bool bFree = G.Step().Kind == calloway::EStep::Free;
	Add(Row(UStr(Now.Title), UStr(Now.Brief) + TEXT("\n\nJetzt: ") + UStr(G.Objective()) + TEXT("\n") + Mode->HowTo(), TEXT(""), false, []() {}));
	if (G.Resting()) Add(Row(TEXT("Geschichte weiterspielen"), TEXT("Du hast gerade frei. Das Telefon klingelt von selbst wieder. Wer nicht warten will, macht hier weiter."), TEXT("Weiter"), !Mode->InCombat(), Go([this]() { Mode->Game().EndRest(); }), false));
	if (G.Active != -1) Add(Row(TEXT("Auftrag abbrechen"), G.StoryDone() || G.StoryLocked() ? TEXT("Kostet nichts. Zurück zum freien Spiel.") : TEXT("Kostet nichts. Die Hauptgeschichte wartet genau dort, wo du warst."), TEXT("Abbrechen"), !Mode->InCombat(), Go([this]() { Mode->Game().LeaveJob(); }), false));
	if (G.StoryLocked()) Add(Label(FString::Printf(TEXT("  Die Geschichte geht weiter, wenn dir %d Bezirke gehören. Du hast %d."), G.DistrictsNeeded(), G.DistrictsOwned()), 12, Gold));
	else if (!G.StoryDone() && !bFree) { const int32 Ch = calloway::Missions()[static_cast<size_t>(G.MissionIndex)].Chapter; Add(Label(FString::Printf(TEXT("  Kapitel %d: %s"), Ch, *UStr(calloway::Chapters()[static_cast<size_t>(Ch - 1)])), 12, Gold)); }
	Add(Row(TEXT("Wagen"), TEXT("Er wird dir gebracht. Schneller geht es mit der Taste ") + Hot(ECallowayKey::CallCar) + TEXT("."), TEXT("Wagen rufen"), !Mode->Driving(), Go([this]() { Mode->SendForCar(); }), false));
	for (int32 K = 1; K < calloway::kJobKinds; ++K)
	{
		int32 N = 0, Total = 0; for (const int J : OpenNow) N += calloway::Jobs()[static_cast<size_t>(J)].Kind == K ? 1 : 0;
		int32 Finished = 0; for (const calloway::FMission& M : calloway::Jobs()) if (M.Kind == K) { ++Total; Finished += G.Done.count(M.Id) ? 1 : 0; }
		Add(Row(CallowayKinds[K], FString::Printf(TEXT("%d offen, %d von %d erledigt"), N, Finished, Total), N > 0 ? TEXT("Ansehen") : TEXT(""), true, [this, K]() { Open(EApp::Jobs, K); }, false));
	}
	if (G.DistrictsOwned() > 0) Add(Row(TEXT("Immer was los"), TEXT("Kleine Aufträge ohne Ende, jedes Mal ein anderer."), G.Begun() ? TEXT("Später") : TEXT("Annehmen"), !G.Begun() && !Mode->InCombat(), Go([this]() { Mode->Game().StartEndless(); }), false));
}
void SCallowayUi::EmpireScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const bool bDistrict = Page >= 0 && Page < calloway::kDistricts;
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 14))[Label(bDistrict ? UStr(calloway::Districts()[static_cast<size_t>(Page)].Name) : FString(TEXT("Imperium")), 24, Bone, true)]);
	if (!bDistrict)
	{
		Add(Label(TEXT("  In deinen Kassen liegen ") + Mark(G.TillTotal()) + TEXT(". Hol sie dort ab."), 12, Gold));
		for (int32 D = 0; D < calloway::kDistricts; ++D)
		{
			int32 Own = 0, Income = 0; for (const auto& B : G.Businesses) if (calloway::Locations()[static_cast<size_t>(B.first)].District == D) { ++Own; Income += G.TillAt(B.first); }
			Add(Row(UStr(calloway::Districts()[static_cast<size_t>(D)].Name), FString::Printf(TEXT("%d von 5 Geschäften, in den Kassen %s%s"), Own, *Mark(Income), G.OwnsDistrict(D) ? TEXT("") : TEXT("\nErobere den Bezirk, um hier frei zu kaufen.")), Own > 0 || G.OwnsDistrict(D) ? TEXT("Ansehen") : TEXT(""), true, [this, D]() { Open(EApp::Empire, D); }, false));
		}
		return;
	}
	Mode->Game().SeeApp(EApp::Travel); // steht in jedem Laden unter Hinfahren lassen
	for (int32 L = 0; L < calloway::kLocations; ++L)
	{
		const calloway::FLocation& X = calloway::Locations()[static_cast<size_t>(L)]; if (X.District != Page) continue;
		const auto Own = G.Businesses.find(L); const int32 Cost = G.BusinessCost(L);
		if (Own == G.Businesses.end()) { Add(Row(UStr(X.Name), FString::Printf(TEXT("%s, Kasse fasst %s"), *UStr(X.Business), *Mark(X.Income * static_cast<int32>(calloway::kTillMinutes))), Cost > 0 ? TEXT("Kaufen: ") + Mark(Cost) : TEXT(""), G.Money >= Cost, [this, L]() { Mode->Game().UpgradeBusiness(L); })); continue; }
		const bool bCapped = Cost == 0 && Own->second < calloway::kMaxBusiness;
		Add(Row(UStr(X.Name), FString::Printf(TEXT("%s, Stufe %d, Kasse %s von %s%s"), *UStr(X.Business), Own->second, *Mark(G.TillAt(L)), *Mark(G.TillCap(L)), bCapped ? TEXT("\nMehr Stufen gibt es über die Aufträge dieses Geschäfts.") : TEXT("")), Cost > 0 ? TEXT("Ausbauen: ") + Mark(Cost) : TEXT(""), G.Money >= Cost, [this, L]() { Mode->Game().UpgradeBusiness(L); }));
		if (Has(EApp::Travel)) Add(Row(TEXT("Hinfahren lassen"), TEXT("Schnellreise zu deinem Geschäft."), TEXT("Los"), !Mode->InCombat(), [this, L]() { Mode->Ride(L); }, false));
	}
}

// ---------------------------------------------------------------- Offene Stadt
static const TCHAR* CallowayShopKinds[] = {TEXT("Schuhladen"), TEXT("Herrenschneider"), TEXT("Hutsalon"), TEXT("Barbier"), TEXT("Waffen"), TEXT("Wagen"), TEXT("Essen"), TEXT("Kiosk"), TEXT("Apotheke"), TEXT("Blumen"), TEXT("Uhren und Schmuck")};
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
		Add(Row(UStr(C.Name), FString::Printf(TEXT("%d km/h, Auftreten %d%s"), Tacho(C.TopKmh), C.Style, bOwn ? TEXT("") : *(TEXT("\n") + Mark(C.Price) + TEXT(" bei ") + Dealer)), bNow ? TEXT("Gewählt") : bOwn ? TEXT("Nehmen") : TEXT(""), !bNow && !Mode->InCombat(), [this, Id]() { if (Mode->Game().SelectCar(Id) && !Mode->Driving()) Mode->CallCar(); }, false));
	}
	Add(Label(TEXT("  Neuen Lack gibt es in den Werkstätten."), 12, Gold));
}
void SCallowayUi::CityScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	const auto Head = [&Add](const FString& T, int32 Size) { Add(SNew(SBox).Padding(FMargin(6, 8, 0, 12))[Label(T, Size, Bone, true)]); };
	const auto Go = [this](const FVector& At, const FString& Name) { return [this, At, Name]() { Mode->SetWaypoint(At, Name); Mode->SetUi(ECallowayUi::Play); }; };
	Head(TEXT("Stadt"), 24);
	if (G.Wanted() > 0) Add(Row(FString::Printf(TEXT("Gesucht, Stufe %d von %d"), G.Wanted(), calloway::kMaxWanted), G.CanBribe() ? TEXT("Helene Falk kann die Akte verschwinden lassen.") : TEXT("Sie suchen dort, wo sie dich zuletzt gesehen haben. Bleib außer Sicht oder wechsle ungesehen den Wagen."), G.CanBribe() ? TEXT("Anrufen: ") + Mark(G.BribeCost()) : TEXT(""), G.Money >= G.BribeCost(), [this]() { Mode->BribePolice(); }));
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
	const int32 Sum = G.EveningBalance(); Add(SNew(SBox).Padding(FMargin(6, 0, 0, 12))[Label(Sum >= 0 ? TEXT("Im Schnitt +") + Mark(Sum) + TEXT(" je Abend. Der Abend vergeht mit deinen Aufträgen.") : TEXT("Miete: ") + Mark(-Sum) + TEXT(" je Abend. Der Abend vergeht mit deinen Aufträgen."), 12, Gold)]);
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
/** Tafel neben dem Ausstellungswagen: Werte, Farben, Probefahrt, Kaufen. */
void SCallowayUi::CarScreen(SScrollBox& List)
{
	const calloway::FGame& G = Mode->Game(); const int32 Good = Mode->ShownCar(), Shop = Mode->OpenShop(); const calloway::FGood& X = calloway::Goods()[static_cast<size_t>(Good)]; const calloway::FCarType& C = calloway::Cars()[static_cast<size_t>(calloway::FindCar(X.Ref))];
	const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; }; const int32 Price = G.Price(Shop, Good);
	Add(SNew(SBox).Padding(FMargin(6, 4, 0, 2))[Label(UStr(X.Name), 30, Bone, true)]);
	Add(SNew(SBox).Padding(FMargin(6, 0, 0, 18))[Label(Mark(Price), 22, Gold, true)]);
	const auto Bar = [&](const TCHAR* Name, float Share, const FString& Value)
	{
		Add(SNew(SBox).Padding(FMargin(6, 0, 6, 12))[SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[Label(Name, 13, FLinearColor(.6f, .54f, .48f))] + SHorizontalBox::Slot().AutoWidth()[Label(Value, 13, Bone, true, false)]]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 5, 0, 0)[SNew(SBox).HeightOverride(6)[SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(FMath::Clamp(Share, .05f, 1.f))[SNew(SBorder).BorderImage(Round(Gold, 3.f))[SNew(SBox)]]
				+ SHorizontalBox::Slot().FillWidth(FMath::Max(.001f, 1.f - Share))[SNew(SBorder).BorderImage(Round(FLinearColor(.06f, .055f, .06f), 3.f))[SNew(SBox)]]]]]);
	};
	Bar(TEXT("Spitze"), static_cast<float>(C.TopKmh - 60) / 19.f, FString::Printf(TEXT("%d km/h"), Tacho(C.TopKmh))); Bar(TEXT("Anzug"), static_cast<float>(C.Accel - 70) / 30.f, FString::Printf(TEXT("%d %%"), C.Accel)); Bar(TEXT("Kurven"), static_cast<float>(C.Turn - 70) / 40.f, FString::Printf(TEXT("%d %%"), C.Turn)); Bar(TEXT("Auftreten"), static_cast<float>(C.Style) / 5.f, FString::Printf(TEXT("%d von 5"), C.Style));
	Add(SNew(SBox).Padding(FMargin(6, 8, 0, 10))[Label(TEXT("Lack, im Preis enthalten"), 14, Bone, true)]);
	TSharedRef<SHorizontalBox> Colors = SNew(SHorizontalBox); TArray<int32> All; All.Add(C.Color); for (const calloway::FGood& L : calloway::Goods()) if (L.Kind == calloway::EGood::Lack) All.AddUnique(L.Color);
	for (const int32 One : All) Colors->AddSlot().AutoWidth().Padding(0, 0, 10, 0)[SNew(SBorder).BorderImage(Round(One == Mode->ShownColor() ? Gold : FLinearColor(.05f, .045f, .05f), 12.f)).Padding(FMargin(4))[SNew(SBox).WidthOverride(46).HeightOverride(38)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(CallowayRgb(One), 9.f)).OnClicked_Lambda([this, One]() { if (Mode.IsValid()) { Mode->ShowPaint(One); Mode->Blip(TEXT("Tippen")); } Refresh(); return FReply::Handled(); })]]];
	Add(SNew(SBox).Padding(FMargin(6, 0, 0, 20))[Colors]);
	Add(Row(TEXT("Kaufen"), G.Money >= Price ? FString(Has(EApp::Garage) ? TEXT("Er steht danach vor der Tür. Dein alter Wagen kommt in die Garage.") : TEXT("Er steht danach vor der Tür. Dein alter Wagen bleibt deiner und wartet, bis du eine Garage hast.")) : FString(TEXT("Dir fehlen noch ")) + Mark(Price - G.Money) + TEXT("."), Mark(Price), G.CanBuy(Shop, Good), [this]() { Mode->BuyShown(); }));
	Add(Row(TEXT("Probefahrt"), TEXT("Eine Runde um den Block, kostet nichts."), TEXT("Einsteigen"), !Mode->Driving(), [this]() { Mode->TestDrive(); }, false));
	Add(Row(TEXT("Andere Wagen"), TEXT("Zurück zur Liste."), TEXT("Zurück"), true, [this]() { Mode->LeaveCarView(); }, false));
}
void SCallowayUi::ShopScreen(SScrollBox& List)
{
	if (Mode->ShownCar() >= 0) { CarScreen(List); return; }
	const calloway::FGame& G = Mode->Game(); const int32 Shop = Mode->OpenShop(); const calloway::FShop& S = calloway::Shops()[static_cast<size_t>(Shop)];
	const auto Add = [&List](TSharedRef<SWidget> W) { List.AddSlot()[W]; };
	Add(SNew(SBox).Padding(FMargin(6, 4, 0, 4))[Label(UStr(S.Name), 26, Bone, true)]);
	Add(SNew(SBox).Padding(FMargin(6, 0, 0, 14))[Label(UStr(S.Keeper) + (G.OwnsDistrict(calloway::DistrictAt(S.CellX, S.CellY)) ? TEXT(". Dein Bezirk: 20 % Rabatt.") : TEXT("")), 13, Gold)]);
	for (const int I : S.Goods)
	{
		const calloway::FGood& X = calloway::Goods()[static_cast<size_t>(I)]; const int32 Slot = CallowaySlot(X.Kind); const bool bOnce = Slot >= 0 || X.Kind == calloway::EGood::Waffe || X.Kind == calloway::EGood::Wagen || X.Kind == calloway::EGood::Schmuck, bOwn = bOnce && G.Owns(X.Id);
		FString Info;
		switch (X.Kind)
		{
		case calloway::EGood::Waffe: { const calloway::FWeapon& W = calloway::Weapons()[static_cast<size_t>(calloway::FindWeapon(X.Ref))]; Info = FString::Printf(TEXT("%d Schuss im Magazin%s. Eine Packung Munition liegt bei."), W.Magazine, W.Noise == 0 ? TEXT(", macht keinen Lärm") : TEXT("")); break; }
		case calloway::EGood::Munition: { const calloway::FWeapon& W = calloway::Weapons()[static_cast<size_t>(calloway::FindWeapon(X.Ref))]; const auto A = G.Ammo.find(X.Ref); Info = G.Owns(X.Ref) ? FString::Printf(TEXT("%d Schuss. Du hast %d von %d."), W.Pack, A == G.Ammo.end() ? 0 : A->second, W.MaxAmmo) : FString(TEXT("Dafür brauchst du erst die Waffe.")); break; }
		case calloway::EGood::Wagen: { const calloway::FCarType& C = calloway::Cars()[static_cast<size_t>(calloway::FindCar(X.Ref))]; Info = FString::Printf(TEXT("%d km/h, Auftreten %d"), Tacho(C.TopKmh), C.Style); break; }
		case calloway::EGood::Essen: Info = TEXT("Füllt dein Leben wieder auf."); break;
		case calloway::EGood::Lack: Info = TEXT("Neuer Lack für den Wagen, den du gerade fährst."); break;
		case calloway::EGood::Dienst: Info = X.Id == "zeitung" ? TEXT("In den Kleinanzeigen steht, wo eine Buchseite liegt.") : X.Id == "rasur" ? TEXT("Danach erkennt dich so schnell keiner.") : TEXT(""); break;
		case calloway::EGood::Schmuck: Info = FString::Printf(TEXT("Macht Eindruck: Respekt +%d"), X.Style); break;
		default: Info = FString::Printf(TEXT("Auftreten %d"), X.Style); break;
		}
		const std::string Id = X.Id;
		if (bOwn && Slot >= 0) { const bool bWorn = G.Worn[Slot] == X.Id; Add(Row(UStr(X.Name), Info, bWorn ? TEXT("Trägst du") : TEXT("Anziehen"), !bWorn, [this, Slot, Id]() { Mode->Game().Wear(Slot, Id); }, false)); continue; }
		if (X.Kind == calloway::EGood::Wagen && !bOwn) { Add(Row(UStr(X.Name), Info + TEXT(". ") + Mark(G.Price(Shop, I)), TEXT("Ansehen"), true, [this, I]() { if (!Mode->ShowCar(I)) Mode->BuyHere(I); }, false)); continue; }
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
	+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)[SNew(SButton).IsFocusable(false).ButtonStyle(Style(Card, 10.f)).HAlign(HAlign_Center).ContentPadding(FMargin(12, 11)).OnClicked_Lambda([this]() { if (Mode.IsValid()) Mode->TogglePhone(); return FReply::Handled(); })[Label(TEXT("Gehen [") + Hot(ECallowayKey::Phone) + TEXT("]"), 13, Bone, true, false)]];
}

TSharedRef<SWidget> SCallowayUi::Screen()
{
	if (!Mode.IsValid()) return SNew(SBox);
	if (!Has(App)) { App = EApp::Home; Page = -1; } // anderer Spielstand geladen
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
		Add(Row(TEXT("Spielstand"), TEXT("Das Spiel speichert nach jedem Schritt von selbst."), TEXT("Jetzt speichern"), true, [this]() { Mode->Save(); }));
		Add(Row(TEXT("Feierabend"), TEXT("Speichert und beendet das Spiel."), TEXT("Beenden"), true, [this]() { Mode->Quit(); }));
		OptionRows(Add, ETab::Sound); OptionRows(Add, ETab::Picture); OptionRows(Add, ETab::Keys);
		{
			FString All; for (int32 I = 0; I < CallowayActions().Num(); ++I) All = All + CallowayActions()[I].Name + TEXT(": ") + Hot(static_cast<ECallowayKey>(I)) + TEXT("\n");
			Add(Row(TEXT("Steuerung"), All + TEXT("\nÄndern kannst du sie in der Pause (Esc) unter Einstellungen."), TEXT(""), false, []() {}));
		}
	}
	return List;
}
