// Oberflaeche: Hauptmenue, HUD, Untertitel, Antworten und das Telefon. Komplett in Slate, ohne Editor-Dateien.
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ACallowayMode;
class SBox;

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

private:
	enum class EApp : uint8 { Home, Jobs, Messages, Guards, Empire, Gear, Map, Settings, Garage, City, Social, Radio, Estate };
	TWeakObjectPtr<ACallowayMode> Mode;
	TSharedPtr<SBox> MenuBox, PhoneScreen, ChoiceBox, PlaceBox;
	EApp App = EApp::Home;
	enum class EMenu : uint8 { Start, Fresh, Options, Keys };
	EMenu MenuPage = EMenu::Start;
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
