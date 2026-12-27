// Fotolauf: Das Spiel stellt feste Szenen nach und fotografiert sie nach Saved/Fotos. So sieht man nach jeder Aenderung, wie es wirklich aussieht.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayHaeuser.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayBruecke.h"
#include "Core/CallowayFluss.h"
#include "Core/CallowayLand.h"
#include "Core/CallowayRing.h"
#include "Camera/CameraActor.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#endif

struct FCallowayPhoto { const TCHAR* Name; float Seconds; bool bUi; };
static const FCallowayPhoto GPhotos[] = {
	{TEXT("01_menue"), 6.f, true}, {TEXT("02_strasse"), 9.f, true}, {TEXT("03_stadt_von_oben"), 5.f, false}, {TEXT("04_lucian"), 5.f, false}, {TEXT("05_wagen"), 5.f, false},
	{TEXT("06_im_wagen"), 6.f, true}, {TEXT("07_handy"), 4.f, true}, {TEXT("08_telefonat"), 3.f, true}, {TEXT("09_laden"), 6.f, false}, {TEXT("10_kampf"), 1.6f, true}, {TEXT("11_schaufenster"), 5.f, false}, {TEXT("12_regen"), 5.f, false},
	{TEXT("13_strassenleben"), 4.f, false}, {TEXT("14_faustschlag"), 3.f, false}, {TEXT("15_autos"), 5.f, false}, {TEXT("16_haeuser"), 5.f, false},
	{TEXT("17_szene_hut"), 5.2f, true}, {TEXT("18_szene_waffe"), 7.6f, true}, {TEXT("19_szene_gesicht"), 2.4f, true},
	{TEXT("20_zimmer_bar"), 3.f, false}, {TEXT("21_zimmer_salon"), 3.f, false}, {TEXT("22_zimmer_halle"), 3.f, false}, {TEXT("23_zimmer_turm"), 3.f, false},
	{TEXT("24_nacht_klar"), 5.f, false}, {TEXT("25_tag"), 5.f, false}, {TEXT("26_abendrot"), 5.f, false}, {TEXT("27_gewitter"), 4.f, false}, {TEXT("28_nebel"), 5.f, false},
	{TEXT("29_skyline"), 5.f, false}, {TEXT("30_navi"), 6.f, true}, {TEXT("31_handykarte"), 4.f, true}, {TEXT("32_haeuser_tag"), 5.f, false},
	{TEXT("33_park"), 5.f, false}, {TEXT("34_ufer"), 5.f, false}, {TEXT("35_stadt_bei_nacht"), 5.f, false},
	{TEXT("36_pause"), 3.f, true}, {TEXT("37_tasten"), 3.f, true}, {TEXT("38_unfall"), 4.6f, false}, {TEXT("39_auf_der_bank"), 5.f, false},
	{TEXT("40_scheiben"), 3.f, false}, {TEXT("41_autohaus"), 6.f, false}, {TEXT("42_wagen_ansehen"), 5.f, true}, {TEXT("43_ampel"), 9.f, false}, {TEXT("44_ampel_gruen"), 11.f, false},
	{TEXT("45_nachladen"), 2.6f, false}, {TEXT("46_einsteigen"), 1.9f, false}, {TEXT("47_telefon_am_steuer"), 3.f, false}, {TEXT("48_aus_dem_wagen"), 2.4f, false},
	{TEXT("49_bruecke_nacht"), 5.f, false}, {TEXT("50_bruecke_tag"), 5.f, false}, {TEXT("51_fahrt_ueber_die_bruecke"), 6.f, true}, {TEXT("52_schwimmen"), 4.f, false}, {TEXT("53_wagen_im_hafen"), 3.4f, false},
	{TEXT("54_stahlwerk"), 5.f, false}, {TEXT("55_kraftwerk"), 5.f, false}, {TEXT("56_werft"), 5.f, false}, {TEXT("57_bahnhof"), 5.f, false}, {TEXT("58_casino"), 5.f, false},
	{TEXT("59_autobahn_tag"), 5.f, false}, {TEXT("60_autobahn_nacht"), 6.f, true}, {TEXT("61_abfahrt"), 5.f, false}, {TEXT("62_landstrasse"), 5.f, false}, {TEXT("63_konditorei"), 5.f, false}, {TEXT("64_kinotheke"), 5.f, false}, {TEXT("65_spielbar"), 5.f, false}, {TEXT("66_apotheke"), 5.f, false}, {TEXT("67_hutsalon"), 5.f, false}, {TEXT("68_uhren"), 5.f, false}, {TEXT("69_barbier"), 5.f, false}, {TEXT("70_roesterei"), 5.f, false},
	{TEXT("71_innen_grandhotel"), 7.f, false}, {TEXT("72_innen_kino"), 7.f, false}, {TEXT("73_innen_apotheke"), 7.f, false}, {TEXT("74_innen_hutsalon"), 7.f, false}, {TEXT("75_innen_casino"), 7.f, false}, {TEXT("76_innen_bahnhof"), 7.f, false}, {TEXT("77_innen_schwarze_moewe"), 7.f, false}, {TEXT("78_innen_sternwarte"), 7.f, false}};
