// Oberflaeche: Hauptmenue, HUD, Untertitel, Antworten und das Telefon. Komplett in Slate, ohne Editor-Dateien.
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Core/CallowayKarte.h"

class ACallowayMode;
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

private:
	enum class EApp : uint8 { Home, Jobs, Messages, Guards, Empire, Gear, Map, Settings, Garage, City, Social, Radio, Estate };
	TWeakObjectPtr<ACallowayMode> Mode;
	TSharedPtr<SBox> MenuBox, PhoneScreen, ChoiceBox, PlaceBox;
	EApp App = EApp::Home;
	enum class EMenu : uint8 { Start, Fresh, Options, Keys };
	EMenu MenuPage = EMenu::Start;
	TSharedPtr<FCallowayPlan> MapPlan; // Ausschnitt der Karte im Handy
	int32 Page = -1; // Unterseite: Auftragsart oder Bezirk, -1 = Uebersicht

	void Open(EApp In, int32 InPage = -1);
	void JobsScreen(class SScrollBox& List);
	void EmpireScreen(class SScrollBox& List);
	void GarageScreen(class SScrollBox& List, bool bAtHideout);
	void CityScreen(class SScrollBox& List);
	void ShopScreen(class SScrollBox& List);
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
	/** Ton, Maus und Bild: im Hauptmenue und im Telefon dieselben Zeilen. */
	void OptionRows(TFunction<void(TSharedRef<SWidget>)> Add);
	TSharedRef<SWidget> Step(const FString& Title, const FString& Value, TFunction<void(int32)> Run);
	TSharedRef<SWidget> Hud();
	TSharedRef<SWidget> Phone();
	TSharedRef<SWidget> Screen();
	TSharedRef<SWidget> HomeScreen();
	TSharedRef<SWidget> MapScreen();
	TSharedRef<SWidget> Choices();
	TSharedRef<SWidget> Row(const FString& Title, const FString& Info, const FString& Action, bool bEnabled, TFunction<void()> Run, bool bPay = true);
};
