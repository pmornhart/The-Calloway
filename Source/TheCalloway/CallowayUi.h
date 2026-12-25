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

private:
	enum class EApp : uint8 { Home, Jobs, Messages, Guards, Empire, Gear, Map, Settings, Garage, City };
	TWeakObjectPtr<ACallowayMode> Mode;
	TSharedPtr<SBox> PhoneScreen, ChoiceBox, PlaceBox;
	EApp App = EApp::Home;
	int32 Page = -1; // Unterseite: Auftragsart oder Bezirk, -1 = Uebersicht

	void Open(EApp In, int32 InPage = -1);
	void JobsScreen(class SScrollBox& List);
	void EmpireScreen(class SScrollBox& List);
	void GarageScreen(class SScrollBox& List, bool bAtHideout);
	void CityScreen(class SScrollBox& List);
	void ShopScreen(class SScrollBox& List);
	void HideoutScreen(class SScrollBox& List);
	TSharedRef<SWidget> Place();
	TSharedRef<SWidget> Menu();
	TSharedRef<SWidget> Hud();
	TSharedRef<SWidget> Phone();
	TSharedRef<SWidget> Screen();
	TSharedRef<SWidget> HomeScreen();
	TSharedRef<SWidget> MapScreen();
	TSharedRef<SWidget> Choices();
	TSharedRef<SWidget> Row(const FString& Title, const FString& Info, const FString& Action, bool bEnabled, TFunction<void()> Run, bool bPay = true);
};