static constexpr int32 GPhotoCount = 78;
/** Stelle an der Westbruecke: S Meter ab der Stadt, Q Meter nach rechts, Up Meter ueber der Fahrbahn. */
static FVector PhotoBridge(float S, float Q, float Up) { const calloway::FPoint P = calloway::bruecke::Punkt(S, Q); return FVector(P.X, P.Y, calloway::bruecke::Hoehe(S) + Up) * 100.f; }
/** Tuer eines Orts nach seinem Namen im Spielkern. */
static FVector PhotoPlace(const char* Id) { for (int32 I = 0; I < calloway::kLocations; ++I) if (calloway::Locations()[static_cast<size_t>(I)].Id == Id) return ACallowayCity::LocationPoint(I); return FVector::ZeroVector; }
static const char* const GPhotoShops[] = {"konditorei", "kinotheke", "spielbar", "apotheke", "hutsalon", "uhren", "barbier", "roesterei"};
static FVector PhotoShop(const char* Id) { for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) if (calloway::Shops()[static_cast<size_t>(I)].Id == Id) return ACallowayCity::ShopPoint(I); return ACallowayCity::ShopPoint(0); }
/** Orte, die von innen aufgenommen werden (Core/CallowayOrte.h). */
static const char* const GPhotoRooms[] = {"grandhotel", "kino", "apotheke", "hutsalon", "casino", "bahnhof", "schwarze_moewe", "sternwarte"};
static const calloway::orte::FHaus& PhotoRoom(int32 I) { const calloway::orte::FHaus* H = calloway::orte::Finde(GPhotoRooms[I]); return H ? *H : calloway::orte::Haeuser().front(); }
/** Punkt in einem dieser Haeuser: X laengs der Vorderwand, Y hinein, in Zentimetern. */
static FVector PhotoIn(const ACallowayCity* City, int32 I, const FVector& P)
{
	if (City && City->Homes) for (int32 K = 0; K < City->Homes->Count(); ++K) if (&City->Homes->House(K) == &PhotoRoom(I)) return City->Homes->Frame(K).TransformPosition(P); // auch Laeden und Clubs
	const calloway::orte::FHaus& H = PhotoRoom(I); FVector Door = FVector::ZeroVector; for (int32 L = 0; L < calloway::kLocations; ++L) if (calloway::Locations()[static_cast<size_t>(L)].Id == H.Id) Door = ACallowayCity::HouseDoor(L); // 1,1 m vor der Wand
	return ACallowayCity::Off(Door, P + FVector(0, 110, 0));
}
/** Auf einer Autobahn, Rampe oder Landstrasse: S Meter ab ihrem Anfang, Q Meter rechts der Mitte, Up Meter ueber dem Belag. */
static FVector PhotoLane(int32 Lane, float S, float Q, float Up) { const calloway::ring::FSchnitt X = calloway::ring::Schnitt(calloway::ring::Bahnen()[static_cast<size_t>(Lane)], S); const calloway::FPoint P = calloway::ring::Quer(X, Q); return FVector(P.X, P.Y, X.Z + Up) * 100.f; }
/** Die laengste Landstrasse. */
static int32 PhotoCountry() { int32 Best = 0; float Long = 0.f; for (int32 I = 0; I < static_cast<int32>(calloway::ring::Bahnen().size()); ++I) { const calloway::ring::FBahn& B = calloway::ring::Bahnen()[static_cast<size_t>(I)]; if (B.Art == calloway::ring::EBahn::Land && B.Lang() > Long) { Long = B.Lang(); Best = I; } } return Best; }
/** Erste Abfahrt, die es gibt. */
static int32 PhotoRamp() { for (int32 I = 0; I < static_cast<int32>(calloway::ring::Stellen().size()); ++I) if (const int32 L = calloway::ring::Rampe(I, true, false); L >= 0) return L; return 0; }
static const char* const GPhotoPlaces[] = {"stahlwerk", "kraftwerk", "werft", "bahnhof", "casino"};
static calloway::FPoint PhotoCore(const FVector& P) { return {static_cast<float>(P.X) / 100.f, static_cast<float>(P.Y) / 100.f}; }
/** An der Haltelinie der Ampelkreuzung, die dem ersten Laden am naechsten liegt: Back Meter davor, Right Meter rechts der Strassenmitte. */
static FVector PhotoCrossing(float Back, float Right, float Up)
{
	namespace Fl = calloway::fluss; namespace Ne = calloway::netz; const calloway::FPoint From = PhotoCore(ACallowayCity::ShopPoint(0)); int32 Best = -1; float Far = 1e9f;
	for (int32 I = 0; I < static_cast<int32>(Ne::Knoten().size()); ++I) if (Fl::Ampel(I)) { const calloway::FPoint P = Ne::Knoten()[static_cast<size_t>(I)].P; const float D = FMath::Sqrt((P.X - From.X) * (P.X - From.X) + (P.Y - From.Y) * (P.Y - From.Y)); if (D < Far) { Far = D; Best = I; } }
	if (Best < 0) return ACallowayCity::ShopPoint(0);
	// Der Arm mit der laengsten Strasse, dort ist Platz fuer die Kamera
	const auto& Arms = Ne::Knoten()[static_cast<size_t>(Best)].Arme; int32 Arm = 0; float Long = 0.f; for (int32 A = 0; A < static_cast<int32>(Arms.size()); ++A) { const float L = Ne::Strassen()[static_cast<size_t>(Arms[static_cast<size_t>(A)])].Lang(); if (L > Long) { Long = L; Arm = A; } }
	const Fl::FHalt H = Fl::Halt(Best, Arm); return FVector(H.P.X - H.V.X * Back - H.V.Y * Right, H.P.Y - H.V.Y * Back + H.V.X * Right, Up) * 100.f;
}
/** Auf der Strasse vor einem Ort: Along Meter die Strasse entlang, Right Meter neben der Mitte. Ueber das Ende hinaus geradeaus weiter. */
static FVector PhotoStreet(const char* Id, float Along, float Right, float Up)
{
	namespace Ne = calloway::netz; const Ne::FNah N = Ne::Nah(PhotoCore(PhotoPlace(Id)), 80.f, true); if (N.Strasse < 0) return PhotoPlace(Id) + FVector(Along, Right, Up) * 100.f;
	const Ne::FStrasse& G = Ne::Strassen()[static_cast<size_t>(N.Strasse)]; const float S = N.S + Along, In = FMath::Clamp(S, 0.f, G.Lang()); const Ne::FStelle B = Ne::Bei(G, In);
	return FVector(B.P.X + B.V.X * (S - In) - B.V.Y * Right, B.P.Y + B.V.Y * (S - In) + B.V.X * Right, Up) * 100.f;
}
/** Am Strand neben dem Westviertel, Along: naechste Stelle am Ufer. */
static FVector PhotoBeach(int32 Along, float Up)
{
	const std::vector<calloway::wasser::FLeiter>& All = calloway::wasser::Leitern(); const int32 I = calloway::wasser::Naechste({-2115.f, 1238.f}); const calloway::wasser::FLeiter& L = All[static_cast<size_t>((I + Along) % static_cast<int32>(All.size()))];
	return FVector(L.Land.X, L.Land.Y, L.Hoch + Up) * 100.f;
}
/** Im groessten Park auf dem Weg, Part von 0 bis 1. */
static FVector PhotoPark(float Part, float Up)
{
	const std::vector<calloway::FPoint>* Best = nullptr; for (const calloway::netz::FParkweg& W : calloway::netz::Parkwege()) if (!Best || W.P.size() > Best->size()) Best = &W.P;
	if (!Best || Best->empty()) return ACallowayCity::ShopPoint(0); const calloway::FPoint P = (*Best)[static_cast<size_t>(Part * static_cast<float>(Best->size() - 1))]; return FVector(P.X, P.Y, Up) * 100.f;
}
/** Vom Aussichtspunkt in den Bergen auf die ganze Stadt. */
static FVector PhotoView() { float High = 0.f; calloway::land::Boden(calloway::land::kAussicht, High); return FVector(calloway::land::kAussicht.X, calloway::land::kAussicht.Y, High + 2.6f) * 100.f; }

