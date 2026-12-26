// Oberflaeche: Hauptmenue, HUD, Untertitel, Antworten und das Telefon. Komplett in Slate, ohne Editor-Dateien.
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Core/CallowayKarte.h"

class ACallowayMode;
struct FKey;
class SBox;

/** Stadtplan aus Core/CallowayKarte.cpp: im Wagen als Navi mit der Fahrtrichtung oben, im Handy mit Norden oben. */
/** Ausschnitt der Karte im Handy. Gehoert der Oberflaeche, damit er beim Neuaufbau der Seite stehen bleibt. */
struct FCallowayPlan { float X = 0.f, Y = 0.f, Zoom = 0.f; };

class SCallowayMap : public SLeafWidget
{
public:
	enum class EKind : uint8 { Navi, Plan };
	SLATE_BEGIN_ARGS(SCallowayMap) : _Mode(nullptr), _Kind(EKind::Navi) {}
		SLATE_ARGUMENT(ACallowayMode*, Mode)
		SLATE_ARGUMENT(EKind, Kind)
		SLATE_ARGUMENT(TSharedPtr<FCallowayPlan>, Plan)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs) { Mode = InArgs._Mode; Kind = InArgs._Kind; Plan = InArgs._Plan; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(320.0, 210.0); }
	/** Im Handy: Rad zoomt auf die Maus, ziehen verschiebt, klicken setzt ein Ziel, rechts klicken loescht es. */
	virtual FReply OnMouseWheel(const FGeometry& Geo, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event) override;
private:
	calloway::FKartenblick Look(const FGeometry& Geo) const;
	TSharedPtr<FCallowayPlan> Plan;
	FVector2f Grip = FVector2f(0.f, 0.f);
	bool bGrip = false, bDragged = false;
	TWeakObjectPtr<ACallowayMode> Mode;
	EKind Kind = EKind::Navi;
};

/** Kleine ruhige Zeichen ueber Zielen, Leuten und Gegnern. Was nicht im Bild ist, zeigt ein Pfeil am Rand. */
class SCallowayMarks : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCallowayMarks) : _Mode(nullptr) {}
		SLATE_ARGUMENT(ACallowayMode*, Mode)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs) { Mode = InArgs._Mode; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.0, 1.0); }
private:
	TWeakObjectPtr<ACallowayMode> Mode;
};

class SCallowayUi : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCallowayUi) : _Mode(nullptr) {}
		SLATE_ARGUMENT(ACallowayMode*, Mode)
	SLATE_END_ARGS()
	void Construct(const FArguments& InArgs);
	/** Baut Telefon-App und Antworten neu auf. */
	void Refresh();
	/** Telefon direkt auf der Seite mit Einstellungen und Steuerung. */
	void OpenSystem() { Open(EApp::Settings); }
	void OpenMap() { Open(EApp::Map); }
	/** Haupt- oder Pausemenue auf der ersten Seite. */
	void OpenMenu();
	/** Fotolauf: Einstellungen mit der Tastenbelegung. */
	void OpenKeys() { MenuPage = EMenu::Options; Tab = ETab::Keys; Refresh(); }
	// --- Tasten im Menue, siehe ACallowayMode::MenuKeys ---
	void Move(int32 Way);
	void Turn(int32 Way);
	void Confirm();
	void Back();
	bool Listens() const { return Listening >= 0; }
	/** Die Taste, auf die gewartet wurde. Ungueltig: abgebrochen. */
	void Caught(const FKey& Key);

private:
	using EApp = calloway::EApp; // welche App wann da ist: calloway::Apps()
	TWeakObjectPtr<ACallowayMode> Mode;
	TSharedPtr<SBox> MenuBox, PhoneScreen, ChoiceBox, PlaceBox;
	EApp App = EApp::Home;
	/** Seit wann eine neue Kachel zu sehen ist. Unter 0: noch nie, dann waechst sie beim naechsten Mal herein. */
	float Born[calloway::kApps];
	enum class EMenu : uint8 { Start, Fresh, Options, Pause, Again, Home, Leave, Credits };
	enum class ETab : uint8 { Sound, Picture, Keys, Saves };
	EMenu MenuPage = EMenu::Start;
	ETab Tab = ETab::Sound;
	EMenu Root() const;
	void Go(EMenu To);
	/** Was sich im Menue mit Pfeilen oder Steuerkreuz anwaehlen laesst. */
	struct FPick { TFunction<void()> Run; TFunction<void(int32)> Turn; TSharedPtr<SWidget> Widget; };
	TArray<FPick> Picks;
	TSharedPtr<class SScrollBox> MenuList;
	int32 Picked = -1, Listening = -1;
	bool bPicking = false;
	FString MenuNote;
	/** Meldet eine Zeile zum Anwaehlen an und umrahmt sie, solange sie dran ist. */
	TSharedRef<SWidget> Pickable(TSharedRef<SWidget> In, TFunction<void()> Run, TFunction<void(int32)> Turner = nullptr);
	TSharedPtr<FCallowayPlan> MapPlan; // Ausschnitt der Karte im Handy
	bool Has(EApp In) const;
	int32 Page = -1; // Unterseite: Auftragsart oder Bezirk, -1 = Uebersicht

	void Open(EApp In, int32 InPage = -1);
	void JobsScreen(class SScrollBox& List);
	void EmpireScreen(class SScrollBox& List);
	void GarageScreen(class SScrollBox& List, bool bAtHideout);
	void CityScreen(class SScrollBox& List);
	void ShopScreen(class SScrollBox& List);
	void CarScreen(SScrollBox& List);
	void HideoutScreen(class SScrollBox& List);
	void ChatScreen(class SScrollBox& List);
	void SocialScreen(class SScrollBox& List);
	void RadioScreen(class SScrollBox& List);
	void EstateScreen(class SScrollBox& List);
	/** Kaufen, mieten, ausbauen, feiern. bHere: der Boss steht davor. */
	void EstateRows(class SScrollBox& List, int32 Estate, bool bHere);
	TSharedRef<SWidget> Avatar(const FString& Name, float Size);
	TSharedRef<SWidget> Bubble(const FString& Text, bool bMine);
	TSharedRef<SWidget> Tap(const FString& Text, const FLinearColor& Color, bool bEnabled, TFunction<void()> Run);
	TSharedRef<SWidget> Place();
	TSharedRef<SWidget> Menu();
	TSharedRef<SWidget> MenuContent();
	/** Ton, Bild und Maus: im Menue und im Telefon dieselben Zeilen. */
	void OptionRows(TFunction<void(TSharedRef<SWidget>)> Add, ETab Of);
	void KeyRows(TFunction<void(TSharedRef<SWidget>)> Add);
	/** Zeile mit Minus und Plus. Der Wert wird jedes Bild neu gelesen, deshalb bleibt die Liste beim Verstellen stehen. */
	TSharedRef<SWidget> Step(const FString& Title, TFunction<FString()> Value, TFunction<void(int32)> Run, float Width = 104.f);
	TSharedRef<SWidget> Hud();
	TSharedRef<SWidget> Phone();
	TSharedRef<SWidget> Screen();
	TSharedRef<SWidget> HomeScreen();
	TSharedRef<SWidget> MapScreen();
	TSharedRef<SWidget> Choices();
	TSharedRef<SWidget> Row(const FString& Title, const FString& Info, const FString& Action, bool bEnabled, TFunction<void()> Run, bool bPay = true);
};