static bool CallowayStillCompiling()
{
#if WITH_EDITOR
	return GShaderCompilingManager && GShaderCompilingManager->IsCompiling();
#else
	return false;
#endif
}

FVector ACallowayMode::PhotoSee(const FVector& About, const FVector& Eye)
{
	FHitResult Hit; FCollisionQueryParams Q; if (Boss) Q.AddIgnoredActor(Boss); if (Car) Q.AddIgnoredActor(Car); FVector At = Eye;
	if (GetWorld()->LineTraceSingleByObjectType(Hit, About, Eye, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) At = Hit.ImpactPoint + (About - Eye).GetSafeNormal() * 45.0;
	FTransform Gone; int32 Form = 0, Number = 0; FLinearColor Color; if (At.Z < 700. && City) City->TakeParked(At, Gone, Form, Color, Number);
	for (ACallowayCar* C : Traffic) if (C) C->SetActorHiddenInGame(FVector::Dist2D(C->GetActorLocation(), At) < 420.0); // faehrt gerade durchs Bild
	return At;
}
/** Einmal je Bild: die Szene herstellen. */
void ACallowayMode::PreparePhoto()
{
	for (ACallowayCar* C : Traffic) if (C) C->SetActorHiddenInGame(false);
	switch (PhotoStep)
	{
	case 0: Force(calloway::kErsteStunde, calloway::EWetter::Regen); break; // die ersten 23 Bilder bleiben mit frueheren vergleichbar
	case 1: StartGame(true); break;
	case 5: CallCar(); Boss->TeleportTo(Car->GetActorLocation() - Car->GetActorRightVector() * 250.f + FVector(0, 0, 40), Car->GetActorRotation()); EnterOrLeaveCar(); break;
	case 6: if (bDriving) EnterOrLeaveCar(); TogglePhone(); break;
	case 7: SetUi(ECallowayUi::Play); if (!calloway::PoliceTalk().Bribe.empty()) Speak(calloway::PoliceTalk().Bribe.front(), true); break;
	case 8: if (Ui == ECallowayUi::Talk) EndTalk(); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-60, -120, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 45.f)); break;
	case 9:
		SetUi(ECallowayUi::Play); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-700, -420, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 0.f));
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 0.f).Yaw, 0));
		for (int32 I = 0; I < 3; ++I) SpawnEnemy(I, Boss->GetActorLocation() + FVector(0, 0, -90));
		for (int32 I = 0; I < Enemies.Num(); ++I) Enemies[I]->TeleportTo(ACallowayCity::Off(Boss->GetActorLocation(), FVector(620.f + I * 130.f, (I - 1) * 230.f, 0)), ACallowayCity::Facing(Boss->GetActorLocation(), 180.f)); // ins Bild stellen
		break;
	case 10: for (ACallowayFighter* E : Enemies) if (E) E->Destroy(); Enemies.Reset(); Boss->SetActorHiddenInGame(true); break;
	case 12:
	case 13:
	{
		// Passanten auf den Gehweg stellen: einmal als Strassenbild, einmal einer in Reichweite der Faust
		for (int32 I = Walkers.Num() - 1; I >= 0; --I) if (Walkers[I] && FVector::Dist2D(Walkers[I]->GetActorLocation(), ACallowayCity::ShopPoint(0)) < 3500.0) { if (Walkers[I] == Partner) continue; Walkers[I]->Destroy(); DropWalker(I); } // sonst laeuft jemand vor der Kamera durch
		Boss->SetActorHiddenInGame(false); PanicUntil = 0.f; const FVector Shop = ACallowayCity::ShopPoint(0); if (PhotoStep == 12) Boss->TeleportTo(ACallowayCity::Off(Shop, FVector(1180, -40, 110)), ACallowayCity::Facing(Shop, 180.f)); else Boss->TeleportTo(ACallowayCity::Off(Shop, FVector(-900, -20, 110)), ACallowayCity::Facing(Shop, 0.f));
		for (int32 I = 0; I < (PhotoStep == 12 ? 6 : 1); ++I)
		{
			ACallowayFighter* W = SpawnFighter(PhotoStep == 12 ? ACallowayCity::Off(Shop, FVector(-1150.f + I * 215.f + (I * 37 % 5) * 28.f, I % 2 ? 78.f + I * 9.f : -58.f + I * 11.f, 0)) : ACallowayCity::Off(Shop, FVector(-804, -2, 0))); const bool bWoman = I % 2 == 1;
			W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.04f, .04f, .045f), I % 3 == 0, bWoman, TEXT("Passant 1")); W->bWalks = PhotoStep == 12; W->FollowTarget = ACallowayCity::Off(W->GetActorLocation(), FVector(PhotoStep == 12 ? 900 : -900, 0, 0)); W->SetActorRotation(ACallowayCity::Facing(Shop, PhotoStep == 12 ? 0.f : 180.f)); W->bGreeted = PhotoStep == 13;
			if (PhotoStep == 13) W->Greet(Boss->GetActorLocation(), 8.f, false);
			{ const FVector To = W->FollowTarget; AddWalker(W); W->bWalks = PhotoStep == 12; W->FollowTarget = To; }
		}
		break;
	}
	case 14:
		for (int32 I = 0; I < 5; ++I)
		{
			static const FLinearColor Lacks[] = {FLinearColor(.09f, .012f, .012f), FLinearColor(.012f, .03f, .07f), FLinearColor(.42f, .24f, .02f), FLinearColor(.015f, .045f, .025f), FLinearColor(.01f, .01f, .012f)};
			static const int32 Forms[] = {1, 2, -1, 3, 4}; ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) return; C->Paint(Lacks[I], false, Forms[I]); C->Seat(TEXT("Mann1"));
			C->SetActorLocationAndRotation(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-760.f + I * 380.f, -1050, 75)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), -68.f)); Parked.Add(C);
		}
		break;
	case 16:
		// Roccos Szene aus dem Theater: nebeneinander in der Reihe, die Waffe tief vor dem Bauch, dann beide, dann ueber die Koepfe auf die Buehne
		for (ACallowayCar* C : Parked) if (C) C->SetActorHiddenInGame(true);
		Game().Heat = 0.f; // die Schlaegerei von eben soll nicht in den naechsten Bildern stehen
		for (const calloway::FMission& M : calloway::Missions()) for (const calloway::FStep& S : M.Steps) if (S.Kind == calloway::EStep::Talk && S.Who == "Rocco Krahl" && Lines.empty()) Lines = S.Lines;
		if (Lines.size() < 3) break;
		if (Partner && !bPartnerIsGuard) Partner->Destroy();
		bPartnerIsGuard = false; Partner = SpawnFighter(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-420, -150, 0))); Partner->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.05f, .045f, .04f), false, false, TEXT("Rocco Krahl"));
		Boss->SetActorHiddenInGame(false); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-600, -150, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 0.f));
		bLoose = bCall = bChoosing = false; Chosen = -1; LineIndex = 1; Room = calloway::szene::Raum("kraehennest", "Rocco Krahl"); SetUi(ECallowayUi::Talk); StageScene(true);
		if (const calloway::szene::FRaum* R = calloway::szene::Raum("kraehennest", "Rocco Krahl")) { int32 At = -1; for (int32 I = 0; I < calloway::kLocations; ++I) if (calloway::Locations()[static_cast<size_t>(I)].Id == "theater") At = I; LeaveRoom(); EnterRoom(*R, At); Boss->Stage(true); Partner->Stage(true); FadeAlpha = 0.f; }
		BeginLine(); break;
	case 17: if (Ui == ECallowayUi::Talk) { LineIndex = 3; BeginLine(); } break;
	case 18: if (Ui == ECallowayUi::Talk) { LineIndex = 0; BeginLine(); } break;
	case 19:
	case 20:
	case 21:
	case 22:
		if (Ui == ECallowayUi::Talk)
		{
			static const calloway::szene::FRaum Rooms[] = {{"", "", "Bar", 0}, {"", "", "Salon", 0}, {"", "", "Halle", 0}, {"", "", "Turm", 0}};
			static const char* const Homes[] = {"reiher", "schneiderei", "druckerei", ""}; int32 At = -1; for (int32 I = 0; I < calloway::kLocations; ++I) if (calloway::Locations()[static_cast<size_t>(I)].Id == Homes[PhotoStep - 19]) At = I;
			LeaveRoom(); EnterRoom(Rooms[PhotoStep - 19], At); Boss->Stage(true); Partner->Stage(true); Boss->Act("hut_ab"); FadeAlpha = 0.f;
		}
		break;
	case 23: if (Ui == ECallowayUi::Talk) EndTalk(); if (Ui != ECallowayUi::Play) SetUi(ECallowayUi::Play); Force(24.5, calloway::EWetter::Klar); FadeAlpha = 0.f; break;
	case 24: Force(12.5, calloway::EWetter::Klar); break;
	case 25: Force(17.9, calloway::EWetter::Wolken); break;
	case 26: Force(22.5, calloway::EWetter::Gewitter); break;
	case 27: Force(7.6, calloway::EWetter::Nebel); break;
	case 28: Force(22.5, calloway::EWetter::Klar); break;
	case 29: Force(17.2, calloway::EWetter::Klar); CallCar(); Boss->TeleportTo(Car->GetActorLocation() - Car->GetActorRightVector() * 250.f + FVector(0, 0, 40), Car->GetActorRotation()); EnterOrLeaveCar(); SetWaypoint(ACallowayCity::LocationPoint(7), TEXT("zum Fototermin")); break;
	case 30: if (bDriving) EnterOrLeaveCar(); TogglePhone(); if (Widget.IsValid()) Widget->OpenMap(); break;
	case 31: SetUi(ECallowayUi::Play); ClearWaypoint(); Force(10.5, calloway::EWetter::Klar); break;
	case 32: Force(15.0, calloway::EWetter::Klar); break;
	case 33: Force(16.8, calloway::EWetter::Klar); break;
	case 34: Force(23.0, calloway::EWetter::Klar); break;
	case 35: SetUi(ECallowayUi::Play); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-600, -150, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 0.f)); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(Boss); SetPause(true); break;
	case 36: if (Widget.IsValid()) Widget->OpenKeys(); break;
	case 37:
	{
		// Lucians Wagen faehrt mit Vollgas in einen, der quer steht
		SetPause(false); SetUi(ECallowayUi::Play); Force(15.5, calloway::EWetter::Wolken); const FVector Shop = ACallowayCity::ShopPoint(0);
		for (int32 I = Traffic.Num() - 1; I >= 0; --I) if (!Traffic[I] || FVector::Dist2D(Traffic[I]->GetActorLocation(), Shop) < 6000.0) { if (Traffic[I]) Traffic[I]->Destroy(); Traffic.RemoveAt(I); }
		ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) return; C->Paint(FLinearColor(.09f, .012f, .012f), false, 1); C->SetActorLocationAndRotation(ACallowayCity::Off(Shop, FVector(350, -1050, 75)), ACallowayCity::Facing(Shop, 78.f)); Parked.Add(C);
		Car->Repair(); Car->Halt(); Car->SetActorLocationAndRotation(ACallowayCity::Off(Shop, FVector(-2300, -1080, 75)), ACallowayCity::Facing(Shop, 0.f)); break;
	}
	case 38: Car->Halt(); Force(20.0, calloway::EWetter::Klar); Boss->Stage(true); Boss->TakeSeat(true, true); Boss->Act("hut_ab"); break;
	case 39:
	{
		// Ein Wagen, durch den gerade geschossen wurde: Loecher in der einen Scheibe, die andere ist heraus
		LeaveBench(); Boss->Stage(false); Force(14.5, calloway::EWetter::Klar); const FVector Shop = ACallowayCity::ShopPoint(0); for (ACallowayCar* C : Parked) if (C) C->SetActorHiddenInGame(true);
		ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) return; C->Paint(FLinearColor(.012f, .03f, .07f), false, 1); C->SetActorLocationAndRotation(ACallowayCity::Off(Shop, FVector(200, -1000, 75)), ACallowayCity::Facing(Shop, 25.f)); Parked.Add(C);
		const FVector At = C->GetActorLocation(), Ahead = C->GetActorForwardVector(), Side = C->GetActorRightVector();
		for (int32 I = 0; I < 3; ++I) C->Pierce(At + Ahead * 500.f + Side * (-45.f + 42.f * I) + FVector(0, 0, 95), At + Side * (-30.f + 30.f * I) + FVector(0, 0, 55));
		C->BreakPane(2, -Side); break;
	}
	case 40: Boss->SetActorHiddenInGame(false); Force(20.6, calloway::EWetter::Wolken); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(calloway::FindShop("autohaus")), FVector(-160, -90, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(calloway::FindShop("autohaus")), -90.f)); UpdateSpots(); break;
	case 41: if (Show.Num() > 0) { PlaceShop = ShowShop; PlaceHideout = PlaceEstate = -1; ShowCar(ShowGoods[0]); } break;
	case 42: LeaveCarView(); SetUi(ECallowayUi::Play); Force(21.75, calloway::EWetter::Regen); Boss->SetActorHiddenInGame(true); Boss->TeleportTo(PhotoCrossing(23.f, 9.5f, 1.3f), FRotator::ZeroRotator); break;
	case 44: Boss->SetActorHiddenInGame(false); Force(15.5, calloway::EWetter::Wolken); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(0, -230, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), -90.f)); Boss->AimAt(Boss->GetActorLocation() + Boss->GetActorForwardVector() * 900.f); break;
	case 45: CallCar(); Boss->TeleportTo(Car->GetActorLocation() - Car->GetActorRightVector() * 190.f + FVector(0, 0, 40), Car->GetActorRotation()); EnterOrLeaveCar(false); break;
	case 46: OutOfCar(); if (!bDriving) GetIn(); break;
	case 47: if (!bDriving) GetIn(); Car->BreakPane(2, -Car->GetActorRightVector()); break;
	case 48: OutOfCar(); if (bDriving) OutOfCar(); Force(22.5, calloway::EWetter::Klar); break;
	case 49: Force(13.5, calloway::EWetter::Klar); break;
	case 50:
	{
		// Lucian faehrt selbst ueber die Bruecke zur Skyline hinueber
		Force(20.9, calloway::EWetter::Klar); const FVector At = PhotoBridge(170.f, calloway::bruecke::kFahrspur, .8f), To = PhotoBridge(260.f, calloway::bruecke::kFahrspur, .8f); Car->Repair(); Car->Halt(); Car->SetActorLocationAndRotation(At, (To - At).Rotation());
		if (!bDriving) GetIn(); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, (To - At).Rotation().Yaw, 0)); break;
	}
	case 51:
	{
		OutOfCar(); Force(12.5, calloway::EWetter::Klar); const calloway::wasser::FLeiter& L = calloway::wasser::Leitern()[static_cast<size_t>(calloway::wasser::Naechste({1531.f, 423.f}))]; const FRotator Out(0, L.Blick + 180.f, 0);
		Boss->SetActorLocation(FVector(L.Wasser.X * 100.f, L.Wasser.Y * 100.f, -340.f) + Out.Vector() * 500.f); Boss->SetActorRotation(Out); break;
	}
	case 52: { const FVector B0 = Boss->GetActorLocation(), Way = Boss->GetActorForwardVector(); LeaveWater(); Boss->SetActorHiddenInGame(true); Boss->TeleportTo(ACallowayCity::LocationPoint(0) + FVector(0, 0, 112), FRotator::ZeroRotator); Car->Halt(); Car->SetActorLocationAndRotation(FVector(B0.X, B0.Y, 60) + Way * 900.f, Way.Rotation()); break; }
	case 53: case 54: case 55: case 56: case 57:
		Force(PhotoStep == 54 || PhotoStep == 55 ? 13.5 : 22.3, PhotoStep == 54 ? calloway::EWetter::Wolken : calloway::EWetter::Klar); Boss->SetActorHiddenInGame(true); Boss->TeleportTo(ACallowayCity::Off(PhotoPlace(GPhotoPlaces[PhotoStep - 53]), FVector(-1500, 0, 110)), FRotator::ZeroRotator); break;
	case 58: case 60: case 61: Force(PhotoStep == 60 ? 18.2 : 12.5, calloway::EWetter::Klar); OutOfCar(); Boss->SetActorHiddenInGame(true); Boss->TeleportTo(PhotoStep == 58 ? PhotoLane(0, 5800.f, 4.f, 1.1f) : PhotoStep == 60 ? PhotoLane(PhotoRamp(), 30.f, 0.f, 1.1f) : PhotoLane(PhotoCountry(), 200.f, 0.f, 1.1f), FRotator::ZeroRotator); break;
	case 59:
	{
		// Lucian faehrt nachts selbst ueber den Hafenring
		Force(22.5, calloway::EWetter::Regen); Boss->SetActorHiddenInGame(false); Car->bAfloat = false; const FVector At = PhotoLane(0, 5000.f, calloway::ring::kRechts, .8f), To = PhotoLane(0, 5060.f, calloway::ring::kRechts, .8f); Car->Repair(); Car->Halt(); Car->SetActorLocationAndRotation(At, (To - At).Rotation());
		if (!bDriving) GetIn(); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, (To - At).Rotation().Yaw, 0)); break;
	}
	case 62: case 63: case 64: case 65: case 66: case 67: case 68: case 69:
		Force(21.8, calloway::EWetter::Regen); Boss->SetActorHiddenInGame(true); Boss->TeleportTo(ACallowayCity::Stand(GetWorld(), ACallowayCity::Off(PhotoShop(GPhotoShops[PhotoStep - 62]), FVector(-1500, -120, 0))), FRotator::ZeroRotator); break;
	case 70: case 71: case 72: case 73: case 74: case 75: case 76: case 77:
	{
		const calloway::orte::FHaus& H = PhotoRoom(PhotoStep - 70); Force(21.2, calloway::EWetter::Regen); Boss->SetActorHiddenInGame(true); Boss->TeleportTo(PhotoIn(City, PhotoStep - 70, FVector(H.Kunde.X, H.Kunde.Y, 130)), FRotator::ZeroRotator); break;
	}
	default: break;
	}
}
/** Jedes Bild: Kamera fuer die gestellten Aufnahmen. Die uebrigen zeigen genau das, was der Spieler sieht. */
void ACallowayMode::AimPhoto()
{
	const FVector B = Boss->GetActorLocation(), F = Boss->GetActorForwardVector(), R = Boss->GetActorRightVector();
	switch (PhotoStep)
	{
	case 2: Shot(ACallowayCity::Off(B, FVector(-9000, 0, 5200)), ACallowayCity::Off(B, FVector(9000, 0, 800)), 62.f, Boss, true); break;
	case 3: Shot(B + F * 165.f + R * 60.f + FVector(0, 0, 66), ACallowayCity::Off(B, FVector(0, 0, 58)), 40.f, Boss); break;
	case 4: Shot(Car->GetActorLocation() + Car->GetActorForwardVector() * 640.f - Car->GetActorRightVector() * 430.f + FVector(0, 0, 90), Car->GetActorLocation(), 48.f, Car); break;
	case 6: Shot(B - F * 19.f - R * 111.f + FVector(0, 0, 80), B - F * 8.f + R * 2.f + FVector(0, 0, 58), 52.f, Boss); break;
	case 8: Shot(ACallowayCity::Off(B, FVector(-520, -420, 120)), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(150, 40, 130)), 60.f, Boss); break;
	case 10: Shot(ACallowayCity::Off(ACallowayCity::ShopPoint(2), FVector(-190, -560, 150)), ACallowayCity::Off(ACallowayCity::ShopPoint(2), FVector(20, 200, 165)), 62.f, nullptr, true); break;
	case 11: Shot(PhotoSee(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(0, -420, 110)), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-900, -300, 60))), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(900, -260, 70)), 58.f, nullptr); break;
	case 12: Shot(PhotoSee(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(0, -230, 150)), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(900, -190, 165))), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-700, -30, 90)), 50.f, nullptr); break;
	case 13: if (PhotoClock > 2.72f) Strike(); Shot(B + F * 45.f - R * 270.f + FVector(0, 0, 45), B + F * 45.f + FVector(0, 0, 30), 52.f, Boss); break;
	case 14: Shot(PhotoSee(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-200, -500, 150)), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-1500, -620, 190))), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(0, -1050, 60)), 84.f, nullptr, true); break;
	case 15: Shot(PhotoSee(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-300, -700, 160)), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-2300, -1050, 190))), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(900, 300, 900)), 78.f, nullptr, true); break;
	case 16:
	case 17:
	case 18:
		// Der Satz soll waehrend des Bildes laufen. Hat Unreal zwischendurch auf Shader gewartet, beginnt er neu.
		if (Ui != ECallowayUi::Talk) break;
		if (LineTime > PhotoClock + 1.f) { BeginLine(); LineTime = PhotoClock; }
		LineLength = FMath::Max(LineLength, 12.f); if (PhotoStep == 18) Cut = calloway::szene::Gross;
		break;
	case 19:
	case 20:
	case 21:
	case 22: Cut = calloway::szene::Totale; LineTime = PhotoClock; LineLength = 12.f; break;
	case 23: Shot(PhotoStreet("casino", -26.f, 1.f, 1.7f), PhotoStreet("casino", 90.f, 3.f, 19.f), 74.f, nullptr, true); break;
	case 24: Shot(PhotoStreet("juwelier", -26.f, 1.f, 1.7f), PhotoStreet("juwelier", 90.f, -4.f, 15.f), 74.f, nullptr, true); break;
	case 25: Shot(PhotoStreet("theater", 26.f, 1.f, 1.7f), PhotoStreet("theater", -90.f, 3.f, 15.f), 74.f, nullptr, true); break;
	case 26: if (PhotoClock > 3.95f && FlashAt < static_cast<float>(GetWorld()->GetTimeSeconds()) - 1.f) FlashAt = static_cast<float>(GetWorld()->GetTimeSeconds()); Shot(PhotoStreet("casino", -26.f, 1.f, 1.7f), PhotoStreet("casino", 90.f, 3.f, 19.f), 74.f, nullptr, true); break;
	case 27: Shot(PhotoStreet("hafen", -30.f, 0.f, 1.7f), PhotoStreet("hafen", 120.f, 0.f, 9.f), 74.f, nullptr, true); break;
	case 28: Shot(PhotoView(), FVector(20000, 0, 7000), 80.f, nullptr, true); break;
	case 31: Shot(FVector(-42000, 52000, 15000), FVector(20000, -30000, -2000), 70.f, nullptr, true); break;
	case 32: Shot(PhotoPark(.1f, 2.3f), PhotoPark(.3f, 3.6f), 74.f, nullptr, true); break;
	case 33: Shot(PhotoBeach(0, 3.2f), PhotoBeach(3, 1.6f), 74.f, nullptr, true); break;
	case 34: Shot(FVector(-90000, 190000, 60000), FVector(0, 0, 0), 70.f, nullptr, true); break;
	case 37: Car->Drive(PhotoClock < 3.4f ? 1.f : 0.f, 0.f, PhotoClock > 3.4f); Shot(PhotoSee(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(200, -1000, 150)), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-420, -420, 210))), ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(260, -1040, 60)), 62.f, nullptr, true); break;
	case 38: FrameBench(GetWorld()->GetDeltaSeconds()); break;
	case 39: if (Parked.Num() > 0 && Parked.Last()) { const ACallowayCar* C = Parked.Last(); Shot(C->GetActorLocation() + C->GetActorForwardVector() * 430.f - C->GetActorRightVector() * 300.f + FVector(0, 0, 105), C->GetActorLocation() + FVector(0, 0, 35), 46.f, C, true); } break;
	case 40: { const FVector P = ACallowayCity::ShopPoint(calloway::FindShop("autohaus")); Shot(ACallowayCity::Off(P, FVector(-1500, -1650, 210)), ACallowayCity::Off(P, FVector(150, -350, 110)), 70.f, nullptr, true); break; }
	case 42: case 43: Shot(PhotoSee(PhotoCrossing(1.f, 1.8f, 2.6f), PhotoCrossing(19.f, 1.2f, 2.9f)), PhotoCrossing(-10.f, 3.3f, 3.5f), 62.f, nullptr, true); break;
	case 44: if (PhotoClock > 1.4f && PhotoClock - GetWorld()->GetDeltaSeconds() <= 1.4f) Boss->PlayReload(2.f); Shot(B + F * 210.f + R * 95.f + FVector(0, 0, 42), B + F * 12.f + FVector(0, 0, 32), 44.f, Boss); break;
	case 45: case 46: case 47:
	{
		const FVector C = Car->GetActorLocation(), Ahead = Car->GetActorForwardVector(), Side = Car->GetActorRightVector();
		if (PhotoStep == 45) Shot(C + Ahead * 330.f - Side * 420.f + FVector(0, 0, 95), C - Side * 80.f + FVector(0, 0, 15), 50.f, Car, true);
		else if (PhotoStep == 46) Shot(C + Ahead * 150.f - Side * 250.f + FVector(0, 0, 50), C - Side * 30.f + FVector(0, 0, 32), 36.f, Car, true);
		else { Boss->AimFromCar(C + Ahead * 900.f - Side * 1500.f, true); Shot(C + Ahead * 260.f - Side * 400.f + FVector(0, 0, 60), C - Side * 60.f + FVector(0, 0, 28), 40.f, Car, true); }
		break;
	}
	case 48: Shot(PhotoBridge(60.f, 20.f, 9.f), PhotoBridge(520.f, 0.f, 12.f), 64.f, nullptr, true); break;
	case 49: Shot(PhotoBridge(60.f, 190.f, 62.f), PhotoBridge(520.f, -20.f, 10.f), 70.f, nullptr, true); break;
	case 50: if (APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PhotoClock < .2f) PC->SetViewTarget(View()); Car->Drive(Car->Speed < 1300.f ? .7f : 0.f, 0.f, false); break;
	case 51: if (bSwims) { Swim(F, true, GetWorld()->GetDeltaSeconds()); Boss->AddMovementInput(F); } Shot(B + F * 330.f + R * 260.f + FVector(0, 0, 130), B + FVector(0, 0, 10), 56.f, Boss, true); break;
	case 52: { const FVector C = Car->GetActorLocation(), Ahead = Car->GetActorForwardVector().GetSafeNormal2D(); Shot(FVector(C.X, C.Y, -120) - Ahead * 620.f + Car->GetActorRightVector().GetSafeNormal2D() * 480.f, FVector(C.X, C.Y, -330), 58.f, Car, true); break; }
	case 53: case 54: case 55: case 56: case 57: { const FVector P = PhotoPlace(GPhotoPlaces[PhotoStep - 53]); Shot(PhotoSee(ACallowayCity::Off(P, FVector(0, -420, 260)), ACallowayCity::Off(P, FVector(1500, -3700, 300))), ACallowayCity::Off(P, FVector(-100, 900, 1100)), 84.f, nullptr, true); break; }
	case 58: Shot(PhotoLane(0, 5700.f, 16.f, 12.f), PhotoLane(0, 5960.f, 0.f, 0.f), 68.f, nullptr, true); break;
	case 59: if (APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PhotoClock < .2f) PC->SetViewTarget(View()); Car->Drive(Car->Speed < 2200.f ? .8f : 0.f, 0.f, false); break;
	case 60: { const int32 L = PhotoRamp(); const float Long = calloway::ring::Bahnen()[static_cast<size_t>(L)].Lang(); Shot(PhotoLane(L, Long * .9f, 9.f, 5.f), PhotoLane(L, Long * .3f, 0.f, 0.f), 66.f, nullptr, true); break; }
	case 61: { const int32 L = PhotoCountry(); Shot(PhotoLane(L, 160.f, 7.f, 5.f), PhotoLane(L, 260.f, 0.f, 0.f), 66.f, nullptr, true); break; }
	case 62: case 63: case 64: case 65: case 66: case 67: case 68: case 69: { const FVector P = PhotoShop(GPhotoShops[PhotoStep - 62]); Shot(PhotoSee(ACallowayCity::Off(P, FVector(0, -230, 200)), ACallowayCity::Off(P, FVector(620, -1150, 190))), ACallowayCity::Off(P, FVector(-60, 300, 330)), 72.f, nullptr, true); break; }
	case 70: case 71: case 72: case 73: case 74: case 75: case 76: case 77: { const calloway::orte::FHaus& H = PhotoRoom(PhotoStep - 70); Shot(PhotoSee(PhotoIn(City, PhotoStep - 70, FVector(H.Kunde.X, H.Kunde.Y - 60.f, 190)), PhotoIn(City, PhotoStep - 70, FVector(H.Wirt.X > 0.f ? -90 : 90, 90, 195))), PhotoIn(City, PhotoStep - 70, FVector(H.Wirt.X, H.Wirt.Y, 140)), 80.f, nullptr, true); break; }
	default: break;
	}
}
bool ACallowayMode::MeasurePhotos(float DeltaSeconds)
{
	// Eine Szene in der Innenstadt, und je zwei Sekunden faellt etwas anderes weg. So steht im Bericht, was wirklich bremst.
	struct FTry { const TCHAR* Name; const TCHAR* Off; const TCHAR* On; };
	static const FTry Tries[] = {{TEXT("alles an"), TEXT("r.DynamicRes.OperationMode 0"), TEXT("")}, {TEXT("ohne Nanite"), TEXT("r.Nanite 0"), TEXT("r.Nanite 1")}, {TEXT("ohne Schatten"), TEXT("ShowFlag.DynamicShadows 0"), TEXT("ShowFlag.DynamicShadows 1")},
		{TEXT("ohne Lumen-Licht"), TEXT("ShowFlag.LumenGlobalIllumination 0"), TEXT("ShowFlag.LumenGlobalIllumination 1")}, {TEXT("ohne Lumen-Spiegelung"), TEXT("ShowFlag.LumenReflections 0"), TEXT("ShowFlag.LumenReflections 1")}, {TEXT("ohne Nebel"), TEXT("ShowFlag.Fog 0"), TEXT("ShowFlag.Fog 1")},
		{TEXT("ohne Lampen"), TEXT("ShowFlag.PointLights 0"), TEXT("ShowFlag.PointLights 1")}, {TEXT("ohne Stadtteile"), TEXT("ShowFlag.InstancedStaticMeshes 0"), TEXT("ShowFlag.InstancedStaticMeshes 1")}, {TEXT("ohne einzelne Modelle"), TEXT("ShowFlag.StaticMeshes 0"), TEXT("ShowFlag.StaticMeshes 1")},
		{TEXT("ohne Figuren"), TEXT("ShowFlag.SkeletalMeshes 0"), TEXT("ShowFlag.SkeletalMeshes 1")}, {TEXT("nichts gezeichnet"), TEXT("ShowFlag.Rendering 0"), TEXT("ShowFlag.Rendering 1")}, {TEXT("alles an, noch einmal"), TEXT(""), TEXT("")}, {TEXT("halbe Aufloesung"), TEXT("r.ScreenPercentage 50"), TEXT("r.ScreenPercentage 100")}};
	constexpr int32 Many = static_cast<int32>(sizeof(Tries) / sizeof(Tries[0])); if (MeasureStep >= Many) return true;
	const auto Say1 = [this](const TCHAR* Line) { if (*Line) UKismetSystemLibrary::ExecuteConsoleCommand(this, Line); };
	if (MeasureStep < 0)
	{
		if (PhotoClock <= 0.f) { Force(21.75, calloway::EWetter::Regen); OutOfCar(); SetUi(ECallowayUi::Play); Boss->SetActorHiddenInGame(false); Boss->TeleportTo(ACallowayCity::Off(ACallowayCity::ShopPoint(0), FVector(-600, -230, 110)), ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 0.f)); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-6, ACallowayCity::Facing(ACallowayCity::ShopPoint(0), 0.f).Yaw, 0)); PC->SetViewTarget(View()); } }
		PhotoClock += DeltaSeconds; if (PhotoClock < 10.f) return false; // die Strasse fuellt sich erst
		PhotoReport += TEXT("\nWas in der Innenstadt bremst:\n"); MeasureStep = 0; PhotoClock = PhotoSeconds = 0.f; PhotoFrames = 0; Say1(Tries[0].Off); return false;
	}
	PhotoClock += DeltaSeconds; if (PhotoClock > 1.1f) { PhotoSeconds += DeltaSeconds; ++PhotoFrames; }
	if (PhotoClock < 2.6f) return false;
	PhotoReport += FString::Printf(TEXT("%s: %d Bilder pro Sekunde (%d Wagen, %d Leute)\n"), Tries[MeasureStep].Name, FMath::RoundToInt32(PhotoFrames / FMath::Max(PhotoSeconds, .001f)), Traffic.Num(), Walkers.Num());
	Say1(Tries[MeasureStep].On); PhotoClock = PhotoSeconds = 0.f; PhotoFrames = 0; if (++MeasureStep < Many) Say1(Tries[MeasureStep].Off); return MeasureStep >= Many;
}
void ACallowayMode::WarmUp(float DeltaSeconds)
{
	// Erst wenn fuenf Sekunden lang nichts mehr dazukam, ist wirklich alles fertig
	const float Step = FMath::Min(DeltaSeconds, .1f); PhotoWait += Step; PhotoClock = CallowayStillCompiling() ? 0.f : PhotoClock + Step; if (PhotoWait > 12.f && PhotoClock > 5.f) { bWarm = false; Quit(); }
}
void ACallowayMode::TakePhotos(float DeltaSeconds)
{
	if (!Boss || PhotoStep > GPhotoCount) return;
	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()) / TEXT("Fotos");
	if (PhotoStep == GPhotoCount)
	{
		if (!MeasurePhotos(DeltaSeconds)) return;
		// Das letzte Bild braucht noch einen Moment, bis es geschrieben ist
		PhotoClock += DeltaSeconds; if (PhotoClock < 3.f) return;
		FFileHelper::SaveStringToFile(PhotoReport, *(Folder / TEXT("bericht.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		++PhotoStep; Quit(); return;
	}
	if (!bPhotoReady) { bPhotoReady = true; PhotoClock = PhotoSeconds = PhotoWait = 0.f; PhotoFrames = 0; PreparePhoto(); }
	AimPhoto();
	// Solange Unreal noch Shader baut, waeren Flaechen grau: warten, hoechstens 15 Minuten.
	if (CallowayStillCompiling() && PhotoWait < 900.f) { PhotoWait += DeltaSeconds; PhotoClock = FMath::Min(PhotoClock, 1.f); return; }
	const FCallowayPhoto& P = GPhotos[PhotoStep]; PhotoClock += DeltaSeconds;
	if (PhotoClock > P.Seconds * .5f) { PhotoSeconds += DeltaSeconds; ++PhotoFrames; }
	if (PhotoClock < P.Seconds) return;
	FScreenshotRequest::RequestScreenshot(Folder / P.Name + TEXT(".png"), P.bUi, false);
	PhotoReport = PhotoReport + FString::Printf(TEXT("%s: %d Bilder pro Sekunde, %d s auf Shader gewartet\n"), P.Name, FMath::RoundToInt32(PhotoFrames / FMath::Max(PhotoSeconds, .001f)), FMath::RoundToInt32(PhotoWait));
	++PhotoStep; bPhotoReady = false; PhotoClock = 0.f;
}
