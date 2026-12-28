#include "CallowayCity.h"
#include "CallowayTakt.h"
#include "CallowayCar.h"
#include "CallowayHaeuser.h"
#include "CallowayInstance.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayBringen.h"
#include "Core/CallowayBruecke.h"
#include "Core/CallowayFluss.h"
#include "Core/CallowayGlas.h"
#include "Core/CallowayLaden.h"
#include "Core/CallowayLage.h"
#include "Core/CallowayLand.h"
#include "Core/CallowayNetz.h"
#include "Core/CallowayOrte.h"
#include "Core/CallowayRing.h"
#include "Core/CallowayWeiser.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace
{
	struct FSignCell { const char* Text; float U0, V0, U1, V1, Aspect; };
	const FSignCell SignCells[] = {
#include "SchilderData.inl"
#include "Engine/StaticMesh.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "Engine/Scene.h"
	};
	// Reihenfolge wie NAMEN in Tools/auslagen_bauen.py
	enum EDisplay { Essen, Kiosk, Apotheke, Herren, Schuhe, Hut, Barbier, Blumen, Pfand, Auto, Bar, Halle, Baeckerei, Radio, Buecher, Schmuck, Tor };
	int32 DisplayOf(calloway::EShop Kind)
	{
		static const EDisplay Of[] = {Schuhe, Herren, Hut, Barbier, Pfand, Auto, Essen, Kiosk, Apotheke, Blumen};
		return Of[static_cast<int32>(Kind)];
	}
	int32 DisplayOf(const std::string& Place)
	{
		struct FOf { const char* Id; EDisplay Show; };
		static const FOf Of[] = {{"reiher", Bar}, {"apotheke", Apotheke}, {"uhrmacher", Schmuck}, {"kiosk", Kiosk}, {"schneiderei", Herren}, {"tonstudio", Radio}, {"club", Bar}, {"casino", Bar}, {"pfandhaus", Pfand}, {"spielhalle", Bar}, {"gewuerz", Essen}, {"teekontor", Essen},
			{"kaffee", Baeckerei}, {"juwelier", Schmuck}, {"konditorei", Baeckerei}, {"weinkeller", Essen}, {"verlag", Buecher}, {"druckerei", Buecher}, {"werkstatt", Auto}, {"tankstelle", Auto}, {"garage", Auto}, {"fischmarkt", Essen}, {"hafen", Tor}, {"werft", Tor}, {"leuchtturm", Tor},
			{"kuehlhaus", Tor}, {"depot", Tor}, {"bootsverleih", Tor}, {"schleuse", Tor}, {"lagerhaus", Tor}, {"brueckenhaus", Tor}, {"stahlwerk", Tor}, {"schrottplatz", Tor}, {"kraftwerk", Tor}, {"kapelle", Tor}, {"friedhof", Tor}, {"sternwarte", Tor}, {"gestuet", Tor}, {"zirkus", Tor}, {"zollamt", Tor}};
		for (const FOf& O : Of) if (Place == O.Id) return O.Show;
		return Halle;
	}
	/** Reihenfolge wie EKit. Cull: ab dieser Entfernung (cm) nicht mehr gezeichnet. Halb: Grundriss des Hindernisses (halbe Laenge, halbe Breite), 0 = keins. */
	struct FKit { const TCHAR* Model; float Cull; bool bShadow; float HalfX, HalfY, High; };
	const FKit Kits[] = {{TEXT("SM_Fenster"), 19000, false, 0, 0, 0}, {TEXT("SM_Eingang"), 24000, true, 0, 0, 0}, {TEXT("SM_Feuertreppe"), 26000, true, 0, 0, 0}, {TEXT("SM_Lisene"), 40000, false, 0, 0, 0}, {TEXT("SM_Markise"), 24000, true, 0, 0, 0}, {TEXT("SM_Bank"), 9000, true, 30, 85, 90},
		{TEXT("SM_Hydrant"), 8000, true, 16, 16, 72}, {TEXT("SM_Tonne"), 8000, true, 30, 30, 90}, {TEXT("SM_Briefkasten"), 9000, true, 22, 26, 130}, {TEXT("SM_Zeitung"), 12000, true, 42, 110, 240}, {TEXT("SM_Vitrine"), 22000, true, 15, 68, 255}, {TEXT("SM_Kisten"), 9000, true, 32, 60, 100},
		{TEXT("SM_Haltestelle"), 20000, true, 59, 190, 245}, {TEXT("SM_Litfass"), 16000, true, 58, 58, 340}, {TEXT("SM_Fahrrad"), 7000, true, 88, 50, 100}, {TEXT("SM_Automat"), 8000, true, 15, 18, 200}, {TEXT("SM_Ampel"), 26000, true, 14, 14, 600}, {TEXT("SM_Gully"), 5000, false, 0, 0, 0},
		{TEXT("SM_Limousine"), 22000, true, 255, 92, 147}, {TEXT("SM_Coupe"), 22000, true, 241, 92, 139}, {TEXT("SM_Lieferwagen"), 22000, true, 204, 90, 147}, {TEXT("SM_Staatskarosse"), 22000, true, 216, 91, 129}, {TEXT("SM_Rad"), 15000, false, 0, 0, 0},
		{TEXT("SM_Limousine_Tuer"), 22000, false, 0, 0, 0}, {TEXT("SM_Coupe_Tuer"), 22000, false, 0, 0, 0}, {TEXT("SM_Lieferwagen_Tuer"), 22000, false, 0, 0, 0}, {TEXT("SM_Staatskarosse_Tuer"), 22000, false, 0, 0, 0},
		{TEXT("SM_Limousine_Tuer2"), 22000, false, 0, 0, 0}, {TEXT("SM_Coupe_Tuer2"), 22000, false, 0, 0, 0}, {TEXT("SM_Lieferwagen_Tuer2"), 22000, false, 0, 0, 0}, {TEXT("SM_Staatskarosse_Tuer2"), 22000, false, 0, 0, 0},
		{TEXT("SM_Rad_Coupe"), 15000, false, 0, 0, 0}, {TEXT("SM_Rad_Lieferwagen"), 15000, false, 0, 0, 0}, {TEXT("SM_Rad_Staatskarosse"), 15000, false, 0, 0, 0}};
	/** Parkwagen: Form wie im Spielkern, Lack. Achsen und Tuerangel stehen in Core/WagenData.inl. Beide Vordertueren sind eigene Modelle. */
	struct FParkCar { int32 Form; const char* Name; FLinearColor Color; };
	const FParkCar ParkCars[] = {{0, "SM_Limousine", FLinearColor(.010f, .012f, .016f)}, {1, "SM_Coupe", FLinearColor(.20f, .21f, .22f)}, {3, "SM_Lieferwagen", FLinearColor(.48f, .48f, .46f)}, {4, "SM_Staatskarosse", FLinearColor(.012f, .032f, .075f)}};
	constexpr float Storey = 350.f;
	// Orte auf dem geraden Plan, in Zentimetern
	FVector FromCore(const calloway::FPoint& P) { return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
	FVector PlanCell(int32 X, int32 Y) { return FromCore(calloway::Feldmitte(X, Y)); }
	calloway::FPoint ToCore(const FVector& P) { return {static_cast<float>(P.X / 100.0), static_cast<float>(P.Y / 100.0)}; }
	/** Breite einer Ladenfront. Lange Haeuser haben zwei davon. */
}

ACallowayCity::ACallowayCity()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Mond"));
	Moon->SetupAttachment(RootComponent); Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetRelativeRotation(FRotator(-38.f, 55.f, 0.f));
	// Kaltes Mondlicht als Gegenspieler zu den warmen Laternen, dazu ein schwacher Schein von der anderen Seite, damit Schatten nicht zulaufen.
	Moon->Intensity = 1.1f; Moon->LightColor = FColor(118, 156, 255);
	Moon->ForwardShadingPriority = 1; // sonst schreibt Unreal eine Warnung quer ins Bild, weil es zwei Richtungslichter gibt
	Skyglow = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Himmelsschein"));
	Skyglow->SetupAttachment(RootComponent); Skyglow->SetMobility(EComponentMobility::Movable);
	Skyglow->SetRelativeRotation(FRotator(-55.f, -130.f, 0.f));
	Skyglow->Intensity = .22f; Skyglow->LightColor = FColor(90, 130, 235); Skyglow->CastShadows = false;
	// Am Tag kommt das Himmelslicht von zwei Seiten, sonst waeren die Haeuser im Schatten schwarz
	Fill = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Gegenschein"));
	Fill->SetupAttachment(RootComponent); Fill->SetMobility(EComponentMobility::Movable); Fill->Intensity = 0.f; Fill->CastShadows = false; Fill->SetVisibility(false);
	Sky = CreateDefaultSubobject<USkyLightComponent>(TEXT("Himmel"));
	Sky->SetupAttachment(RootComponent); Sky->SetMobility(EComponentMobility::Movable); Sky->Intensity = 1.2f;
	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Nebel"));
	Fog->SetupAttachment(RootComponent);
	Look = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Look"));
	Look->SetupAttachment(RootComponent); Look->bUnbound = true;
	FPostProcessSettings& P = Look->Settings;
	P.bOverride_AutoExposureMinBrightness = true; P.AutoExposureMinBrightness = -1.f;
	P.bOverride_AutoExposureMaxBrightness = true; P.AutoExposureMaxBrightness = 2.f;
	P.bOverride_AutoExposureBias = true; P.AutoExposureBias = -.6f;
	P.bOverride_BloomIntensity = true; P.BloomIntensity = .7f;
	P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .45f;
	P.bOverride_FilmGrainIntensity = true; P.FilmGrainIntensity = .12f;
	P.bOverride_SceneFringeIntensity = true; P.SceneFringeIntensity = .25f;
	P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1.08f, 1.08f, 1.08f, 1.f);
	P.bOverride_ColorSaturation = true; P.ColorSaturation = FVector4(1.1f, 1.1f, 1.1f, 1.f);
	P.bOverride_ColorGainShadows = true; P.ColorGainShadows = FVector4(.82f, .95f, 1.25f, 1.f);
	P.bOverride_ColorGainHighlights = true; P.ColorGainHighlights = FVector4(1.02f, 1.f, .98f, 1.f);
}

bool ACallowayCity::Cobbled(int32 Street)
{
	using calloway::netz::EKlasse; const calloway::netz::FStrasse& G = calloway::netz::Strassen()[static_cast<size_t>(Street)]; if (G.Klasse == EKlasse::Gasse || G.Klasse == EKlasse::Treppe || G.Klasse == EKlasse::Kai) return true;
	if (G.Klasse != EKlasse::Neben) return false;
	const calloway::FPoint M = calloway::netz::Bei(G, G.Lang() * .5f).P; const int32 D = calloway::netz::Bezirk(M); if (D < 0) return false; const std::string& Id = calloway::Districts()[static_cast<size_t>(D)].Id; return Id == "altstadt" || Id == "speicher" || Id == "kanal" || Id == "theater" || Id == "galerie";
}
/** Unsichtbarer Kasten an einem Modell: Mitte, Breite, Tiefe, Hoehe in Metern, Drehung in Grad. */
struct FCallowayKlotz { float X, Y, W, D, High, Yaw; };
float ACallowayCity::Paved(const FVector& World) { return calloway::netz::AufBelag(ToCore(World)) ? calloway::netz::kBordstein * 100.f : 0.f; }
FVector ACallowayCity::ToWorld(const FVector& Plan) { const calloway::FLage L = calloway::Lage(ToCore(Plan)); return calloway::Fern(ToCore(Plan)) ? FVector(L.Ort.X * 100.0, L.Ort.Y * 100.0, Plan.Z) : Plan; }
FVector ACallowayCity::ToPlan(const FVector& World) { const calloway::FPoint P = calloway::Plan(ToCore(World)); return calloway::Fern(P) ? FVector(P.X * 100.0, P.Y * 100.0, World.Z) : World; }
float ACallowayCity::Twist(const FVector& Plan)
{
	const calloway::FPoint P = ToCore(Plan); if (calloway::Fern(P)) return calloway::Lage(P).Dreh;
	const calloway::netz::FNah N = calloway::netz::Nah(P, 40.f); if (N.Strasse < 0) return 0.f; const calloway::FPoint V = calloway::netz::Bei(calloway::netz::Strassen()[static_cast<size_t>(N.Strasse)], N.S).V; return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X));
}
float ACallowayCity::Stretch(const FVector& World) { return calloway::Lage(calloway::Plan(ToCore(World))).Mass; }
FRotator ACallowayCity::Facing(const FVector& World, float Yaw) { return FRotator(0, Yaw + Twist(ToPlan(World)), 0); }
FVector ACallowayCity::Off(const FVector& World, const FVector& Offset) { return World + Facing(World, 0.f).RotateVector(Offset); }
FVector ACallowayCity::Clearing(const FVector& World) { const calloway::FPoint P = calloway::netz::Freistelle(ToCore(World)); return FVector(P.X * 100.0, P.Y * 100.0, World.Z); }
FTransform ACallowayCity::Bent(const FTransform& Plan, bool bScale)
{
	const FVector At = Plan.GetLocation(); const calloway::FLage L = calloway::Lage(ToCore(At)); FVector Scale = Plan.GetScale3D(); if (bScale) { Scale.X *= L.Mass; Scale.Y *= L.Mass; }
	return FTransform(FRotator(0, L.Dreh, 0).Quaternion() * Plan.GetRotation(), FVector(L.Ort.X * 100.0, L.Ort.Y * 100.0, At.Z), Scale);
}
FVector ACallowayCity::CellCenter(int32 X, int32 Y) { return ToWorld(PlanCell(X, Y)); }
FVector ACallowayCity::HouseDoor(int32 L) { return ToWorld(FromCore(calloway::Haustuer(L))); }
FVector ACallowayCity::StepPoint(int32 L, calloway::EStep Kind) { return ToWorld(FromCore(calloway::Treffpunkt(L, Kind))); }
FVector ACallowayCity::LocationPoint(int32 L) { return ToWorld(FromCore(calloway::Doorstep(L))); }
FVector ACallowayCity::PagePoint(int32 I) { const calloway::FPage P = calloway::Page(I); return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
TMap<int32, FVector> ACallowayCity::OwnDoors;
FVector ACallowayCity::ShopPoint(int32 I) { if (const FVector* D = OwnDoors.Find(I)) return *D; return ToWorld(FromCore(calloway::ShopDoor(I))); }
FVector ACallowayCity::EstatePoint(int32 I) { if (const FVector* D = OwnDoors.Find(1000 + I)) return *D; return ToWorld(FromCore(calloway::EstateDoor(I))); }
FVector ACallowayCity::HideoutPoint(int32 I) { if (const FVector* D = OwnDoors.Find(2000 + I)) return *D; return ToWorld(FromCore(calloway::HideoutDoor(I))); }
FVector ACallowayCity::BehindView(const UWorld* In, const FVector& Near)
{
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(In, 0); if (!Cam) return Stand(In, Near);
	const FVector Eye = Cam->GetCameraLocation(); FCollisionQueryParams Q;
	for (const float Far : {520.f, 800.f, 340.f}) for (const float Turn : {0.f, 38.f, -38.f, 62.f, -62.f})
	{
		FVector P = Eye - FRotator(0, Cam->GetCameraRotation().Yaw + Turn, 0).Vector() * Far; P.Z = Near.Z; if (FVector::Dist2D(P, Near) > 2000.) continue;
		FHitResult Hit; if (!In->LineTraceSingleByObjectType(Hit, Near + FVector(0, 0, 60), P + FVector(0, 0, 60), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) return Stand(In, P);
	}
	return Stand(In, Near);
}
FTransform ACallowayCity::Parking(const FVector& Near)
{
	// Auf der Bruecke: rechts am Bordstein, auf der Seite, auf der man gerade ist
	if (float High; calloway::bruecke::Boden(ToCore(Near), High) && Near.Z > High * 100.f - 150.f)
	{
		namespace Br = calloway::bruecke; float S, Q; Br::Auf(ToCore(Near), S, Q); const float Way = Q >= 0.f ? 1.f : -1.f; S = FMath::Clamp(S, 30.f, Br::kKopf - 14.f); const calloway::FPoint At = Br::Punkt(S, Way * (Br::kFahrbahn - 1.3f));
		return FTransform(FRotator(0, Br::Achse().Dreh + (Way > 0.f ? 0.f : 180.f), 0), FVector(At.X * 100.0, At.Y * 100.0, Br::Hoehe(S) * 100.0));
	}
	const calloway::FPoint At = calloway::Lage(ToCore(Near)).Ort; const calloway::netz::FNah N = calloway::netz::Nah(At, 6000.f, true); if (N.Strasse < 0) return FTransform(FRotator::ZeroRotator, Near);
	// Draussen auf dem Land oder auf der Autobahn: am rechten Rand der Bahn
	if (calloway::ring::FAuf A; N.Weit > 45.f && calloway::ring::Naechste(At, static_cast<float>(Near.Z) * .01f, 60.f, A))
	{
		const calloway::ring::FBahn& B = calloway::ring::Bahnen()[static_cast<size_t>(A.Bahn)]; const calloway::ring::FSchnitt X = calloway::ring::Schnitt(B, A.S); const float Way = A.Q >= 0.f ? 1.f : -1.f; const calloway::FPoint P = calloway::ring::Quer(X, Way > 0.f ? X.Re - 1.3f : 1.3f - X.L);
		return FTransform(FRotator(0, calloway::ring::Dreh(X) + (Way > 0.f ? 0.f : 180.f), 0), FVector(P.X * 100.0, P.Y * 100.0, X.Z * 100.0));
	}
	// Rechts parken und nie mitten auf einer Kreuzung
	const calloway::bringen::FPlatz P = calloway::bringen::Platz(At); return FTransform(FVector(P.Vorn.X, P.Vorn.Y, 0).Rotation(), FVector(P.Ort.X * 100.0, P.Ort.Y * 100.0, 0.0)); // zwischen Baenken und Tonnen, nie auf ihnen
}
void ACallowayCity::ShowRoute(const TArray<FVector>& Points)
{
	if (!Navi) return;
	// Pfeile auf der Fahrbahn: je zwei schmale Schenkel. Die Richtung steckt in Points: immer Ort, dann ein Punkt knapp davor.
	for (int32 I = 0; I < NaviSize; ++I)
	{
		FTransform T(FRotator::ZeroRotator, FVector(0, 0, -5000), FVector(.01f)); const int32 K = I / 2 * 2; const float Side = I % 2 ? 1.f : -1.f;
		if (K + 1 < Points.Num())
		{
			const FQuat Along = (Points[K + 1] - Points[K]).Rotation().Quaternion(); constexpr float Long = 95.f, Bend = 40.f;
			const FQuat Leg = Along * FRotator(0, Side * Bend * -1.f, 0).Quaternion(); T = FTransform(Leg, Points[K] + FVector(0, 0, 3) - Leg.RotateVector(FVector(Long * .5f, 0, 0)), FVector(Long * .01f, .15f, .02f));
		}
		Navi->UpdateInstanceTransform(I, T, true, I + 1 == NaviSize, true);
	}
}

UInstancedStaticMeshComponent* ACallowayCity::Batch(const TCHAR* Shape, const TCHAR* Material, bool bCollision, bool bShadow)
{
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(RootComponent);
	UMaterialInterface* Skin = UCallowayInstance::Material(Material); // derselbe Wuerfel mit Nanite (calloway_einrichten.py). Glas kann Nanite nicht, dort bleibt der alte
	UStaticMesh* Fine = Skin && Skin->GetBlendMode() == BLEND_Opaque && FCString::Strcmp(Shape, TEXT("Cube")) == 0 ? UCallowayInstance::Model(TEXT("SM_Wuerfel")) : nullptr;
	C->SetStaticMesh(Fine ? Fine : UCallowayInstance::Shape(Shape));
	C->SetMaterial(0, Skin);
	C->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	C->SetCastShadow(bShadow);
	C->RegisterComponent();
	return C;
}
void ACallowayCity::Box(UInstancedStaticMeshComponent* To, const FVector& Center, const FVector& Size)
{
	To->AddInstance(Bent(FTransform(FRotator::ZeroRotator, Center, Size / 100.f), true));
}
void ACallowayCity::Lamp(const FVector& At, const FLinearColor& Color, float Candela, float Radius) { Spots.Add({ToWorld(At), Color, Candela, Radius}); }
void ACallowayCity::UpdateLights(const FVector& Eye)
{
	TArray<TPair<float, int32>> Near; Near.Reserve(512); float Reach = 16000.f;
	for (int32 I = 0; I < Spots.Num(); ++I) { const float D = FVector::Dist(Spots[I].At, Eye); if (D < Reach) Near.Emplace(D, I); }
	Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	if (Near.Num() > PoolSize) { Reach = Near[PoolSize].Key; Near.SetNum(PoolSize); }
	// Wer schon leuchtet, behaelt sein Licht. Am Rand wird sanft ein- und ausgeblendet.
	TMap<int32, float> Want; for (const TPair<float, int32>& N : Near) Want.Add(N.Value, FMath::Clamp((Reach - N.Key) / (Reach * .25f), 0.f, 1.f));
	const float Glow = FMath::Max(Lamps, .03f); TArray<int32> Free;
	for (int32 I = 0; I < Pool.Num(); ++I)
	{
		if (const float* F = Want.Find(Lit[I])) { Pool[I]->SetIntensity(Spots[Lit[I]].Candela * *F * Glow); Want.Remove(Lit[I]); }
		else { Lit[I] = -1; Free.Add(I); }
	}
	for (const TPair<int32, float>& W : Want)
	{
		if (Free.Num() == 0) break;
		const int32 I = Free.Pop(); const FSpot& S = Spots[W.Key]; Lit[I] = W.Key;
		Pool[I]->SetRelativeLocation(S.At); Pool[I]->SetLightColor(S.Color); Pool[I]->SetAttenuationRadius(S.Radius); Pool[I]->SetIntensity(S.Candela * W.Value * Glow); Pool[I]->SetVisibility(true);
	}
	for (const int32 I : Free) Pool[I]->SetVisibility(false);
}
float ACallowayCity::LampLux(const UPointLightComponent& L, const FVector& Face)
{
	const float D = static_cast<float>(FVector::Dist(L.GetComponentLocation(), Face)), Edge = FMath::Clamp(1.f - FMath::Pow(D / FMath::Max(1.f, L.AttenuationRadius), 4.f), 0.f, 1.f); return L.Intensity * Edge * Edge / FMath::Square(FMath::Max(.3f, D / 100.f));
}
float ACallowayCity::LuxAt(const FVector& Face) const
{
	if (bIndoors) return .1f;
	float Lux = Moon->Intensity * .8f + Skyglow->Intensity * .4f + (Fill->IsVisible() ? Fill->Intensity * .5f : 0.f); for (const UPointLightComponent* L : Pool) if (L && L->IsVisible()) Lux += LampLux(*L, Face); return Lux;
}
FVector ACallowayCity::Exposure() const { const FPostProcessSettings& P = Look->Settings; return FVector(P.AutoExposureMinBrightness, P.AutoExposureMaxBrightness, P.AutoExposureBias); }
void ACallowayCity::Panel(FPanels& To, const FVector& Center, float Side, const FVector2D& Size, const FBox2D& Uv, const FVector2D& Info, const FColor& Tint)
{
	// Von vorn gesehen links oben, rechts oben, rechts unten, links unten. Wer nach Sueden schaut (Side -1), hat Osten (+X) links.
	const FTransform At = Bent(FTransform(FRotator::ZeroRotator, Center), true); const FVector Mid = At.GetLocation(), Front = At.GetRotation().RotateVector(FVector(0, Side, 0));
	const int32 First = To.Points.Num(); const FVector Right = At.GetRotation().RotateVector(FVector(Side * Size.X * .5 * At.GetScale3D().X, 0, 0)), Up(0, 0, Size.Y * .5);
	To.Points.Append({Mid - Right + Up, Mid + Right + Up, Mid + Right - Up, Mid - Right - Up});
	To.Uv.Append({FVector2D(Uv.Min.X, Uv.Min.Y), FVector2D(Uv.Max.X, Uv.Min.Y), FVector2D(Uv.Max.X, Uv.Max.Y), FVector2D(Uv.Min.X, Uv.Max.Y)});
	for (int32 I = 0; I < 4; ++I) { To.Normals.Add(Front); To.Info.Add(Info); To.Size.Add(Size / 100.f); To.Tint.Add(Tint); }
	To.Corners.Append({First, First + 2, First + 1, First, First + 3, First + 2}); // Unreal zeigt ein Dreieck von der Seite, von der es gegen den Uhrzeigersinn laeuft
}
void ACallowayCity::Quad(FPanels& To, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Normal)
{
	const int32 First = To.Points.Num(); To.Points.Append({A, B, C, D}); To.Uv.Append({FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1)});
	for (int32 I = 0; I < 4; ++I) { To.Normals.Add(Normal); To.Info.Add(FVector2D(0, 0)); To.Size.Add(FVector2D(1, 1)); To.Tint.Add(FColor::White); }
	// Die Ecken duerfen in beiden Richtungen kommen: Sichtbar ist immer die Seite, in die Normal zeigt
	if (FVector::DotProduct(FVector::CrossProduct(B - A, C - A), Normal) < 0.) To.Corners.Append({First, First + 1, First + 2, First, First + 2, First + 3}); else To.Corners.Append({First, First + 2, First + 1, First, First + 3, First + 2});
}
void ACallowayCity::Area(FPanels& To, const calloway::FFlaeche& F)
{
	const auto P = [&F](int32 I) { return FVector(F.P[I][0], F.P[I][1], F.P[I][2]); }; Quad(To, P(0), P(1), P(2), P(3), FVector(F.N[0], F.N[1], F.N[2])); const FColor Tone = FLinearColor(F.Farbe[0], F.Farbe[1], F.Farbe[2]).ToFColor(false);
	for (int32 I = 0; I < 4; ++I) { const int32 K = To.Points.Num() - 4 + I; To.Uv[K] = FVector2D(F.Uv[I][0], F.Uv[I][1]); To.Info[K] = FVector2D(F.A[0], F.A[1]); To.Size[K] = FVector2D(F.B[0], F.B[1]); To.Tint[K] = Tone; }
}
void ACallowayCity::Finish(FPanels& From, const TCHAR* Material, bool bSolid, bool bShadow)
{
	UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this);
	M->SetMobility(EComponentMobility::Movable); M->SetupAttachment(RootComponent); M->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision")); M->SetCastShadow(bShadow); M->RegisterComponent();
	M->CreateMeshSection(0, From.Points, From.Corners, From.Normals, From.Uv, From.Info, From.Size, TArray<FVector2D>(), From.Tint, TArray<FProcMeshTangent>(), bSolid);
	M->SetMaterial(0, UCallowayInstance::Material(Material)); PanelMeshes.Add(M); From = FPanels();
}
bool ACallowayCity::SignBox(const std::string& Text, FBox2D& Uv, float& Aspect)
{
	for (const FSignCell& S : SignCells) if (Text == S.Text) { Uv = FBox2D(FVector2D(S.U0, S.V0), FVector2D(S.U1, S.V1)); Aspect = S.Aspect; return true; }
	return false;
}
void ACallowayCity::Neon(const std::string& Text, const FVector& At, float Side, float Height, float MaxWidth, const FColor& Color)
{
	Lamp(At + FVector(0, Side * 170.f, -40.f), FLinearColor(Color), 150.f, 2000.f);
	for (const FSignCell& S : SignCells) if (Text == S.Text)
	{
		const float H = FMath::Min(Height, MaxWidth / S.Aspect);
		Panel(Signs, At, Side, FVector2D(H * S.Aspect, H), FBox2D(FVector2D(S.U0, S.V0), FVector2D(S.U1, S.V1)), FVector2D(0, 1), Color);
		return;
	}
	// Name ohne gezeichnetes Schild (Tools/schilder_bauen.py nicht gelaufen): einfache Schrift
	UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
	T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(RootComponent); T->SetRelativeLocationAndRotation(ToWorld(At), FRotator(0, 90.f * Side + Twist(At), 0));
	if (UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"))) T->SetFont(Font);
	T->SetTextMaterial(UCallowayInstance::Material(TEXT("M_NeonSchrift")));
	T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetWorldSize(Height * .7f); T->SetTextRenderColor(Color); T->SetText(FText::FromString(UStr(Text).ToUpper())); T->SetCullDistance(26000.f);
	T->RegisterComponent();
}
void ACallowayCity::Storefront(const FVector& Foot, float Side, float Width, int32 Kind, UInstancedStaticMeshComponent* Frame, UInstancedStaticMeshComponent* Glass, UInstancedStaticMeshComponent* Brass)
{
	// Foot liegt auf der Wand am Boden. Gemessen wird vom Gehweg (16 cm), nach vorn zeigt Side.
	const auto Part = [&](UInstancedStaticMeshComponent* To, float X, float Out, float Z, const FVector& Size) { Box(To, Foot + FVector(X, Side * Out, Z), Size); };
	const float DoorWide = 130.f, Low = 66.f, High = 290.f;
	Part(Frame, 0, 10, 312, FVector(Width + 24, 44, 44)); Part(Frame, 0, 14, 338, FVector(Width + 44, 60, 10)); Part(Brass, 0, 33, 294, FVector(Width, 3, 3));
	if (Kind == Tor)
	{
		// Lagerhaus, Werk, Kapelle: grosse geschlossene Torfluegel statt Auslage
		Part(Glass, 0, 3, 150, FVector(Width, 6, 280));
		const int32 N = FMath::Max(2, FMath::RoundToInt(Width / 220.f));
		for (int32 I = 0; I < N; ++I) { const float X = (I + .5f) * Width / N - Width * .5f; Part(Frame, X, 8, 150, FVector(Width / N - 10, 10, 268)); for (const float Z : {70.f, 230.f}) Part(Frame, X, 15, Z, FVector(Width / N - 40, 8, 18)); }
		return;
	}
	const float Half = (Width - DoorWide) * .5f; const int32 N = FMath::Max(1, FMath::RoundToInt(Half / 430.f)); const float Bay = Half / N;
	for (const float S : {-1.f, 1.f})
	{
		Part(Frame, S * (DoorWide + Half) * .5f, 10, 41, FVector(Half, 40, 50)); Part(Frame, S * (DoorWide + Half) * .5f, 16, 68, FVector(Half, 52, 5));
		for (int32 I = 0; I < N; ++I) Panel(Windows, Foot + FVector(S * (DoorWide * .5f + (I + .5f) * Bay), Side * 12, (Low + High) * .5f), Side, FVector2D(Bay - 12, High - Low), FBox2D(FVector2D(0, 0), FVector2D(1, 1)), FVector2D(Kind, (I + (S > 0.f ? 1 : 0)) % 2 ? -1.9 : 2.0), FColor::White); // nebeneinander nie zweimal dasselbe Fenster
		for (int32 I = 0; I <= N; ++I) Part(Frame, S * (DoorWide * .5f + I * Bay), 14, 153, FVector(12, 32, 282));
	}
	// Tuer mit Glas, Messinggriff und Oberlicht
	Part(Glass, 0, 4, 150, FVector(DoorWide, 6, 268)); Part(Frame, 0, 9, 240, FVector(DoorWide, 14, 10)); Part(Frame, 0, 9, 38, FVector(DoorWide, 14, 44)); for (const float X : {-56.f, 56.f}) Part(Frame, X, 9, 150, FVector(14, 14, 268)); Part(Brass, 40, 20, 125, FVector(4, 5, 46));
	// Warmes Licht faellt aus dem Laden auf den nassen Gehweg
	Lamp(Foot + FVector(0, Side * 190.f, 215), FLinearColor(1.f, .70f, .40f), 70.f, 1100.f);
}
void ACallowayCity::Limousine(const FVector& At, UInstancedStaticMeshComponent* Paint, UInstancedStaticMeshComponent* Glass, UInstancedStaticMeshComponent* Glow)
{
	Box(Paint, At + FVector(0, 0, 66), FVector(610, 190, 62));
	Box(Glass, At + FVector(-30, 0, 118), FVector(330, 164, 44));
	Box(Paint, At + FVector(-30, 0, 143), FVector(300, 158, 8));
	for (const float X : {-190.f, 200.f}) for (const float Y : {-88.f, 88.f}) Box(Glass, At + FVector(X, Y, 34), FVector(68, 24, 68));
	for (const float Y : {-68.f, 68.f}) Box(Glow, At + FVector(305, Y, 72), FVector(8, 40, 15));
}

void ACallowayCity::BeginPlay()
{
	Super::BeginPlay(); Warm();
	Fog->SetFogDensity(.028f); Fog->SetFogHeightFalloff(.06f); Fog->SetFogMaxOpacity(.96f);
	Fog->SetFogCutoffDistance(700000.f); // dahinter kommt nur noch die Himmelskuppel
	Fog->SetVolumetricFog(true); Fog->SetVolumetricFogScatteringDistribution(.45f); Fog->SetVolumetricFogExtinctionScale(1.4f);
	Fog->SetFogInscatteringColor(FLinearColor(.009f, .021f, .062f));

	UInstancedStaticMeshComponent* Lines = Batch(TEXT("Cube"), TEXT("M_Markierung"), false, false);
	UInstancedStaticMeshComponent* Trim = Batch(TEXT("Cube"), TEXT("M_Stein"), false, true);
	UInstancedStaticMeshComponent* Frame = Batch(TEXT("Cube"), TEXT("M_Rahmen"), false, true);
	UInstancedStaticMeshComponent* Pole = Batch(TEXT("Cylinder"), TEXT("M_Metall"), true, true);
	UInstancedStaticMeshComponent* Bulb = Batch(TEXT("Cube"), TEXT("M_LampeWarm"), false, false); Mood(Bulb);
	UInstancedStaticMeshComponent* Paint = Batch(TEXT("Cube"), TEXT("M_Autolack"), true, true);
	UInstancedStaticMeshComponent* Glass = Batch(TEXT("Cube"), TEXT("M_DunklesGlas"), false, true);
	UInstancedStaticMeshComponent* Stripe = Batch(TEXT("Cube"), TEXT("M_NeonRot"), false, false);

	UInstancedStaticMeshComponent* Brass = Batch(TEXT("Cube"), TEXT("M_Messing"), false, false);
	UInstancedStaticMeshComponent* Leaves = Batch(TEXT("Sphere"), TEXT("M_Laub"), false, true);
	Navi = Batch(TEXT("Cube"), TEXT("M_Navi"), false, false);
	for (int32 I = 0; I < NaviSize; ++I) Navi->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0, 0, -5000), FVector(.01f)));
	for (int32 I = 0; I < PoolSize; ++I)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 0.f;
		L->CastShadows = false; L->VolumetricScatteringIntensity = .8f; L->SourceRadius = 12.f; L->SetVisibility(false); L->RegisterComponent();
		Pool.Add(L); Lit.Add(-1);
	}

	UInstancedStaticMeshComponent* Sea = Batch(TEXT("Cube"), TEXT("M_Meer"), false, false); Sea->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0, 0, -400), FVector(12000, 12000, 1))); Mood(Sea); // bis zum Horizont
	// Himmelskuppel: wandert mit der Kamera, wirft keinen Schatten und zaehlt nicht als Gegenstand
	Dome = Batch(TEXT("Sphere"), TEXT("M_Himmel"), false, false); Dome->bAffectDistanceFieldLighting = false; Dome->bAffectDynamicIndirectLighting = false; Dome->MarkRenderStateDirty();
	Dome->AddInstance(FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(18000.))); Mood(Dome);
	FRandomStream R(1912);
	const TArray<FColor> NeonColors = {FColor(40, 120, 255), FColor(255, 30, 70), FColor(255, 150, 40), FColor(170, 70, 255), FColor(40, 230, 190)};
	// Jeder Bezirk hat sein eigenes Gesicht: Grundhoehe, Zuschlag fuer Tuerme (Meter), Fassade, Anteil Laeden und Leuchtschilder.
	struct FStyle { const char* Id; float Low, Tall; int32 Front; float Shops, Signs; };
	static const FStyle Styles[] = {{"altstadt", 11, 9, 0, .7f, .25f}, {"theater", 16, 22, 0, .8f, .55f}, {"hafen", 8, 8, 1, .15f, .1f}, {"bahnhof", 14, 26, 1, .6f, .3f}, {"galerie", 15, 16, 2, .8f, .25f}, {"casino", 18, 45, 2, .9f, .8f},
		{"kanal", 9, 10, 0, .4f, .2f}, {"speicher", 13, 7, 0, .3f, .15f}, {"oper", 20, 24, 2, .7f, .3f}, {"kessel", 10, 20, 1, .1f, .1f}, {"villen", 7, 3, 2, 0.f, 0.f}, {"turm", 38, 120, 1, .8f, .35f}};

	// Unsichtbare Pfosten fuer alles, was schlank ist und trotzdem im Weg steht
	UInstancedStaticMeshComponent* Solid = Batch(TEXT("Cylinder"), TEXT("M_Stein"), true, false); Solid->SetVisibility(false);
	UInstancedStaticMeshComponent* Barrier = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Barrier->SetVisibility(false); // Glasfronten der Laeden
	TArray<FMast> LampPosts;
	const auto Post = [&](const FVector& Foot, float Wide) { return Solid->AddInstance(Bent(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 150), FVector(Wide, Wide, 3.f)), false)); };
	UInstancedStaticMeshComponent* Lawn = Batch(TEXT("Cube"), TEXT("M_Rasen"), true, false); Mood(Lawn); UInstancedStaticMeshComponent* Rounds = Batch(TEXT("Cylinder"), TEXT("M_Stein"), true, true); UInstancedStaticMeshComponent* Pond = Batch(TEXT("Cylinder"), TEXT("M_Meer"), false, false); Mood(Pond);
	TArray<FTransform> Trees, Masts; const auto Tree = [&](const FVector& Foot, float Tall, float Yaw) { Trees.Add(FTransform(FRotator(0, Yaw, 0), Foot, FVector(Tall))); Solid->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 150), FVector(.45f * Tall, .45f * Tall, 3.f))); };
	const auto Disc = [&](UInstancedStaticMeshComponent* To, const FVector& Foot, float Radius, float High) { To->AddInstance(Bent(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, High * .5f), FVector(Radius / 50.f, Radius / 50.f, High / 100.f)), true)); };
	TArray<FTransform> Fences, Gates, Graves[9]; int32 Stones = 0; TArray<FTransform> Springs, Statues; const bool bSpringModel = UCallowayInstance::Model(TEXT("SM_Brunnen")) && UCallowayInstance::Model(TEXT("SM_Denkmal"));
	const bool bLampModel = UCallowayInstance::Model(TEXT("SM_Laterne")) != nullptr; BuildShore();
	// Alles, was eine Adresse hat: Orte, Laeden auf eigenem Grundstueck, Wohnungen und Clubs. Gebaut wird auf ihrem geraden Stueck Plan.
	OwnDoors.Reset(); Homes = GetWorld()->SpawnActor<ACallowayHaeuser>();
	for (const calloway::netz::FAdresse& Address : calloway::netz::Adressen())
	{
		const int32 X = Address.CX, Y = Address.CY; const FVector C = PlanCell(X, Y);
		const std::string& Bezirk = calloway::Districts()[static_cast<size_t>(calloway::DistrictAt(X, Y))].Id; FStyle Face = Styles[0];
		for (const FStyle& S : Styles) if (Bezirk == S.Id) Face = S;
		int32 Loc = -1;
		for (int32 I = 0; I < calloway::kLocations; ++I) { const calloway::FLocation& L = calloway::Locations()[static_cast<size_t>(I)]; if (L.CellX == X && L.CellY == Y) Loc = I; }
		int32 Own = -1; // Laden auf einem eigenen Feld
		for (size_t I = 0; I < calloway::Shops().size(); ++I) { const calloway::FShop& L = calloway::Shops()[I]; if (L.Location < 0 && L.CellX == X && L.CellY == Y) Own = static_cast<int32>(I); }
		int32 Estate = -1; for (size_t I = 0; I < calloway::Estates().size(); ++I) if (calloway::Estates()[I].CellX == X && calloway::Estates()[I].CellY == Y) Estate = static_cast<int32>(I);
		// Laden: vorgesetzte Front mit Auslage, Markise und Leuchtschild. Wall ist die Hauswand dahinter, Piece das Haus in Pieces. In echte Laeden kann man hineingehen, dafuer bekommt das Haus eine Aussparung.
		const auto ShopFront = [&](int32 I, double Wall, float Wide, int32 Piece)
		{
			const calloway::FShop& L = calloway::Shops()[static_cast<size_t>(I)]; const FVector D = FromCore(calloway::ShopDoor(I));
			if (CarveShop(I, FVector(D.X, Wall, calloway::Friedhof(X, Y) ? 24. : 16.), Piece, Barrier))
			{
				const float M = Stretch(ToWorld(D)), Bay = (Wide - 2.f * calloway::laden::kFrontHalb) / 2.f / M; // neben der echten Glasfront bleiben bei breiten Laeden zwei gemalte Fenster
				if (Bay > 120.f) for (const float S : {-1.f, 1.f})
				{
					const FVector Mid(D.X + S * (calloway::laden::kFrontHalb / M + Bay * .5f), Wall, 0); Box(Frame, Mid + FVector(0, -18, 178), FVector(Bay, 36, 324)); Box(Frame, Mid + FVector(0, -46, 41), FVector(Bay, 40, 50)); Box(Frame, Mid + FVector(0, -46, 312), FVector(Bay, 44, 44));
					Panel(Windows, Mid + FVector(0, -48, 178), -1.f, FVector2D(Bay - 24, 224), FBox2D(FVector2D(0, 0), FVector2D(1, 1)), FVector2D(DisplayOf(L.Kind), S > 0.f ? 2.0 : -1.9), FColor::White); for (const float E : {-.5f, .5f}) Box(Frame, Mid + FVector(E * (Bay - 12), -50, 178), FVector(12, 32, 300));
				}
				Wide = FMath::Max(Wide, 2.f * calloway::laden::kFrontHalb) / M; Lamp(FVector(D.X, Wall - 226, 215), FLinearColor(1.f, .70f, .40f), 70.f, 1100.f); Lamp(FVector(D.X - 80., Wall + 380, 268), FLinearColor(1.f, .74f, .46f), 60.f, 1000.f);
			}
			else { Box(Frame, FVector(D.X, Wall - 18, 178), FVector(Wide + 60, 36, 324)); Storefront(FVector(D.X, Wall - 36, 0), -1.f, Wide, DisplayOf(L.Kind), Frame, Glass, Brass); }
			Box(Trim, FVector(D.X, Wall - 100, 352), FVector(Wide + 80, 130, 14)); Neon(L.Sign, FVector(D.X, Wall - 62, Wide > 900.f ? 445 : 420), -1.f, Wide > 900.f ? 150.f : 105.f, Wide, NeonColors[(I + 2) % NeonColors.Num()]);
		};
		const bool bOwnHouse = Settle(calloway::orte::AufFeld(X, Y), X, Y); if (bOwnHouse && !calloway::Friedhof(X, Y)) continue; // eigenes Haus mit eigenem Inneren (CallowayHaeuser.cpp)
		if (Loc >= 0)
		{
			// Besonderer Ort: eigenes Gebaeude mit grosser Leuchtschrift zur Suedstrasse
			const calloway::FLocation& Place = calloway::Locations()[static_cast<size_t>(Loc)];
			const calloway::FOrtshaus Size = calloway::Feldhaus(X, Y, (Address.bFrei ? 1300.f : 1000.f) + Face.Low * 45.f + (Loc * 37 % 9) * 90.f); const float H = Size.H, W = Size.W, D = Size.D, Front = C.Y - D * .5f + Size.Y;
			const unsigned Nr = static_cast<unsigned>(X * 1000 + Y * 10); const calloway::FHausform Form = calloway::Wahrzeichen(Place.Id, C.X, C.Y + Size.Y, W, D, H, calloway::WandartFuer(Bezirk, Nr), Nr);
			const int32 Base = Pieces.Num();
			if (!bOwnHouse) for (const calloway::FTeil& T : Form.Teile)
			{
				Pieces.Add(T); const FVector Foot(T.X, T.Y, T.Z);
				// Der Hochofen glueht: Abstich vorn, Gicht oben. Saeulen und Lichtfront werfen Licht auf die Strasse davor.
				if (T.Form == calloway::ETeil::Hochofen) { Lamp(Foot + FVector(0, -1550, 420), FLinearColor(1.f, .30f, .06f), 2600.f, 4200.f); Lamp(Foot + FVector(200, -1000, 1700), FLinearColor(1.f, .36f, .10f), 1500.f, 3600.f); Lamp(Foot + FVector(1150, 950, 4300), FLinearColor(1.f, .40f, .12f), 1800.f, 4500.f); }
				if (T.Form == calloway::ETeil::Portikus) for (const float K : {-1.f, 1.f}) Lamp(Foot + FVector(K * T.W * .28f, -T.D * .75f, T.H * .22f), FLinearColor(1.f, .74f, .46f), 700.f, 2400.f);
				if (T.Form == calloway::ETeil::Lichtfront) for (const float K : {-1.f, 0.f, 1.f}) Lamp(Foot + FVector(K * T.W * .33f, -T.D * .5f - 260.f, T.H * .2f), K == 0.f ? FLinearColor(1.f, .7f, .35f) : K < 0.f ? FLinearColor(1.f, .08f, .16f) : FLinearColor(.12f, .32f, 1.f), 900.f, 2600.f);
				if (T.Form == calloway::ETeil::Portalkran) Lamp(Foot + FVector(0, 0, T.H * .7f), FLinearColor(1.f, .85f, .62f), 2200.f, 4200.f);
			}
			const bool bYard = calloway::Friedhof(X, Y); // Neben dem Haupteingang braucht der Laden seinen Platz, links die Seitentuer. In schmalen Haeusern ist der Laden das ganze Erdgeschoss.
			float Open = W * .31f; bool bWhole = false; for (size_t I = 0; I < calloway::Shops().size(); ++I) if (calloway::Shops()[I].Location == Loc) { const float Off0 = static_cast<float>(FMath::Abs(FromCore(calloway::ShopDoor(static_cast<int>(I))).X - C.X)); if (W < 1900.f) bWhole = true; else Open = FMath::Min(Open, Off0 - (calloway::laden::Begehbar(calloway::Shops()[I].Kind) ? 385.f : 350.f)); }
			for (size_t I = 0; I < calloway::Hideouts().size(); ++I) if (calloway::Hideouts()[I].Location == Loc) Open = FMath::Min(Open, static_cast<float>(FMath::Abs(FromCore(calloway::HideoutDoor(static_cast<int>(I))).X - C.X)) - 125.f);
			if (!bOwnHouse) Houses.Add({C + FVector(0, Size.Y, 0), W, D, Form.Teile[0].H, Form.Teile[0].Art, -1.f, !bYard, false, true, Form.Flachdach, Form.bFlach, 0.f, Open});
			if (bYard)
			{
				// Friedhof: zwei Wiesen, in der Mitte der Weg zur Kapelle, vorn das Tor, ringsum ein Zaun auf niedriger Mauer, rechts der Blumenladen
				for (const float S : {-1.f, 1.f}) Box(Lawn, C + FVector(S * 1610.f, 0, 12), FVector(2780, 5980, 24));
				const auto Fence = [&](const FVector& From, const FVector& To)
				{
					const FVector Dir = To - From; const float Long = Dir.Size(), Yaw = Dir.Rotation().Yaw; const int32 N = FMath::Max(1, FMath::RoundToInt(Long / 200.f)); const bool bX = FMath::Abs(Dir.X) > FMath::Abs(Dir.Y);
					Box(Trim, C + (From + To) * .5f + FVector(0, 0, 32), bX ? FVector(Long, 30, 64) : FVector(30, Long, 64));
					Box(Barrier, C + (From + To) * .5f + FVector(0, 0, 130), bX ? FVector(Long + 34.f, 34, 260) : FVector(34, Long + 34.f, 260)); // Mauer und Gitter halten jeden auf, auch beim Springen
					for (int32 I = 0; I < N; ++I) Fences.Add(Bent(FTransform(FRotator(0, Yaw, 0), C + From + Dir * ((I + .5f) / N) + FVector(0, 0, 64), FVector(Long / N / 200.f, 1, 1)), true));
				};
				Fence(FVector(-2970, -2960, 0), FVector(-255, -2960, 0)); Fence(FVector(255, -2960, 0), FVector(1700, -2960, 0));
				for (const float S : {-1.f, 1.f}) Fence(FVector(S * 255.f, -2960, 0), FVector(S * 255.f, -2385, 0)); // am Weg entlang bis an die Pfeiler
				Fence(FVector(1700, -2960, 0), FVector(1700, -2520, 0)); Fence(FVector(1700, -2280, 0), FVector(1700, -1960, 0)); Fence(FVector(2970, -2960, 0), FVector(2970, -1500, 0)); // der Laden hat seinen eigenen Hof mit einem Durchgang herueber
			 Fence(FVector(-2970, -2960, 0), FVector(-2970, 2970, 0)); Fence(FVector(2970, -1500, 0), FVector(2970, 2970, 0)); Fence(FVector(-2970, 2970, 0), FVector(2970, 2970, 0));
				Gates.Add(Bent(FTransform(FRotator(0, -90, 0), C + FVector(0, -2350, 16)), false)); for (const float S : {-1.f, 1.f}) Post(C + FVector(S * 235.f, -2350, 0), .6f);
				Neon(Place.Name, C + FVector(0, -2368, 398), -1.f, 52.f, 420.f, FColor(255, 196, 120));
				for (const calloway::FGrab& T : calloway::Graeber()) { const FVector Foot = C + FVector(T.X * 100.f, T.Y * 100.f, 22); if (Stones == 0) { const calloway::FGrab M = calloway::EigenesGrab(); const FVector Mine = C + FVector(M.X * 100.f, M.Y * 100.f, 22); Graves[8].Add(Bent(FTransform(FRotator(0, -90, 0), Mine, FVector(M.Gross)), false)); Post(Mine, .5f); } const int32 Kind = Stones == 0 ? 7 : T.Art == 0 ? Stones % 3 : T.Art == 1 ? 3 + Stones % 2 : 5 + Stones % 2; ++Stones; Graves[Kind].Add(Bent(FTransform(FRotator(0, -90.f + T.Dreh, T.Dreh * .35f), Foot, FVector(T.Gross)), false)); Post(Foot, .5f); }
				for (const calloway::FBaum& T : calloway::Baeume(X, Y)) Tree(ToWorld(C + FVector(T.X * 100.f, T.Y * 100.f, 20)), T.Gross, T.Gross * 977.f);
				for (const float Q : {-1650.f, -350.f}) for (const float S : {-1.f, 1.f}) if (bLampModel) { const FVector Foot = C + FVector(S * 270.f, Q + S * 250.f, 20); Masts.Add(Bent(FTransform(FRotator(0, S > 0.f ? 180.f : 0.f, 0), Foot), false)); LampPosts.Add({Post(Foot, .3f), Spots.Num(), Masts.Last()}); Lamp(Foot - FVector(S * 135.f, 0, -530), FLinearColor(1.f, .7f, .42f), 240.f, 2000.f); }
				if (Settle(calloway::orte::Finde("blumen"), X, Y)) continue;
				// Der Blumenladen ist ein eigenes kleines Haus mit Satteldach
				const auto& Yard = calloway::laden::kHofladen; const float YX = static_cast<float>(C.X) + Yard.X, YY = static_cast<float>(C.Y) + Yard.Y; const int32 Hut = Pieces.Num();
				Pieces.Add({calloway::ETeil::Wand, YX, YY, 16.f, Yard.W, Yard.D, 460.f, Form.Teile[0].Art}); Pieces.Add({calloway::ETeil::Sattel, YX, YY, 476.f, Yard.W + 80.f, Yard.D + 80.f, 330.f});
				for (size_t I = 0; I < calloway::Shops().size(); ++I) if (calloway::Shops()[I].Location == Loc) ShopFront(static_cast<int32>(I), C.Y - 1950.f, 640.f, Hut);
				continue;
			}
			if (!bWhole)
			{
				Storefront(FVector(C.X, Front, 0), -1.f, Open * 2.f, DisplayOf(Place.Id), Frame, Glass, Brass); Box(Trim, FVector(C.X, Front - 90, 370), FVector(Open * 2.f + 60.f, 200, 36));
				for (const float Pillar : {-1.f, 1.f}) Box(Trim, FVector(C.X + Pillar * (Open + 5.f), Front - 150, 184), FVector(46, 46, 336));
			}
			Neon(Place.Name, FVector(C.X, Front - 40, 560), -1.f, 270.f, W * .8f, NeonColors[Loc % NeonColors.Num()]);
			Box(Stripe, FVector(C.X, Front - 14, 720), FVector(W * .8f, 10, 9));
			for (size_t I = 0; I < calloway::Shops().size(); ++I) if (calloway::Shops()[I].Location == Loc) ShopFront(static_cast<int32>(I), Front, FMath::Min(640.f, W - 60.f), Base);
			for (size_t I = 0; I < calloway::Hideouts().size(); ++I) if (calloway::Hideouts()[I].Location == Loc)
			{
				const FVector H0 = FromCore(calloway::HideoutDoor(static_cast<int>(I))); // schlichte Seitentuer mit einer warmen Lampe
				Box(Trim, FVector(H0.X, Front - 6, 130), FVector(190, 14, 250)); Box(Glass, FVector(H0.X, Front - 14, 125), FVector(120, 8, 215)); Box(Bulb, FVector(H0.X, Front - 26, 275), FVector(40, 30, 14));
				Lamp(FVector(H0.X, Front - 90, 260), FLinearColor(1.f, .6f, .28f), 220.f, 900.f);
			}
			if (!UCallowayInstance::Model(Kits[KLimousine].Model)) Limousine(FVector(C.X + 1500, C.Y - 3230, 0), Paint, Glass, Bulb);
			continue;
		}
		// Laden, Club oder Wohnung im eigenen Haus
		{
			const calloway::FOrtshaus Size = calloway::Feldhaus(X, Y, (Address.bFrei ? 1300.f : 950.f) + Face.Low * 35.f + ((X * 7 + Y * 3) % 7) * 80.f); const bool bVilla = Face.Shops <= 0.f; const unsigned Nr = static_cast<unsigned>(X * 1000 + Y * 10);
			const FVector At = C + FVector(0, Size.Y, 0); const calloway::FHausform Form = calloway::Haus(Bezirk, At.X, At.Y, Size.W, Size.D, Size.H, calloway::WandartFuer(Bezirk, Nr), bVilla, Nr); const int32 Base = Pieces.Num(); for (const calloway::FTeil& T : Form.Teile) Pieces.Add(T);
			const double Face0 = At.Y - Size.D * .5f; const float Wide = FMath::Min(1300.f, Size.W - 90.f);
			Houses.Add({At, Size.W, Size.D, FMath::Min(Size.H, Form.Teile[0].H), Form.Teile[0].Art, -1.f, Own >= 0, bVilla, false, Form.Flachdach, Form.bFlach, 0.f, Wide * .5f});
			if (Own >= 0) ShopFront(Own, Face0, Wide, Base);
			if (Estate >= 0)
			{
				// Club: Leuchtschrift, Lichtkante und roter Teppich. Wohnung: ruhiger Eingang mit Vordach und warmem Licht.
				const calloway::FEstate& E = calloway::Estates()[static_cast<size_t>(Estate)]; const FVector E0 = FromCore(calloway::EstateDoor(Estate));
				Box(Trim, FVector(E0.X, Face0 - 6, 150), FVector(260, 14, 290)); Box(Glass, FVector(E0.X, Face0 - 14, 140), FVector(190, 8, 250)); Box(Trim, FVector(E0.X, Face0 - 90, 320), FVector(E.Club ? FMath::Min(900.f, Size.W) : 380, 190, 20));
				Lamp(FVector(E0.X, Face0 - 110, 290), E.Club ? FLinearColor(1.f, .18f, .3f) : FLinearColor(1.f, .62f, .3f), E.Club ? 520.f : 300.f, 1300.f);
				if (E.Club) { Neon(E.Name, FVector(E0.X, Face0 - 60, 430), -1.f, 180.f, FMath::Min(1500.f, Size.W * .9f), NeonColors[(Estate + 1) % NeonColors.Num()]); Box(Stripe, FVector(E0.X, Face0 - 188, 332), FVector(FMath::Min(900.f, Size.W), 8, 8)); }
			}
		}
	}
	// Alle anderen Haeuser stehen Wand an Wand an den Strassen, dahinter die Hoefe. Jedes hat sein eigenes gerades Stueck Plan.
	namespace Ne = calloway::netz; const std::vector<Ne::FHaus>& Row0 = Ne::Haeuser();
	for (size_t Nr = 0; Nr < Row0.size(); ++Nr)
	{
		const Ne::FHaus& A = Row0[Nr]; const FVector At = FromCore(calloway::Hausmitte(static_cast<int>(Nr))); const std::string& Bezirk = calloway::Districts()[static_cast<size_t>(A.Bezirk)].Id; FStyle Face = Styles[0]; for (const FStyle& S : Styles) if (Bezirk == S.Id) Face = S;
		const float W = A.W * 100.f, D = A.D * 100.f, H = A.H * 100.f; const bool bVilla = Face.Shops <= 0.f && !A.bHinten; const unsigned Dice0 = static_cast<unsigned>(Nr + 1) * 2654435761u; const int32 Art = calloway::WandartFuer(Bezirk, Dice0);
		const calloway::FHausform Form = calloway::Haus(Bezirk, At.X, At.Y, W, D, H, Art, bVilla, Dice0); for (const calloway::FTeil& T : Form.Teile) Pieces.Add(T);
		// Rund um jede Adresse der Stadt liegen Laeden Tuer an Tuer
		bool bBusy = false; if (!A.bHinten) for (const Ne::FAdresse& Y : Ne::Adressen()) bBusy = bBusy || FMath::Square(Y.Front.X - A.Ort.X) + FMath::Square(Y.Front.Y - A.Ort.Y) < 95.f * 95.f;
		const bool bShop = R.FRand() < (bBusy ? FMath::Max(.9f, Face.Shops) : Face.Shops * .7f) && Face.Shops > .12f && !A.bHinten && W > 560.f; int32 Show = static_cast<int32>(Nr * 7 % Tor); const float Step = W > 2300.f ? W * .26f : 0.f, Front = FMath::Min(Step > 0.f ? W * .42f : W * .74f, 1500.f);
		if (R.FRand() < FMath::Max(Face.Signs * .42f, bBusy && bShop ? .34f : 0.f) && !A.bHinten && W > 640.f)
		{
			struct FName0 { const char* Text; EDisplay Show; }; // Umlaute als UTF-8-Bytes, wie im Schilderblatt
			static const FName0 Names[] = {{"HOTEL", Halle}, {"KINO", Halle}, {"JAZZ", Bar}, {"CAF\303\211", Baeckerei}, {"PFANDHAUS", Pfand}, {"NACHTCLUB", Bar}, {"BILLARD", Bar}, {"APOTHEKE", Apotheke}, {"BLUMEN", Blumen}, {"TANZ", Bar}, {"B\303\204CKEREI", Baeckerei}, {"RADIO", Radio}};
			const int32 Pick = R.RandRange(0, 11); const FColor Tone = NeonColors[R.RandRange(0, NeonColors.Num() - 1)]; Show = Names[Pick].Show; Neon(Names[Pick].Text, At + FVector(0, -D * .5f - 30, 470), -1.f, 175.f, FMath::Min(W * .8f, 2100.f), Tone);
		}
		FHouse House{At, W, D, FMath::Min(H, Form.Teile[0].H), Art, -1.f, bShop, bVilla, false, Form.Flachdach, Form.bFlach, Step, Front * .5f}; House.bYard = A.bHinten; Houses.Add(House);
		if (bShop) for (const float K : {-1.f, 1.f}) if (Step > 0.f || K > 0.f) Storefront(At + FVector(K * Step, -D * .5f, 0), -1.f, Front, K > 0.f ? Show : (Show + 5) % Tor, Frame, Glass, Brass);
	}
	// Baeume an den Strassen, in Parks und Gaerten, auf den Plaetzen Brunnen und Denkmaeler
	TArray<FVector> Middles; int32 Many = 0;
	for (const Ne::FBlock& B : Ne::Bloecke()) if (B.Art == Ne::EBlockart::Park || B.Art == Ne::EBlockart::Platz || B.Art == Ne::EBlockart::Rondell)
	{
		calloway::FPoint M{0.f, 0.f}; float Area0 = 0.f; const std::vector<calloway::FPoint>& Ring0 = B.Ringe[0]; for (size_t I = 0; I < Ring0.size(); ++I) { const calloway::FPoint P = Ring0[I], Q0 = Ring0[(I + 1) % Ring0.size()]; const float F = P.X * Q0.Y - Q0.X * P.Y; Area0 += F; M.X += (P.X + Q0.X) * F; M.Y += (P.Y + Q0.Y) * F; }
		if (FMath::Abs(Area0) < 260.f) continue; // zu klein
		M = {M.X / (3.f * Area0), M.Y / (3.f * Area0)}; bool bFree = Ne::AufBelag(M) && !calloway::ring::ImWeg(M, 5.f); float Room0 = 1.e9f; for (const calloway::FPoint& P : Ring0) Room0 = FMath::Min(Room0, FMath::Square(P.X - M.X) + FMath::Square(P.Y - M.Y)); bFree &= Room0 > 42.f; for (const Ne::FHaus& O : Row0) if (FMath::Abs(O.Ort.X - M.X) < 60.f && FMath::Abs(O.Ort.Y - M.Y) < 60.f) bFree &= FMath::Square(O.Ort.X - M.X) + FMath::Square(O.Ort.Y - M.Y) > FMath::Square(5.f + (O.W + O.D) * .5f);
		for (const FVector& D0 : Middles) bFree &= FVector::Dist2D(D0, FromCore(M)) > 3000.0; if (!bFree) continue;
		const FVector At = FromCore(M) + FVector(0, 0, 14); Middles.Add(At); const FTransform Stone0(FRotator(0, 37.f * Many, 0), At);
		if (++Many; Room0 > 110.f && Many % 3 != 0) { if (bSpringModel) Springs.Add(Stone0); Post(At, 3.f); if (bSpringModel) { const float Edge = 750.f; Disc(Rounds, At - FVector(0, 0, 14), Edge + 55.f, 66.f); Disc(Pond, At - FVector(0, 0, 14), Edge, 68.f); } }
		else { if (bSpringModel) Statues.Add(Stone0); else Box(Trim, At + FVector(0, 0, 190), FVector(210, 210, 380)); Post(At, 4.4f); }
	}
	const auto Clear = [&Middles](const FVector& P, double Room) { for (const FVector& M : Middles) if (FVector::Dist2D(M, P) < Room) return false; return true; };
	for (const Ne::FBaumstelle& T : Ne::Baeume()) if (const FVector Foot(T.P.X * 100.f, T.P.Y * 100.f, 10.f); Clear(Foot, 720.) && !calloway::ring::ImWeg(T.P, 1.5f) && !calloway::bruecke::ImWeg(T.P, 4.f)) Tree(Foot, T.Gross, T.Gross * 977.f);
	for (const calloway::FBaum& T : calloway::land::Baeume()) { float Tall = 0.f; if (calloway::land::Boden({T.X, T.Y}, Tall) && !Ne::Umschlossen(Ne::Gleise(), {T.X, T.Y})) Tree(FVector(T.X * 100.f, T.Y * 100.f, Tall * 100.f - 6.f), T.Gross, T.Gross * 977.f); }
	const int32 OnPlan = Pieces.Num(); for (const calloway::FTeil& T : calloway::Hafenbauten()) Pieces.Add(T); for (const calloway::FTeil& T : calloway::Ferne()) if (T.Form != calloway::ETeil::Fern) Pieces.Add(T); // die Haeuser drueben sind ein einziges Netz
	BuildBridge(Solid); BuildLand(); BuildRing(Solid); BuildPieces(OnPlan); BuildFarShore();
	// Jeder zweite Baum hoert schon nach 450 Metern auf: Von weitem bleibt der Wald gruen, kostet aber nur die Haelfte
	TArray<FTransform> Wood[2]; for (int32 I = 0; I < Trees.Num(); ++I) Wood[I % 2].Add(Trees[I]);
	if (!Swarm(TEXT("SM_Baum"), Wood[0], 65000.f, true) || !Swarm(TEXT("SM_Baum"), Wood[1], 32000.f, true)) for (const FTransform& T : Trees) { const float S = 3.f * T.GetScale3D().X; Pole->AddInstance(FTransform(T.GetRotation(), T.GetLocation() + FVector(0, 0, 150), FVector(.25f, .25f, 3.f))); Leaves->AddInstance(FTransform(T.GetRotation(), T.GetLocation() + FVector(0, 0, 420), FVector(S, S * .9f, S * 1.15f))); }
	// Schornsteine und Wassertuerme sieht man von weitem, sie stehen immer da
	TArray<FTransform> Tanks, Chimneys; FRandomStream Q(1931);
	for (const FHouse& H : Houses) if (!H.bPlace && H.bFlat && H.Roof <= 3200.f && H.W > 700.f && H.D > 700.f)
	{
		const FVector Roof = H.At + FVector(0, 0, H.Roof + 60.f); const float DX = H.W * .5f - 260.f, DY = H.D * .5f - 260.f; const bool bTank = !H.bVilla && H.Roof > 1300.f && Q.FRand() < .34f;
		if (bTank) Tanks.Add(Bent(FTransform(FRotator(0, Q.FRandRange(0.f, 90.f), 0), Roof + FVector(Q.FRandRange(-.5f, .5f) * DX, Q.FRandRange(-.5f, .5f) * DY, 0)), false));
		for (int32 K = Q.RandRange(H.bVilla ? 1 : 0, 2); K > 0; --K) Chimneys.Add(Bent(FTransform(FRotator(0, Q.FRand() < .5f ? 0 : 90, 0), Roof + FVector((K == 1 ? -1.f : 1.f) * DX, (Q.FRand() < .5f ? -1.f : 1.f) * DY, 0)), false));
	}
	Swarm(TEXT("SM_Zaun"), Fences, 14000.f, true); Swarm(TEXT("SM_Friedhofstor"), Gates, 30000.f, true); 
	// Jeder Stein traegt Name und Jahre. Der erste ist der von Elias Thorn.
	const TCHAR* Carved[] = {TEXT("SM_Grab_Rund"), TEXT("SM_Grab_Rund2"), TEXT("SM_Grab_Rund3"), TEXT("SM_Grab_Kreuz"), TEXT("SM_Grab_Kreuz2"), TEXT("SM_Grab_Stele"), TEXT("SM_Grab_Stele2"), TEXT("SM_Grab_Thorn"), TEXT("SM_Grab_Calloway")}; for (int32 I = 0; I < 9; ++I) { UInstancedStaticMeshComponent* M = Swarm(Carved[I], Graves[I], 16000.f, true); if (I == 7) ThornStone = M; else if (I == 8) OwnStone = M; }
	Swarm(TEXT("SM_Brunnen"), Springs, 60000.f, true); Swarm(TEXT("SM_Denkmal"), Statues, 60000.f, true); Swarm(TEXT("SM_Wasserturm"), Tanks, 90000.f, true); Swarm(TEXT("SM_Schornstein"), Chimneys, 60000.f, false);
	// Laternen: abwechselnd rechts und links am Bordstein, an den breiten Strassen auf beiden Seiten. An Asphalt stehen neue Leuchten, am Kopfsteinpflaster die alten.
	TArray<FTransform> Modern; TArray<FMast> ModernPosts; const bool bModern = bLampModel && UCallowayInstance::Model(TEXT("SM_Leuchte")) != nullptr; FillTiles();
	for (const FVector& M : Middles) for (int32 I = 0; I < 4; ++I) { const float Yaw = 45.f + I * 90.f; FVector Seat = M + FRotator(0, Yaw, 0).RotateVector(FVector(990, 0, 0)); Seat.Z = Paved(Seat); if (const int32 T = TileAt(Seat); T >= 0 && Seat.Z > 1.f) Tiles[T].Seats.Add(FTransform(FRotator(0, Yaw + 180.f, 0), Seat)); }
	const auto Mast = [&](const FVector& Foot, const FVector& In, bool bNew)
	{
		if (calloway::ring::ImWeg(ToCore(Foot), 1.f) || calloway::bruecke::ImWeg(ToCore(Foot), 1.f) || !Clear(Foot, 700.)) return; for (const FVector& D : Doors) if (FVector::DistSquared2D(D, Foot) < 260. * 260.) return;
		const FColor Warm0 = bNew ? FColor(255, 222, 183) : FColor(255, 212, 161);
		if (!bLampModel) { Pole->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 300), FVector(.12f, .12f, 6.f))); Bulb->AddInstance(FTransform(In.Rotation(), Foot + In * 110.f + FVector(0, 0, 596), FVector(1.2f, .34f, .12f))); Spots.Add({Foot + In * 130.f + FVector(0, 0, 560), FLinearColor(Warm0), 300.f, 2200.f}); return; }
		TArray<FTransform>& Row = bNew ? Modern : Masts; Row.Add(FTransform(In.Rotation(), Foot)); (bNew ? ModernPosts : LampPosts).Add({Solid->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 150), FVector(.3f, .3f, 3.f))), Spots.Num(), Row.Last()}); if (const int32 T = TileAt(Foot); T >= 0) Tiles[T].Masts.Add(Foot);
		Spots.Add({Foot + In * 135.f + FVector(0, 0, 530), bNew ? FLinearColor(1.f, .74f, .48f) : FLinearColor(1.f, .66f, .36f), 300.f, 2200.f});
	};
	// Freie Flaechen: Spielplaetze, Gaerten, Teiche, Maerkte, Parkplaetze. Dazu Container, Kisten, Poller und Kutter am Hafen. Koerper in Metern wie in Tools/requisiten_bauen.py, Y ist im Spiel gespiegelt.
	const auto Wall = [&](const FTransform& At, const FCallowayKlotz& K) { Barrier->AddInstance(FTransform(FRotator(0, At.GetRotation().Rotator().Yaw - K.Yaw, 0), At.TransformPosition(FVector(K.X * 100., K.Y * -100., K.High * 50.)), FVector(K.W, K.D, K.High))); };
	struct FFeld { const TCHAR* Model; float Cull; TArray<FCallowayKlotz> Walls; }; const float Rail = 2.37f, RailR = 2.86f, RailD = RailR * .7071f;
	const FFeld Fields[Ne::kFuellungen] = {
		{TEXT("SM_Spielplatz"), 20000, {{2.3f, -2.8f, 1.6f, 1.6f, 2.9f, 0}, {4.7f, -2.8f, 3.f, .7f, 1.f, 0}, {-6.4f, -2.6f, .2f, 2.1f, 2.4f, 0}, {-2.4f, -2.6f, .2f, 2.1f, 2.4f, 0}, {-3.9f, 2.9f, 3.6f, .35f, .8f, 0}, {3.6f, 2.84f, 3.5f, 2.6f, 1.7f, 0}, {-6.7f, .4f, .6f, 1.7f, .9f, 0}, {0, 5.f, 1.7f, .6f, .9f, 0}}},
		{TEXT("SM_Bolzplatz"), 26000, {{21.6f, 0, .12f, 18.f, 4.f, 0}, {-21.6f, 0, .12f, 18.f, 4.f, 0}, {20.9f, 0, .3f, 5.f, .9f, 0}, {-20.9f, 0, .3f, 5.f, .9f, 0}, {20.2f, 2.5f, 1.5f, .1f, 1.9f, 0}, {20.2f, -2.5f, 1.5f, .1f, 1.9f, 0}, {-20.2f, 2.5f, 1.5f, .1f, 1.9f, 0}, {-20.2f, -2.5f, 1.5f, .1f, 1.9f, 0}, {5.f, 12.5f, 1.7f, .6f, .9f, 0}, {-5.f, 12.5f, 1.7f, .6f, .9f, 0}}},
		{TEXT("SM_Kleingarten"), 20000, {{0, 4.3f, 11.9f, .6f, 1.3f, 0}, {5.8f, 0, .6f, 8.9f, 1.3f, 0}, {-5.8f, 0, .6f, 8.9f, 1.3f, 0}, {0, -4.3f, 11.9f, .6f, 1.3f, 0}, {1.2f, 2.55f, 3.6f, 2.5f, 3.f, 0}}},
		{TEXT("SM_Teich"), 40000, {{0, 0, 20.4f, 5.6f, 1.6f, 0}, {0, 0, 17.f, 8.8f, 1.6f, 0}, {0, 0, 11.f, 12.f, 1.6f, 0}, {5.2f, -7.7f, 1.7f, .6f, .9f, 0}}},
		{TEXT("SM_Parkplatz"), 30000, {{8.f, 7.95f, .12f, .12f, 2.7f, 0}, {-8.f, 7.95f, .12f, .12f, 2.7f, 0}}},
		{TEXT("SM_Marktstand"), 18000, {{0, -.75f, 3.5f, 1.1f, 1.1f, 0}, {1.7f, 1.15f, .1f, .1f, 2.5f, 0}, {-1.7f, 1.15f, .1f, .1f, 2.5f, 0}, {-.9f, .78f, 1.2f, .5f, .5f, 0}}},
		{TEXT("SM_Pavillon"), 30000, {{0, 0, 6.28f, 2.6f, .3f, 0}, {0, 0, 6.28f, 2.6f, .3f, 45}, {0, 0, 6.28f, 2.6f, .3f, 90}, {0, 0, 6.28f, 2.6f, .3f, 135}, {RailR, 0, .12f, Rail, 1.55f, 0}, {-RailR, 0, .12f, Rail, 1.55f, 0}, {RailD, RailD, .12f, Rail, 1.55f, 45}, {-RailD, -RailD, .12f, Rail, 1.55f, 45}, {RailD, -RailD, .12f, Rail, 1.55f, 135}, {-RailD, RailD, .12f, Rail, 1.55f, 135}}},
		{TEXT("SM_Beet"), 14000, {{0, 0, 5.8f, 2.8f, .8f, 0}}},
		{TEXT("SM_Pool"), 24000, {{0, -.7f, 9.f, 4.8f, 1.3f, 0}, {-3.45f, 2.95f, 2.8f, 1.9f, .6f, 0}, {2.95f, 2.95f, 2.8f, 1.9f, .6f, 0}}}};
	TArray<FTransform> Fill0[Ne::kFuellungen]; const std::vector<Ne::FFuellung>& Fields0 = Ne::Fuellungen();
	for (size_t Nr = 0; Nr < Fields0.size(); ++Nr)
	{
		const Ne::FFuellung& F = Fields0[Nr]; const int32 Art = static_cast<int32>(F.Art); FVector Foot = FromCore(F.P); Foot.Z = Paved(Foot); const FTransform At(FRotator(0, F.Dreh, 0), Foot);
		if (!UCallowayInstance::Model(Fields[Art].Model)) continue;
		Fill0[Art].Add(At); for (const FCallowayKlotz& K : Fields[Art].Walls) Wall(At, K);
		if (F.Art == Ne::EFuellung::Parkplatz) if (const int32 T = TileAt(Foot); T >= 0) Tiles[T].Lots.Add(static_cast<int32>(Nr));
		if (F.Art == Ne::EFuellung::Marktstand && Nr % 2 == 0) Spots.Add({At.TransformPosition(FVector(0, 60, 185)), FLinearColor(1.f, .70f, .40f), 120.f, 800.f});
		if (F.Art == Ne::EFuellung::Pavillon) Spots.Add({Foot + FVector(0, 0, 235), FLinearColor(1.f, .72f, .44f), 160.f, 1000.f});
		if (F.Art == Ne::EFuellung::Pool) Spots.Add({At.TransformPosition(FVector(0, 70, 70)), FLinearColor(.35f, .85f, 1.f), 60.f, 900.f});
	}
	for (int32 Art = 0; Art < Ne::kFuellungen; ++Art) if (UInstancedStaticMeshComponent* M = Swarm(Fields[Art].Model, Fill0[Art], Fields[Art].Cull, true)) for (const TCHAR* Slot : {TEXT("Laternenlicht"), TEXT("Fensterlicht"), TEXT("Meer")}) Mood(M, M->GetMaterialIndex(Slot));
	TArray<FTransform> Boxes[3], Crates, Benches, Bollards, Boats; int32 Nth = 0; const auto Afloat = [](const calloway::FPoint& P, float Yaw, float Far) { const float A = FMath::DegreesToRadians(Yaw); return !calloway::AnLand({P.X + FMath::Cos(A) * Far, P.Y + FMath::Sin(A) * Far}); };
	for (const Ne::FHafengut& G : Ne::Hafengut())
	{
		FVector Foot = FromCore(G.P); Foot.Z = Paved(Foot); const FTransform At(FRotator(0, G.Dreh, 0), Foot);
		if (G.Art < 3)
		{
			// Hoeher Gestapeltes steht nie ganz genau uebereinander und hat oft eine andere Farbe
			for (int32 I = 0; I < G.Lagen; ++I) Boxes[(G.Art + I * (1 + Nth % 2)) % 3].Add(FTransform(FRotator(0, G.Dreh + (I * 7 + Nth) % 3 * .5f - .5f + (Nth % 2 ? 180.f : 0.f), 0), Foot + FVector(0, 0, 259.f * I)));
			Wall(At, {0, 0, 6.06f, 2.44f, 2.59f * G.Lagen, 0});
		}
		else if (G.Art == 3) { Crates.Add(At); Wall(At, {.05f, .2f, .75f, 1.4f, 1.1f, 0}); }
		else if (G.Art == 4)
		{
			Bollards.Add(At); Solid->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 35), FVector(.42f, .42f, .7f)));
			if (Nth % 4 == 0) for (int32 I = 0; I < 8; ++I) if (const float Yaw = I * 45.f; Afloat(G.P, Yaw, 5.f)) { const FVector In = FRotator(0, Yaw + 180.f, 0).Vector(), Post0 = Foot + In * 190.f; if (Ne::Frei(ToCore(Post0), .3f)) Mast(FVector(Post0.X, Post0.Y, Paved(Post0)), In, true); break; }
		}
		else if (G.Art == 5) { Boats.Add(FTransform(FRotator(0, G.Dreh, 0), FVector(Foot.X, Foot.Y, calloway::wasser::kSpiegel * 100.f))); Barrier->AddInstance(FTransform(FRotator(0, G.Dreh, 0), FVector(Foot.X, Foot.Y, -300.f), FVector(14.4f, 4.4f, 3.4f))); }
		else { const float Yaw = G.Dreh + (Afloat(G.P, G.Dreh + 90.f, 12.f) ? 90.f : -90.f); const FTransform Seat(FRotator(0, Yaw, 0), Foot); Benches.Add(Seat); Wall(Seat, {0, 0, .6f, 1.7f, .9f, 0}); }
		++Nth;
	}
	const TCHAR* BoxModels[] = {TEXT("SM_Container_Rot"), TEXT("SM_Container_Blau"), TEXT("SM_Container_Gruen")}; for (int32 I = 0; I < 3; ++I) Swarm(BoxModels[I], Boxes[I], 60000.f, true);
	Swarm(TEXT("SM_Kisten"), Crates, 12000.f, true); Swarm(TEXT("SM_Bank"), Benches, 12000.f, true); Swarm(TEXT("SM_Poller"), Bollards, 12000.f, false); if (UInstancedStaticMeshComponent* M = Swarm(TEXT("SM_Kutter"), Boats, 60000.f, true)) Mood(M, M->GetMaterialIndex(TEXT("Fensterlicht")));
	const std::vector<Ne::FStrasse>& Streets = Ne::Strassen(); const std::vector<Ne::FKnoten>& Nodes = Ne::Knoten();
	for (const Ne::FLaternenplatz& L : Ne::Laternenplaetze()) { FVector Foot(L.P.X * 100.f, L.P.Y * 100.f, 0); Foot.Z = Paved(Foot); Mast(Foot, FVector(L.Hin.X, L.Hin.Y, 0), bModern && !Cobbled(L.Strasse)); }
	for (const Ne::FParkweg& W : Ne::Parkwege())
	{
		float Way = 12.f; for (size_t I = 1; I < W.P.size(); ++I)
		{
			const FVector A = FromCore(W.P[I - 1]), B = FromCore(W.P[I]); const float Long = static_cast<float>(FVector::Dist2D(A, B)) * .01f; Way += Long; if (Way < 26.f || Long < .2f) continue;
			Way = 0.f; const FVector Dir = (B - A).GetSafeNormal2D(), Out(-Dir.Y, Dir.X, 0); Mast(B + Out * (W.Halb * 100.f + 45.f) + FVector(0, 0, 16), -Out, false);
		}
	}
	for (const bool bNew : {false, true}) if (UInstancedStaticMeshComponent* M = Swarm(bNew ? TEXT("SM_Leuchte") : TEXT("SM_Laterne"), bNew ? Modern : Masts, 32000.f, true))
	{
		const TArray<FMast>& Row = bNew ? ModernPosts : LampPosts; Mood(M, M->GetMaterialIndex(TEXT("Laternenlicht")));
		for (int32 I = 0; I < Row.Num(); ++I) { FLoose L; L.Kit = bNew ? -2 : -1; L.Part = M; L.Index = I; L.Wall = Solid; L.WallIndex = Row[I].Post; L.Where = Row[I].At; L.WallAt = FTransform(FRotator::ZeroRotator, L.Where.GetLocation() + FVector(0, 0, 150), FVector(.3f, .3f, 3.f)); L.Spot = Row[I].Spot; L.Candela = Spots[L.Spot].Candela; Looses.Add(L); }
	}
	// Zebrastreifen und Haltelinien an jeder Ampel, genau dort, wo die Leute hinueber gehen. Dahinter der Mast: rechts hinter der Kreuzung, damit man ihn auch an der Linie noch sieht.
	namespace Fl = calloway::fluss; TArray<FTransform> SignalRow[2]; TArray<int32> SignalPosts[2];
	for (int32 K = 0; K < static_cast<int32>(Nodes.size()); ++K) if (Fl::Ampel(K)) for (int32 Arm = 0; Arm < static_cast<int32>(Nodes[static_cast<size_t>(K)].Arme.size()); ++Arm)
	{
		const std::vector<int>& Arms = Nodes[static_cast<size_t>(K)].Arme; const Ne::FStrasse& G = Streets[static_cast<size_t>(Arms[static_cast<size_t>(Arm)])]; if (!Fl::Faehrt(G)) continue;
		const Fl::FHalt H = Fl::Halt(K, Arm); const FVector V(H.V.X, H.V.Y, 0), Right(-V.Y, V.X, 0), Line = FromCore(H.P) + FVector(0, 0, 2.5f); const float Half = G.Halb * 100.f; const FQuat Turn = V.Rotation().Quaternion();
		Lines->AddInstance(FTransform(Turn, Line + Right * (Half * .5f), FVector(.36f, Half * .0094f, .02f)));
		if (!Cobbled(Arms[static_cast<size_t>(Arm)])) { const FVector Mid = Line + V * ((Fl::kLinie - Fl::kUeberweg) * 100.f); const int32 N = FMath::Max(2, FMath::RoundToInt(Half * 2.f / 145.f)); for (int32 I = 0; I < N; ++I) Lines->AddInstance(FTransform(Turn, Mid + Right * (((I + .5f) / N * 2.f - 1.f) * Half), FVector(2.7f, .62f, .02f))); }
		// Der Arm gegenueber, wenn es einen gibt. Sonst steht der Mast auf dem Gehweg geradeaus.
		int32 Over = -1; float Best = .72f, Broad = G.Halb; for (int32 J = 0; J < static_cast<int32>(Arms.size()); ++J) if (J != Arm) { const Fl::FHalt O = Fl::Halt(K, J); const float Dot = -(O.V.X * H.V.X + O.V.Y * H.V.Y); Broad = FMath::Max(Broad, Streets[static_cast<size_t>(Arms[static_cast<size_t>(J)])].Halb); if (Dot > Best) { Best = Dot; Over = J; } }
		FVector Foot = FromCore(Nodes[static_cast<size_t>(K)].P) + V * (Broad * 100.f + 70.f) + Right * 130.f; if (Over >= 0) { const Fl::FHalt O = Fl::Halt(K, Over); const FVector Out(-O.V.X, -O.V.Y, 0); Foot = FromCore(O.P) - Out * (Fl::kLinie * 100.f - 45.f) + FVector(-Out.Y, Out.X, 0) * (Streets[static_cast<size_t>(Arms[static_cast<size_t>(Over)])].Halb * 100.f + 62.f); }
		Foot.Z = Paved(Foot); if (Foot.Z < 1.f) { Foot = FromCore(H.P) + V * 60.f + Right * (Half + 62.f); Foot.Z = Paved(Foot); } // drueben ist kein Gehweg: dann gleich vorn an der Linie
		const auto OnWalk = [](const FVector& At) { return Ne::AufBelag(ToCore(At)) && !Ne::AufFahrbahn(ToCore(At), .05f); }; if (!OnWalk(Foot)) for (int32 I = 1; I <= 32; ++I) { const float A = I * .785398f, Away = 80.f * ((I + 7) / 8); const FVector To = Foot + FVector(FMath::Cos(A) * Away, FMath::Sin(A) * Away, 0); if (OnWalk(To)) { Foot = To; Foot.Z = Paved(Foot); break; } } // nie auf der Fahrbahn
		const int32 Group = Fl::Gruppe(K, Arm) ? 1 : 0; SignalRow[Group].Add(FTransform(FRotator(0, V.Rotation().Yaw - 90., 0), Foot)); SignalPosts[Group].Add(Solid->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 150), FVector(.28f, .28f, 3.f))));
	}
	if (UCallowayInstance::Model(TEXT("SM_Ampel"))) for (int32 Group = 0; Group < 2; ++Group)
	{
		const TArray<FTransform>& Row = SignalRow[Group]; const TArray<int32>& Posts = SignalPosts[Group];
		UInstancedStaticMeshComponent* M = Swarm(TEXT("SM_Ampel"), Row, Kits[KAmpel].Cull, true); if (!M) break;
		for (const TCHAR* Slot : {TEXT("Ampelrot"), TEXT("Ampelgelb"), TEXT("Ampelgruen")})
		{
			const int32 At = M->GetMaterialIndex(Slot); UMaterialInstanceDynamic* Glow = At >= 0 && M->GetMaterial(At) ? UMaterialInstanceDynamic::Create(M->GetMaterial(At), this) : nullptr;
			if (Glow) M->SetMaterial(At, Glow); Signals.Add(Glow);
		}
		for (int32 I = 0; I < Row.Num(); ++I) { FLoose L; L.Kit = KAmpel; L.Part = M; L.Index = I; L.Wall = Solid; L.WallIndex = Posts[I]; L.Where = Row[I]; L.WallAt = FTransform(FRotator::ZeroRotator, L.Where.GetLocation() + FVector(0, 0, 150), FVector(.28f, .28f, 3.f)); Looses.Add(L); }
	}
	for (const FParkCar& C : ParkCars) { UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Lack")), this); if (M) M->SetVectorParameterValue(TEXT("Color"), C.Color); ParkedPaint.Add(M); }
	// Regen: drei unsichtbare Zylinder um die Kamera, die Faeden zeichnet das Material M_Regen
	Rain = Batch(TEXT("Cylinder"), TEXT("M_Regen"), false, false); Mood(Rain);
	for (const float Radius : {2.2f, 6.f, 14.f}) Rain->AddInstance(FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(Radius * 2, Radius * 2, Radius * 4.2f)));
	Finish(Windows, TEXT("M_Auslage")); Finish(Signs, TEXT("M_Schild"));
	SetWorld(calloway::Welt(calloway::kErsteStunde), 0.f, true);
}

void ACallowayCity::ShowGraves(bool bThorn, bool bMine) { if (ThornStone) ThornStone->SetVisibility(bThorn); if (OwnStone) OwnStone->SetVisibility(bMine); }
void ACallowayCity::Indoors(bool bOn, bool bView)
{
	bIndoors = bOn; bIndoorView = bOn && bView; NextWorld = 0.f; if (!bOn) ViewMoods.Reset(); for (USceneComponent* C : {static_cast<USceneComponent*>(Moon.Get()), static_cast<USceneComponent*>(Skyglow.Get()), static_cast<USceneComponent*>(Fill.Get()), static_cast<USceneComponent*>(Sky.Get()), static_cast<USceneComponent*>(Dome.Get())}) if (C) C->SetVisibility(!bOn || bView);
	if (Rain) Rain->SetVisibility(!bOn && !bShelter && World0.Regen > .02f);
}

// ---------------------------------------------------------------- Die eigene Strasse vor den Scheiben
bool ACallowayCity::Backdrop(const calloway::orte::FHaus& House, const FTransform& There, AActor& Host)
{
	const FTransform* Found = Homes ? Homes->Stands(House) : nullptr; if (!Found) return false;
	const FTransform Here = *Found; constexpr double Wide = 30000., Small = 9000.; ViewMoods.Reset();
	const auto Over = [&](const FTransform& Real) { return Real.GetRelativeTransform(Here) * There; };
	/** Wie weit die Mitte dieses Modells von ihm weg liegen kann. */
	const auto Reach = [](const UStaticMesh& Form, const FVector& Big) { const FBox B = Form.GetBoundingBox(); return (B.GetCenter().Size2D() + B.GetExtent().Size2D()) * FMath::Max(FMath::Abs(Big.X), FMath::Abs(Big.Y)); };
	const auto Seen = [&](const FVector& World, double Size) { return FVector::Dist2D(World, Here.GetLocation()) - Size < (Size < 150. ? Small : Wide); };
	const auto Dress = [](UStaticMeshComponent& To, AActor& On, const UStaticMeshComponent& From) { To.SetMobility(EComponentMobility::Movable); To.SetupAttachment(On.GetRootComponent()); To.SetStaticMesh(From.GetStaticMesh()); To.SetCollisionProfileName(TEXT("NoCollision")); To.SetCastShadow(From.CastShadow); for (int32 K = 0; K < From.GetNumMaterials(); ++K) To.SetMaterial(K, From.GetMaterial(K)); };
	// Muster an Fassaden und Daechern rechnen mit dem Plan des Hauses. Hier oben stehen sie gedreht und hoeher, das gleichen vier Zahlen und die Hebung aus.
	const FTransform Move = Over(FTransform(FRotator::ZeroRotator, FVector::ZeroVector)); const FVector Shift = Move.GetLocation(); const double Turn = FMath::DegreesToRadians(Move.GetRotation().Rotator().Yaw);
	for (AActor* Whose : {static_cast<AActor*>(this), static_cast<AActor*>(Homes.Get())})
	{
		TArray<UStaticMeshComponent*> Parts; Whose->GetComponents(Parts); for (const UStaticMeshComponent* From : Parts)
		{
			if (!From || !From->IsVisible() || !From->GetStaticMesh() || From == Rain.Get() || From == Dome.Get() || From->MinDrawDistance > 0.f) continue;
			const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(From);
			if (!Many)
			{	// ganze Haeuser und Tueren. Das eigene Haus steht hier schon.
				const FTransform At = From->GetComponentTransform(); const FVector P = Here.InverseTransformPosition(At.GetLocation()); if (FMath::Abs(P.X) < House.Breit * .5f + 60.f && P.Y > -House.Vor - 60.f && P.Y < House.Tief + 60.f) continue;
				if (!Seen(At.GetLocation(), Reach(*From->GetStaticMesh(), At.GetScale3D()))) continue;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(&Host); Dress(*C, Host, *From); C->RegisterComponent(); C->SetWorldTransform(Over(At)); continue;
			}
			TArray<FTransform> Rows; TArray<int32> Which; const double One = Reach(*From->GetStaticMesh(), FVector(1.));
			for (int32 I = 0; I < Many->GetInstanceCount(); ++I) { FTransform At; if (!Many->GetInstanceTransform(I, At, true)) continue; const FVector Big = At.GetScale3D(); const double Size = One * FMath::Max(FMath::Abs(Big.X), FMath::Abs(Big.Y)); if (Size > 1. && Seen(At.GetLocation(), Size)) { Rows.Add(Over(At)); Which.Add(I); } }
			if (Rows.Num() == 0) continue;
			UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(&Host); Dress(*C, Host, *From); const int32 Floats = Many->NumCustomDataFloats; const bool bHome = Floats == 4 && Many->PerInstanceSMCustomData.Num() >= Many->GetInstanceCount() * 4;
			if (Floats > 0) C->SetNumCustomDataFloats(Floats);
			C->RegisterComponent(); C->AddInstances(Rows, false, true);
			for (int32 N = 0; N < Which.Num() && Many->PerInstanceSMCustomData.Num() >= Many->GetInstanceCount() * Floats; ++N)
			{
				const int32 First = Which[N] * Floats; if (!bHome) { for (int32 K = 0; K < Floats; ++K) C->SetCustomDataValue(N, K, Many->PerInstanceSMCustomData[First + K], false); continue; }
				const float* V = &Many->PerInstanceSMCustomData[First]; const double A = FMath::Atan2(static_cast<double>(V[1]), static_cast<double>(V[0])) + Turn, Co = FMath::Cos(A), Si = FMath::Sin(A);
				const double Out[] = {Co, Si, V[2] - (Co * Shift.X + Si * Shift.Y), V[3] - (Co * Shift.Y - Si * Shift.X)}; for (int32 K = 0; K < 4; ++K) C->SetCustomDataValue(N, K, static_cast<float>(Out[K]), false);
			}
			if (Floats > 0) C->MarkRenderStateDirty();
			if (bHome) for (int32 K = 0; K < From->GetNumMaterials(); ++K)
			{
				UMaterialInterface* Base = From->GetMaterial(K); UMaterialInstanceDynamic* Was = Cast<UMaterialInstanceDynamic>(Base); UMaterialInstanceDynamic* M = Base ? UMaterialInstanceDynamic::Create(Was ? Was->Parent.Get() : Base, &Host) : nullptr; if (!M) continue;
				if (Was) M->CopyParameterOverrides(Was); M->SetScalarParameterValue(TEXT("Hebung"), static_cast<float>(Shift.Z)); C->SetMaterial(K, M); if (Was) ViewMoods.Add(M);
			}
		}
	}
	// Boden, Strassen, Schaufenster und Leuchtschilder: aus den grossen Netzen nur das Stueck ringsum
	TArray<UProceduralMeshComponent*> Nets; GetComponents(Nets); const FVector Mid = Here.GetLocation();
	for (UProceduralMeshComponent* From : Nets) if (From && From->IsVisible()) for (int32 K = 0; K < From->GetNumSections(); ++K)
	{
		const FProcMeshSection* Net = From->GetProcMeshSection(K); if (!Net) continue; const FTransform At = From->GetComponentTransform(); const FTransform To = Over(At); const FVector Low = At.InverseTransformPosition(Mid);
		TMap<int32, int32> New; TArray<FVector> Points, Normals; TArray<int32> Corners; TArray<FVector2D> Uv, UvA, UvB, UvC; TArray<FColor> Tint;
		for (int32 I = 0; I + 2 < Net->ProcIndexBuffer.Num(); I += 3)
		{
			FVector2D Min(1e12, 1e12), Max(-1e12, -1e12); int32 Ids[3]; for (int32 J = 0; J < 3; ++J) { Ids[J] = static_cast<int32>(Net->ProcIndexBuffer[I + J]); const FVector& P = Net->ProcVertexBuffer[Ids[J]].Position; Min.X = FMath::Min(Min.X, P.X); Min.Y = FMath::Min(Min.Y, P.Y); Max.X = FMath::Max(Max.X, P.X); Max.Y = FMath::Max(Max.Y, P.Y); }
			if (Min.X > Low.X + Wide || Max.X < Low.X - Wide || Min.Y > Low.Y + Wide || Max.Y < Low.Y - Wide) continue;
			for (const int32 Id : Ids)
			{
				const int32* Has = New.Find(Id); if (Has) { Corners.Add(*Has); continue; }
				const FProcMeshVertex& V = Net->ProcVertexBuffer[Id]; New.Add(Id, Points.Num()); Corners.Add(Points.Num()); Points.Add(V.Position); Normals.Add(V.Normal); Uv.Add(V.UV0); UvA.Add(V.UV1); UvB.Add(V.UV2); UvC.Add(V.UV3); Tint.Add(V.Color);
			}
		}
		if (Corners.Num() == 0) continue;
		UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(&Host); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Host.GetRootComponent()); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(From->CastShadow); C->RegisterComponent(); C->SetWorldTransform(To);
		C->CreateMeshSection(0, Points, Corners, Normals, Uv, UvA, UvB, UvC, Tint, TArray<FProcMeshTangent>(), false); C->SetMaterial(0, From->GetMaterial(K));
	}
	// Die Laternen und Schilder vor der Tuer geben auch hier Licht
	TArray<TPair<double, int32>> Near; for (int32 I = 0; I < Spots.Num(); ++I) if (const double D = FVector::Dist(Spots[I].At, Mid); D < 6000.) Near.Emplace(D, I);
	Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
	for (int32 I = 0; I < FMath::Min(14, Near.Num()); ++I)
	{
		const FSpot& S = Spots[Near[I].Value]; UPointLightComponent* L = NewObject<UPointLightComponent>(&Host); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Host.GetRootComponent()); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = S.Candela * FMath::Max(Lamps, .03f); L->LightColor = S.Color.ToFColor(true);
		L->AttenuationRadius = S.Radius; L->SourceRadius = 14.f; L->CastShadows = false; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(There.TransformPosition(Here.InverseTransformPosition(S.At)));
	}
	return true;
}

// ---------------------------------------------------------------- Laeden zum Hineingehen
UStaticMeshComponent* ACallowayCity::ShopPart(const TCHAR* Model, const FTransform& Where, bool bShadow)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetStaticMesh(UCallowayInstance::Model(Model)); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(bShadow);
	C->SetCullDistance(60000.f); C->RegisterComponent(); C->SetWorldTransform(Where); return C;
}
/** Setzt Raum, Glasfront und Tuer in das Haus und schneidet es dafuer im Erdgeschoss auf. false: kein Laden zum Hineingehen, oder die Modelle fehlen noch. */
bool ACallowayCity::CarveShop(int32 Shop, const FVector& Foot, int32 Piece, UInstancedStaticMeshComponent* Barrier)
{
	namespace La = calloway::laden; const calloway::EShop Kind = calloway::Shops()[static_cast<size_t>(Shop)].Kind;
	if (!La::Begehbar(Kind) || !Pieces.IsValidIndex(Piece) || !UCallowayInstance::Model(TEXT("SM_Laden_Schale")) || !UCallowayInstance::Model(TEXT("SM_Laden_Front")) || !UCallowayInstance::Model(TEXT("SM_Laden_Tuer"))) return false;
	FShopRoom Room; Room.Shop = Shop; Room.Plan = Foot; Room.Mass = Stretch(ToWorld(Foot)); Room.At = Bent(FTransform(FRotator::ZeroRotator, Foot), false);
	const std::vector<calloway::FTeil> Rest = La::Aussparung(Pieces[Piece], static_cast<float>(Foot.X), Room.Mass, static_cast<float>(Foot.Z)); if (Rest.empty()) return false;
	Pieces[Piece] = Rest[0]; for (size_t I = 1; I < Rest.size(); ++I) Pieces.Add(Rest[I]);
	for (const La::FKasten& K : La::Front()) Barrier->AddInstance(FTransform(Room.At.GetRotation(), Room.At.TransformPosition(FVector(K.X0 + K.X1, K.Y0 + K.Y1, K.Z0 + K.Z1) * .5), FVector(K.X1 - K.X0, K.Y1 - K.Y0, K.Z1 - K.Z0) / 100.));
	// Waende, Sockel und Boden je nach Art des Ladens
	const La::FAussehen Style = La::Aussehen(Kind); UStaticMeshComponent* Shell = ShopPart(TEXT("SM_Laden_Schale"), Room.At, false); struct FSwap { const TCHAR* Slot; const char* To; };
	for (const FSwap& W : {FSwap{TEXT("Tapete"), Style.Wand}, FSwap{TEXT("Taefelholz"), Style.Sockel}, FSwap{TEXT("Dielen"), Style.Boden}}) if (const int32 At = Shell->GetMaterialIndex(W.Slot); At >= 0) Shell->SetMaterial(At, UCallowayInstance::Material(*(FString(TEXT("M_")) + UStr(W.To))));
	ShopPart(TEXT("SM_Laden_Front"), Room.At, true); Room.Leaf = ShopLeaves.Num(); for (int32 I = 0; I < 2; ++I) ShopLeaves.Add(ShopPart(TEXT("SM_Laden_Tuer"), Room.At, false));
	// Unsichtbarer Riegel fuer die geschlossene Tuer
	UStaticMeshComponent* Bolt = ShopPart(TEXT("SM_Laden_Tuer"), FTransform(Room.At.GetRotation(), Room.At.TransformPosition(FVector(0, -18, La::kTuerHoch * .5)), FVector(La::kTuerHalb * .02, .24, La::kTuerHoch * .01)), false); Bolt->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cube"))); Bolt->SetVisibility(false); ShopLeaves.Add(Bolt);
	ShopRooms.Add(Room); SwingDoor(Shop, 0., 0., false); return true;
}
/** Stellt ein eigenes Haus (Core/CallowayOrte.h) auf das Grundstueck und haengt Laden, Club und Versteck an seine Tuer. false: Es gibt keins, oder die Modelle fehlen noch. */
bool ACallowayCity::Settle(const calloway::orte::FHaus* H, int32 X, int32 Y)
{
	namespace Oh = calloway::orte; if (!Homes || !ACallowayHaeuser::Has(H)) return false;
	const FVector Foot = FromCore(Oh::Tuerpunkt(*H, X, Y)) + FVector(0, 0, Oh::Bodenhoehe(*H)); const FTransform At = Bent(FTransform(FRotator::ZeroRotator, Foot), false); Homes->Place(*H, At);
	static const FLinearColor Tones[] = {{1.f, .72f, .44f}, {1.f, .60f, .26f}, {1.f, .92f, .80f}, {.74f, .86f, 1.f}, {1.f, .10f, .07f}, {.12f, .30f, 1.f}, {.18f, 1.f, .42f}, {1.f, .16f, .55f}, {.52f, .20f, 1.f}, {.10f, .85f, .85f}, {1.f, .38f, .08f}};
	// Zusammen hoechstens so hell, dass eine weisse Wand noch Zeichnung hat
	float Sum = 0.f; for (const Oh::FLampe& L : H->Lampen) if (L.bAussen) Sum += L.Kraft; const float Even = 58.f * FMath::Min(1.f, 2.6f / FMath::Max(Sum, .1f));
	for (const Oh::FLampe& L : H->Lampen) if (L.bAussen) Spots.Add({At.TransformPosition(FVector(L.X, L.Y, L.Z)), Tones[FMath::Clamp(L.Farbe, 0, 10)], Even * L.Kraft, 1000.f});
	const FVector Door = At.TransformPosition(FVector(0, -100, 0)), Beside = At.TransformPosition(FVector(-260, -110, 0));
	for (size_t I = 0; I < calloway::Shops().size(); ++I) if (const calloway::FShop& S = calloway::Shops()[I]; Oh::HausVon(S) == H && S.CellX == X && S.CellY == Y)
	{
		OwnDoors.Add(static_cast<int32>(I), Door); if (!H->bBegehbar) continue;
		FShopRoom Room; Room.Shop = static_cast<int32>(I); Room.Plan = Foot; Room.At = At; Room.Home = H; ShopRooms.Add(Room);
	}
	for (size_t I = 0; I < calloway::Estates().size(); ++I) if (calloway::Estates()[I].CellX == X && calloway::Estates()[I].CellY == Y) OwnDoors.Add(1000 + static_cast<int32>(I), Door);
	for (size_t I = 0; I < calloway::Hideouts().size(); ++I) if (const calloway::FLocation& L = calloway::Locations()[static_cast<size_t>(calloway::Hideouts()[I].Location)]; L.CellX == X && L.CellY == Y) OwnDoors.Add(2000 + static_cast<int32>(I), Beside);
	return true;
}
const ACallowayCity::FShopRoom* ACallowayCity::ShopRoom(int32 Shop) const { for (const FShopRoom& R : ShopRooms) if (R.Shop == Shop) return &R; return nullptr; }
FTransform ACallowayCity::ShopFrame(int32 Shop) const { const FShopRoom* R = ShopRoom(Shop); return R ? R->At : FTransform(Facing(ShopPoint(Shop), 0.f), ShopPoint(Shop)); }
bool ACallowayCity::AtShop(const FVector& Plan) const { for (const FShopRoom& R : ShopRooms) if (FMath::Abs(R.Plan.X - Plan.X) * R.Mass < calloway::laden::kFrontHalb + 100.f && FMath::Abs(R.Plan.Y - Plan.Y) < 60.) return true; return false; }
void ACallowayCity::SwingDoor(int32 Shop, double Left, double Right, bool bShut)
{
	const FShopRoom* R = ShopRoom(Shop); if (!R || R->Leaf < 0 || !ShopLeaves.IsValidIndex(R->Leaf + 2)) return;
	for (int32 I = 0; I < 2; ++I) { const double Turn = FMath::RadiansToDegrees(I ? Right : Left); ShopLeaves[R->Leaf + I]->SetWorldTransform(FTransform(FRotator(0, I ? 180.0 - Turn : Turn, 0), FVector(I ? calloway::laden::kTuerHalb : -calloway::laden::kTuerHalb, -18, 0)) * R->At); }
	ShopLeaves[R->Leaf + 2]->SetCollisionProfileName(bShut ? TEXT("BlockAll") : TEXT("NoCollision"));
}
/** Die Kamera steht unter einem Dach: kein Regen im Bild, der Himmel draussen bleibt, wie er ist. */
void ACallowayCity::Shelter(bool bOn) { if (bOn == bShelter) return; bShelter = bOn; if (Rain) Rain->SetVisibility(!bIndoors && !bShelter && World0.Regen > .02f); }

// ---------------------------------------------------------------- Himmel, Tageszeit und Wetter
UMaterialInstanceDynamic* ACallowayCity::Mood(UPrimitiveComponent* Of, int32 Slot)
{
	UMaterialInterface* Base = Of && Slot >= 0 ? Of->GetMaterial(Slot) : nullptr; if (!Base) return nullptr;
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this); if (M) { Of->SetMaterial(Slot, M); Moods.Add(M); }
	return M;
}
void ACallowayCity::SetWorld(const calloway::FWelt& In, float Blitz, bool bNow)
{
	World0 = In; const float Day = bIndoorView ? In.Tag * .45f : bIndoors ? 0.f : In.Tag, /* wer drinnen am Fenster steht, sieht draussen heller */ T = GetWorld()->GetTimeSeconds(); const bool bFlash = Blitz > .001f || LastFlash > .001f; const auto Tone = [](const calloway::FTon& C) { return FLinearColor(C.R, C.G, C.B); };
	// Helligkeit im Schatten: nachts ein Hauch, am Tag so viel, wie ein heller Himmel gibt. Wolken nehmen der Sonne Kraft, dem Himmel kaum.
	const float Glow0 = .38f * (1.f - In.Tag) + 1.6f * In.Tag;
	if (bFlash) { Skyglow->SetIntensity(Glow0 + 9.f * Blitz); LastFlash = Blitz; }
	if (T < NextWorld && !bNow) { if (bFlash) for (UMaterialInstanceDynamic* M : Moods) if (M) M->SetScalarParameterValue(TEXT("Blitz"), Blitz); return; }
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Welt); const bool bFresh = NextWorld <= 0.f; NextWorld = T + .5f; Lamps = In.Laternen; Skyglow->SetIntensity(Glow0 + 9.f * Blitz);
	// Richtung zur Sonne und zum Mond: genau gegen die Laufrichtung ihres Lichts
	const auto Toward = [](float High, float Yaw) { const FVector D = -FRotator(-High, Yaw, 0.f).Vector(); return FLinearColor(D.X, D.Y, D.Z); };
	const FLinearColor Light = Tone(In.LichtTon); if (bNow || FMath::Abs(In.Hoch - SunHigh) + FMath::Abs(FRotator::NormalizeAxis(In.Seit - SunSide)) > .5f) { SunHigh = In.Hoch; SunSide = In.Seit; Moon->SetWorldRotation(FRotator(-In.Hoch, In.Seit, 0.f)); } /* jede Drehung laesst Unreal alle Schatten neu rechnen, deshalb nur alle paar Sekunden ein Stueck */ Moon->SetIntensity(In.LichtStark); Moon->SetLightColor(Light);
	const FLinearColor Shade = FMath::Lerp(FLinearColor(.10f, .22f, .84f), FLinearColor(.74f, .82f, 1.f), In.Tag); Skyglow->SetLightColor(Shade); Fill->SetLightColor(Shade);
	Skyglow->SetWorldRotation(FRotator(-FMath::Lerp(55.f, 38.f, In.Tag), In.Tag > .02f ? In.Seit + 138.f : -130.f, 0.f)); Fill->SetWorldRotation(FRotator(-24.f, In.Seit - 112.f, 0.f)); Fill->SetIntensity(1.3f * In.Tag); Fill->SetVisibility((!bIndoors || bIndoorView) && In.Tag > .02f);
	Sky->SetIntensity(FMath::Lerp(1.2f, 2.f, Day)); Sky->SetLowerHemisphereColor(Tone(In.Horizont) * (.30f * Day));
	const FLinearColor Glare = In.bSonne ? Light * (In.LichtStark / 7.5f) : FLinearColor(0.f, 0.f, 0.f);
	struct FSet { const TCHAR* Name; float Value; }; const FSet Values[] = {{TEXT("Feucht"), In.Nass}, {TEXT("Regen"), In.Regen}, {TEXT("Menge"), In.Regen}, {TEXT("Licht"), In.Fenster}, {TEXT("Lampen"), In.Laternen}, {TEXT("Hell"), FMath::Max(In.Laternen, .04f)},
		{TEXT("Phase"), In.MondPhase}, {TEXT("Wolken"), In.Wolken}, {TEXT("Sterne"), In.Sterne}, {TEXT("Tag"), In.Tag}, {TEXT("Blitz"), Blitz}, {TEXT("Dunst"), In.Nebel}};
	// Nur was sich sichtbar geaendert hat, und nur dann alle Materialien anfassen
	const int32 Many = Moods.Num() + ViewMoods.Num(); const bool bAll = bNow || bFresh || Many != MoodCount; MoodCount = Many; static_assert(UE_ARRAY_COUNT(Values) == UE_ARRAY_COUNT(MoodWas));
	for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(Values)); ++I) if (bAll || FMath::Abs(Values[I].Value - MoodWas[I]) > .004f)
	{
		MoodWas[I] = Values[I].Value; for (const TArray<TObjectPtr<UMaterialInstanceDynamic>>* Row : {&Moods, &ViewMoods}) for (UMaterialInstanceDynamic* M : *Row) if (M) M->SetScalarParameterValue(Values[I].Name, Values[I].Value);
	}
	if (UMaterialInstanceDynamic* M = Dome ? Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0)) : nullptr)
	{
		M->SetVectorParameterValue(TEXT("Zenit"), Tone(In.Zenit)); M->SetVectorParameterValue(TEXT("Horizont"), Tone(In.Horizont)); M->SetVectorParameterValue(TEXT("SonneFa"), Glare);
		M->SetVectorParameterValue(TEXT("Sonne"), Toward(In.SonneHoch, In.SonneSeit)); M->SetVectorParameterValue(TEXT("Mond"), Toward(In.MondHoch, In.MondSeit));
	}
	// Nebel: klare Luft laesst die andere Uferseite sehen, bei Regen verschwindet sie im Dunst
	Fog->SetFogInscatteringColor(Tone(In.Horizont)); Fog->SetFogDensity(FMath::Lerp(FMath::Lerp(.0045f, .003f, Day), .028f, FMath::Clamp(FMath::Max(In.Regen * 1.33f, In.Wolken * .22f), 0.f, 1.f)) + .055f * In.Nebel * In.Nebel); Fog->SetVolumetricFogExtinctionScale(FMath::Lerp(1.4f, .7f, Day));
	FPostProcessSettings& P = Look->Settings; P.AutoExposureMinBrightness = FMath::Lerp(-.6f, 1.8f, Day); P.AutoExposureMaxBrightness = FMath::Lerp(2.f, 3.4f, Day); P.AutoExposureBias = FMath::Lerp(-.4f, .62f, Day);
	P.ColorGainShadows = FVector4(FMath::Lerp(.88f, 1.f, Day), FMath::Lerp(.97f, .99f, Day), FMath::Lerp(1.16f, 1.02f, Day), 1.f);
	const float Rich = FMath::Lerp(1.10f, 1.15f, Day); P.ColorSaturation = FVector4(Rich, Rich, Rich, 1.f); P.ColorGainHighlights = FVector4(FMath::Lerp(1.02f, 1.04f, Day), 1.f, FMath::Lerp(.98f, .96f, Day), 1.f); // kraeftigere Farben, Sonne etwas waermer
	const float Hard = FMath::Lerp(1.06f, 1.02f, Day); P.ColorContrast = FVector4(Hard, Hard, Hard, 1.f);
	if (Rain) Rain->SetVisibility(!bIndoors && !bShelter && In.Regen > .02f);
	// Das Umgebungslicht nimmt der Himmel selbst auf. Das kostet, deshalb nur wenn sich sichtbar etwas geaendert hat.
	const float Key = In.Tag * 3.f + In.Wolken + In.Nebel; if (bNow || (T > NextSky && FMath::Abs(Key - SkyKey) > .06f)) { NextSky = T + (bNow ? 1.5f : 20.f); SkyKey = bNow ? -9.f : Key; Sky->RecaptureSky(); } // nach einem harten Wechsel gleich noch einmal, dann ist die Kuppel sicher schon neu gezeichnet
}
void ACallowayCity::BuildPieces(int32 OnPlan)
{
	// Je Wandart ein Stapel mit eigenem Farbton, damit nicht ein Haus wie das andere aussieht
	UInstancedStaticMeshComponent* Walls[calloway::kWandarten] = {}; const TCHAR* const Fronts[] = {TEXT("M_FassadeA"), TEXT("M_FassadeB"), TEXT("M_FassadeC"), TEXT("M_FassadeD"), TEXT("M_FassadeE"), TEXT("M_FassadeF")};
	for (int32 I = 0; I < calloway::kWandarten; ++I)
	{
		const calloway::FWandart& A = calloway::Wandart(I); Walls[I] = Batch(TEXT("Cube"), Fronts[A.Stoff - 'A'], true, true);
		if (UMaterialInstanceDynamic* M = Mood(Walls[I])) M->SetVectorParameterValue(TEXT("Ton"), FLinearColor(A.R, A.G, A.B));
	}
	UInstancedStaticMeshComponent* Stone = Batch(TEXT("Cube"), TEXT("M_Stein"), false, true); UInstancedStaticMeshComponent* Round = Batch(TEXT("Cylinder"), TEXT("M_Stein"), true, true); UInstancedStaticMeshComponent* Red = Batch(TEXT("Sphere"), TEXT("M_Warnlicht"), false, false);
	// Bruecke und Werke: Stahl in Rostrot, dunklem Eisen oder Gelaendergruen (Art 0, 1, 2), Beton, Baken, Bauzaun
	UInstancedStaticMeshComponent* Steel[3] = {Batch(TEXT("Cube"), TEXT("M_Brueckenstahl"), true, true), Batch(TEXT("Cube"), TEXT("M_Metall"), true, true), Batch(TEXT("Cube"), TEXT("M_Gelaender"), false, false)}; UInstancedStaticMeshComponent* Pipe[3] = {Batch(TEXT("Cylinder"), TEXT("M_Brueckenstahl"), true, true), Batch(TEXT("Cylinder"), TEXT("M_Metall"), true, true), Batch(TEXT("Cylinder"), TEXT("M_Gelaender"), false, true)};
	Mood(Steel[0]); Mood(Pipe[0]); UInstancedStaticMeshComponent* Concrete = Batch(TEXT("Cube"), TEXT("M_Beton"), true, true); UInstancedStaticMeshComponent* Bar = Batch(TEXT("Cube"), TEXT("M_Bake"), true, true); UInstancedStaticMeshComponent* Planks = Batch(TEXT("Cube"), TEXT("M_Holz"), true, true);
	UInstancedStaticMeshComponent* Beacon = Batch(TEXT("Sphere"), TEXT("M_LampeWarm"), false, false); Mood(Beacon); UInstancedStaticMeshComponent* Iron = Batch(TEXT("Cube"), TEXT("M_Metall"), false, false);
	// Fenster, Ziegel und Quader malen die Materialien nach dem Plan des Hauses: vier Zahlen je Stueck fuehren vom echten Ort dorthin (HER in calloway_shader.py)
	TArray<FHome> WallHome[calloway::kWandarten], StoneHome, RoofHome[6]; const auto Home = [this, OnPlan](int32 I) { if (I >= OnPlan) return FHome{{1.f, 0.f, 0.f, 0.f}}; const calloway::FTeil& T = Pieces[I]; const calloway::FLage L = calloway::Lage({T.X * .01f, T.Y * .01f}); const double A = FMath::DegreesToRadians(static_cast<double>(L.Dreh)), Co = FMath::Cos(A), Si = FMath::Sin(A), WX = L.Ort.X * 100.0, WY = L.Ort.Y * 100.0; return FHome{{static_cast<float>(Co), static_cast<float>(Si), static_cast<float>(T.X - (Co * WX + Si * WY)), static_cast<float>(T.Y - (Co * WY - Si * WX))}}; };
	const auto Dress = [](UInstancedStaticMeshComponent* To, const TArray<FHome>& Of) { if (!To || Of.Num() == 0) return; To->SetNumCustomDataFloats(4); for (int32 I = 0; I < Of.Num(); ++I) for (int32 K = 0; K < 4; ++K) To->SetCustomDataValue(I, K, Of[I].V[K], false); To->MarkRenderStateDirty(); };
	UInstancedStaticMeshComponent* Firm = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Firm->SetVisibility(false); // haelt auf, was nur gemalt ist: Steinbloecke, Masten und Sockel in Koerperhoehe
	TArray<FTransform> Sights[calloway::kOrtmodelle], Smoke; constexpr int32 FirstSight = static_cast<int32>(calloway::ETeil::Hochofen);
	TArray<FTransform> Roofs[6]; constexpr int32 FirstRoof = static_cast<int32>(calloway::ETeil::Sattel);
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		const calloway::FTeil& T = Pieces[I]; const auto Place = [I, OnPlan](const FTransform& At) { return I < OnPlan ? Bent(At, true) : At; };
		if (const int32 Kind = static_cast<int32>(T.Form) - FirstRoof; Kind >= 0 && Kind < 6) { Roofs[Kind].Add(Place(FTransform(FRotator(0, T.Dreh, 0), FVector(T.X, T.Y, T.Z), FVector(T.W, T.D, T.H) / 100.f))); RoofHome[Kind].Add(Home(I)); continue; }
		if (const int32 Kind = static_cast<int32>(T.Form) - FirstSight; Kind >= 0 && Kind < calloway::kOrtmodelle) { Sights[Kind].Add(Place(FTransform(FRotator(0, T.Dreh, 0), FVector(T.X, T.Y, T.Z), FVector(T.W, T.D, T.H) / 100.f))); continue; }
		if (T.Form == calloway::ETeil::Dampf) { Smoke.Add(Place(FTransform(FRotator::ZeroRotator, FVector(T.X, T.Y, T.Z + T.H * .5f), FVector(T.W, T.D, T.H) / 100.f))); continue; }
		UInstancedStaticMeshComponent* To = Stone;
		switch (T.Form)
		{
		case calloway::ETeil::Wand: To = Walls[T.Art]; WallHome[T.Art].Add(Home(I)); break;
		case calloway::ETeil::Rund: To = Round; break;
		case calloway::ETeil::Rotlicht: To = Red; break;
		case calloway::ETeil::Lampe: To = Beacon; break;
		case calloway::ETeil::FernStein: To = Iron; break;
		case calloway::ETeil::Rohr: To = Pipe[T.Art % 3]; break;
		case calloway::ETeil::Stahl: To = Steel[T.Art % 3]; break;
		case calloway::ETeil::Beton: To = Concrete; break;
		case calloway::ETeil::Bake: To = Bar; break;
		case calloway::ETeil::Holz: To = Planks; break;
		default: break;
		}
		if (To == Stone) StoneHome.Add(Home(I));
		const FTransform Where = Place(FTransform(FRotator(T.Neigung, T.Dreh, 0), FVector(T.X, T.Y, T.Z + T.H * .5f), FVector(T.W, T.D, T.H) / 100.f)); To->AddInstance(Where);
		if ((To == Stone || To == Iron) && I >= OnPlan && FMath::Min(T.W, T.D) > 30.f) { float Tall = 0.f; if (!calloway::land::Boden({T.X * .01f, T.Y * .01f}, Tall)) Tall = 0.f; Tall *= 100.f; if (T.Z < Tall + 180.f && T.Z + T.H > Tall - 150.f) Firm->AddInstance(Where); } // am Hang ragt der Sockel weiter heraus, als der Boden in seiner Mitte zeigt
	}
	const TCHAR* const RoofModels[] = {TEXT("SM_Dach_Sattel"), TEXT("SM_Dach_Walm"), TEXT("SM_Dach_Mansarde"), TEXT("SM_Dach_Krone"), TEXT("SM_Dach_Spitze"), TEXT("SM_Dach_Kuppel")};
	for (int32 I = 0; I < 6; ++I) if (UInstancedStaticMeshComponent* Roof = Swarm(RoofModels[I], Roofs[I], 420000.f, true)) { Dress(Roof, RoofHome[I]); for (const TCHAR* Slot : {TEXT("Kronenlicht"), TEXT("Fensterlicht")}) Mood(Roof, Roof->GetMaterialIndex(Slot)); }
	for (int32 I = 0; I < calloway::kOrtmodelle; ++I) if (UInstancedStaticMeshComponent* Sight = Swarm(*(FString(TEXT("SM_Ort_")) + UStr(calloway::Ortmodell(static_cast<calloway::ETeil>(FirstSight + I)).Name)), Sights[I], 420000.f, true)) for (const TCHAR* Slot : {TEXT("Kronenlicht"), TEXT("Fensterlicht"), TEXT("Zifferblatt")}) if (const int32 At = Sight->GetMaterialIndex(Slot); At >= 0) Mood(Sight, At);
	for (int32 I = 0; I < calloway::kWandarten; ++I) Dress(Walls[I], WallHome[I]); Dress(Stone, StoneHome);
	if (Smoke.Num() > 0) Batch(TEXT("Cylinder"), TEXT("M_Dampf"), false, false)->AddInstances(Smoke, false);
	Pieces.Empty();
}
void ACallowayCity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const float T = GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < 2 && Leaving.Num() > 0; ++I) if (UInstancedStaticMeshComponent* Part = Leaving.Pop()) Part->DestroyComponent();
	if (T > NextLights) { const FCallowayTakt::FMessung Takt(FCallowayTakt::Lampen); NextLights = T + .12f; UpdateLights(Cam->GetCameraLocation() + Cam->GetCameraRotation().Vector() * 2500.f); }
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Kacheln);
	if (Work && T < NextPatch) StepPatch(1.2);
	if (T > NextPatch) { NextPatch = T + .04f; UpdatePatches(Cam->GetCameraLocation()); MendLamps(Cam->GetCameraLocation()); }
	UpdateDebris(DeltaSeconds); UpdateSignals(); UpdateConvoy(DeltaSeconds, Cam->GetCameraLocation());
	if (Rain) Rain->SetWorldLocation(Cam->GetCameraLocation());
	if (Dome) Dome->SetWorldLocation(Cam->GetCameraLocation());
}

// ---------------------------------------------------------------- Feine Teile rund um die Kamera
UInstancedStaticMeshComponent* ACallowayCity::Swarm(const TCHAR* Model, const TArray<FTransform>& Where, float Cull, bool bShadow)
{
	UStaticMesh* M = Where.Num() > 0 ? UCallowayInstance::Model(Model) : nullptr; if (!M) return nullptr;
	UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetStaticMesh(M); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(bShadow);
	C->SetCullDistances(static_cast<int32>(Cull * .85f), static_cast<int32>(Cull)); C->RegisterComponent(); C->AddInstances(Where, false);
	return C;
}
/** Ist rund um die Kamera alles ausgebaut? Solange bleibt das Bild nach einem Sprung schwarz. */
bool ACallowayCity::IsBuilt() const { return bBuilt; }
int32 ACallowayCity::TileAt(const FVector& World)
{
	const int32 X = FMath::FloorToInt32(World.X / TileSize) + TilesX / 2, Y = FMath::FloorToInt32(World.Y / TileSize) + TilesY / 2; return X < 0 || Y < 0 || X >= TilesX || Y >= TilesY ? -1 : X + Y * TilesX;
}
/** Teilt Haeuser, Adressen und Plaetze am Strassenrand den Kacheln zu. */
void ACallowayCity::FillTiles()
{
	namespace Ne = calloway::netz; Tiles.SetNum(TilesX * TilesY); Doors.Reset();
	for (int32 I = 0; I < Houses.Num(); ++I) { FHouse& H = Houses[I]; const calloway::FLage L = calloway::Lage(ToCore(H.At)); H.Where = FVector(L.Ort.X * 100.0, L.Ort.Y * 100.0, 0); H.Turn = L.Dreh; if (const int32 T = TileAt(H.Where); T >= 0) Tiles[T].Houses.Add(I); }
	const std::vector<Ne::FAdresse>& Row = Ne::Adressen(); for (size_t I = 0; I < Row.size(); ++I) if (const int32 T = TileAt(FromCore(Row[I].Front)); T >= 0) Tiles[T].Places.Add(static_cast<int32>(I));
	for (int32 I = 0; I < calloway::kLocations; ++I) { Doors.Add(LocationPoint(I)); Doors.Add(HouseDoor(I)); for (const calloway::EStep K : {calloway::EStep::Talk, calloway::EStep::Sit}) Doors.Add(StepPoint(I, K)); }
	for (size_t I = 0; I < calloway::Shops().size(); ++I) Doors.Add(ShopPoint(static_cast<int32>(I)));
	for (size_t I = 0; I < calloway::Hideouts().size(); ++I) Doors.Add(HideoutPoint(static_cast<int32>(I)));
	for (size_t I = 0; I < calloway::Estates().size(); ++I) Doors.Add(EstatePoint(static_cast<int32>(I)));
	for (int32 I = 0; I < calloway::kPages; ++I) Doors.Add(PagePoint(I));
	// Platz am Strassenrand alle sieben Meter, an den Kreuzungen bleibt alles frei
	const std::vector<Ne::FStrasse>& Streets = Ne::Strassen(); for (size_t G0 = 0; G0 < Streets.size(); ++G0)
	{
		const Ne::FStrasse& G = Streets[G0]; const calloway::bringen::FReihe Row0 = calloway::bringen::Reihe(static_cast<int>(G0)); const int32 N = Row0.Zahl; if (N < 1) continue;
		const uint32 Dice = (static_cast<uint32>(G0) + 11u) * 2654435761u; const int32 Bus = G.Rang >= 3 && N > 6 && !Cobbled(static_cast<int32>(G0)) && (Dice >> 8u) % 5u < 2u ? N / 2 : -9, Side = (Dice >> 16u) % 2u ? 1 : 2;
		for (int32 I = 0; I < N; ++I) { FKerb K; K.Street = static_cast<int32>(G0); K.Slot = I; K.S = Row0.Von + calloway::bringen::kTakt * I; K.Stop = I == Bus ? Side : FMath::Abs(I - Bus) == 1 ? Side + 2 : 0; if (const int32 T = TileAt(FromCore(Ne::Bei(G, K.S).P)); T >= 0) Tiles[T].Kerbs.Add(K); }
	}
}
void ACallowayCity::UpdatePatches(const FVector& Eye)
{
	// Rundum drei Kacheln und noch einmal zwei um den Punkt, an dem man in drei Sekunden ist: Beim Fahren steht alles, bevor man es sieht.
	const double Now = GetWorld()->GetTimeSeconds(), Span = Now - PatchTime; const bool bJump = FVector::Dist2D(Eye, PatchEye) > 6000.0;
	if (bJump) PatchWay = FVector::ZeroVector; else if (Span > .001) PatchWay = FMath::Lerp(PatchWay, (Eye - PatchEye) / Span, FMath::Min(1.0, Span * 4.0));
	PatchEye = Eye; PatchTime = Now; const FVector P1 = Eye + FVector(PatchWay.X, PatchWay.Y, 0).GetClampedToMaxSize(9000.0) * 3.0;
	const auto At = [](const FVector& P) { return FIntVector(FMath::FloorToInt32(P.X / TileSize) + TilesX / 2, FMath::FloorToInt32(P.Y / TileSize) + TilesY / 2, 0); };
	const FIntVector C0 = At(Eye), C1 = At(P1); const auto Apart = [](const FIntVector& C, int32 X, int32 Y) { return FMath::Max(FMath::Abs(X - C.X), FMath::Abs(Y - C.Y)); };
	bool bNone = true; TArray<int32> There;
	for (int32 I = Patches.Num() - 1; I >= 0; --I)
	{
		const int32 Cell = Patches[I].Cell, X = Cell % TilesX, Y = Cell / TilesX; if (Apart(C0, X, Y) > 4 && Apart(C1, X, Y) > 3) { DropPatch(I); continue; }
		There.Add(Cell); bNone &= Apart(C0, X, Y) > 1;
	}
	// Je Aufruf eine Kachel, die naechste zuerst. Am Anfang und nach einem Sprung alle auf einmal, da ist das Bild noch schwarz.
	bBuilt = false; if (Tiles.Num() == 0) return;
	if (Work) { StepPatch(bNone ? 1e9 : 1.2); if (Work) return; There.Add(Patches.Last().Cell); if (!bNone) return; }
	for (int32 Many = bNone ? 49 : 1; Many > 0; --Many)
	{
		int32 Next = -1; double Best = 1e18; const auto Search = [&](const FIntVector& C, int32 Reach)
		{
			for (int32 X = FMath::Max(0, C.X - Reach); X <= FMath::Min(TilesX - 1, C.X + Reach); ++X) for (int32 Y = FMath::Max(0, C.Y - Reach); Y <= FMath::Min(TilesY - 1, C.Y + Reach); ++Y) if (!There.Contains(X + Y * TilesX))
			{
				const FVector M((X - TilesX / 2 + .5) * TileSize, (Y - TilesY / 2 + .5) * TileSize, 0); const double Far = FMath::Min(FVector::Dist2D(M, Eye), FVector::Dist2D(M, P1) * 1.2); if (Far < Best) { Best = Far; Next = X + Y * TilesX; }
			}
		};
		Search(C0, 3); Search(C1, 2);
		if (Next < 0) { bBuilt = true; return; }
		BuildPatch(Next); if (!bNone) return;
		StepPatch(1e9); There.Add(Next);
	}
}
/** Laedt vorab alles, was unterwegs auftaucht, und haelt es fest. Sonst stockt das Bild, wenn ein Modell zum ersten Mal gebraucht wird. */
void ACallowayCity::Warm()
{
	// Tabellen, die der Spielkern beim ersten Fragen ausrechnet. Hier ist das Bild noch schwarz, mitten im Spiel waere jede ein Ruckler.
	calloway::fluss::Treffs(); calloway::netz::Bezirk({0.f, 0.f}); calloway::netz::Bahngut(); calloway::weiser::Weg({0.f, 0.f}, 0.f, {60.f, 60.f}, 0.f, true);
	const auto Hold = [this](UObject* O) { if (O) Warmed.Add(O); };
	for (const TCHAR* Name : {TEXT("Lucian"), TEXT("Leib1"), TEXT("Leib2"), TEXT("LeibF"), TEXT("Gang1"), TEXT("Gang2"), TEXT("Gang3"), TEXT("Mann1"), TEXT("Mann2"), TEXT("Mann3"), TEXT("Mann4"), TEXT("Frau1"), TEXT("Frau2"), TEXT("Frau3"), TEXT("Frau4"), TEXT("Frau5")}) Hold(UCallowayInstance::Figure(FString(TEXT("SK_")) + Name));
	for (const TCHAR* Name : {TEXT("Limousine"), TEXT("Coupe"), TEXT("Lieferwagen"), TEXT("Staatskarosse"), TEXT("Roadster"), TEXT("Polizei"), TEXT("Taxi"), TEXT("Kastenwagen")}) for (const TCHAR* Part : {TEXT(""), TEXT("_Tuer"), TEXT("_Tuer2")}) Hold(UCallowayInstance::Model(FString(TEXT("SM_")) + Name + Part));
	for (const TCHAR* Name : {TEXT("SM_Rad"), TEXT("SM_Rad_Coupe"), TEXT("SM_Rad_Lieferwagen"), TEXT("SM_Rad_Staatskarosse"), TEXT("SM_Rad_Roadster"), TEXT("SM_Rad_Polizei"), TEXT("SM_Rad_Taxi"), TEXT("SM_Rad_Kastenwagen"), TEXT("SM_Fahrer_Lucian"), TEXT("SM_Fahrer_Mann1"), TEXT("SM_Fahrer_Mann3"), TEXT("SM_Fahrer_Frau3"), TEXT("SM_Telefon"), TEXT("SM_Schirm"), TEXT("SM_Hut_Fedora"), TEXT("SM_Hut_Melone"), TEXT("SM_Hut_Stroh"), TEXT("SM_Hut_Zylinder")}) Hold(UCallowayInstance::Model(Name));
	for (const FKit& K : Kits) Hold(UCallowayInstance::Model(K.Model));
	for (const TCHAR* Name : {TEXT("SM_Leuchte"), TEXT("SM_Laterne"), TEXT("SM_Baum")}) Hold(UCallowayInstance::Model(Name));
	for (const TCHAR* Name : {TEXT("M_Kennzeichen_Park"), TEXT("M_Dampf"), TEXT("M_Stein"), TEXT("M_Dunkel")}) Hold(UCallowayInstance::Material(Name));
	for (const TCHAR* Name : {TEXT("Platsch"), TEXT("Schwimmzug"), TEXT("Blech"), TEXT("Kiste"), TEXT("Scherben"), TEXT("Anlassen"), TEXT("Crash"), TEXT("Crash_Wucht"), TEXT("Fahrtwind"), TEXT("Felge"), TEXT("Hupe"), TEXT("Hupe_Ton"), TEXT("Klingeln"), TEXT("Ladentuer"), TEXT("Motor_Hoch"), TEXT("Motor_Knall"), TEXT("Motor_Leer"), TEXT("Motor_Mitte"), TEXT("Motor_Schub"), TEXT("Motor_Tief"), TEXT("Nachladen"), TEXT("Plopp"), TEXT("Quietschen"), TEXT("Reifen"), TEXT("Reifen_Knall"), TEXT("Rollen"), TEXT("Schlag"), TEXT("Schritt1"), TEXT("Schritt2"), TEXT("Schritt3"), TEXT("Schritt4"), TEXT("Schritt5"), TEXT("Schritt6"), TEXT("Schuss"), TEXT("Sirene"), TEXT("Tippen"), TEXT("Tuer_auf"), TEXT("Tuer_zu"), TEXT("Vorbei1"), TEXT("Vorbei2"), TEXT("Wagen"), TEXT("Wagentuer"), TEXT("Donner1"), TEXT("Donner2"), TEXT("Amb_Stadt"), TEXT("Amb_Menge"), TEXT("Amb_Traufe"), TEXT("Regen")}) Hold(UCallowayInstance::Sound(Name));
}
/** Die Teile verschwinden nach und nach (siehe Tick), alle auf einmal gaebe einen Ruck. */
void ACallowayCity::DropPatch(int32 Index)
{
	for (int32 I = PatchParts.Num() - 1; I >= 0; --I) if (PartCell[I] == Patches[Index].Cell) { if (PatchParts[I]) Leaving.Add(PatchParts[I]); PatchParts.RemoveAt(I); PartCell.RemoveAt(I); }
	Looses.RemoveAll([Cell = Patches[Index].Cell](const FLoose& L) { return L.Cell == Cell; });
	Patches.RemoveAt(Index);
}
/** Baut eine Kachel aus. Der Zufall haengt nur an ihr, deshalb steht beim Wiederkommen alles am selben Platz. */
struct ACallowayCity::FPatchWork { FPatch Patch; TArray<FTransform> To[KitCount], Block, Steam; int32 Next = 0, Solid = 0; UInstancedStaticMeshComponent* Walls = nullptr; /* haelt PatchParts fest */ bool bAny = false; };
void ACallowayCity::BuildPatch(int32 Tile)
{
	FCallowayTakt::Neu(TEXT("Kachel")); Work = MakeShared<FPatchWork>(); FPatch& Patch = Work->Patch; TArray<FTransform>(&To)[KitCount] = Work->To; TArray<FTransform>&Block = Work->Block, &Steam = Work->Steam;
	namespace Ne = calloway::netz; const int32 Cell = Tile; const FTile& Here = Tiles[Tile]; FRandomStream R(7001 + Cell * 13); Patch.Cell = Cell;
	const auto Rims = [](int32 Car) { return Car == 0 ? static_cast<int32>(KRad) : KRadCoupe + Car - 1; }; // jeder Wagen hat eigene Felgen
	// Wall steht an der Hauswand, Yaw zeigt nach aussen. Modelle blicken nach +X.
	const auto Stand = [&](EKit Kit, const FTransform& Where)
	{
		To[Kit].Add(Where); const FKit& K = Kits[Kit]; if (K.HalfX <= 0.f) return;
		Block.Add(FTransform(Where.GetRotation(), Where.GetLocation() + FVector(0, 0, K.High * .5f), FVector(K.HalfX, K.HalfY, K.High * .5f) / 50.f));
		FLoose L; L.Kit = Kit; L.Cell = Cell; L.Index = To[Kit].Num() - 1; L.WallIndex = Block.Num() - 1; L.Where = Where; L.WallAt = Block.Last(); if (Kit >= KLimousine) L.Wheel = To[Rims(Kit - KLimousine)].Num(); Looses.Add(L);
	};
	// Was an der Wand haengt, waechst mit ihr. Was auf der Strasse steht, behaelt seine Groesse.
	const auto Put = [&](EKit Kit, const FVector& At, float Yaw, const FVector& Scale) { FTransform T = Bent(FTransform(FRotator(0, Yaw, 0), At, Scale), Kit <= KMarkise); if (Kit <= KMarkise) T = FTransform(T.GetRotation(), T.GetLocation(), FVector(Scale.X, T.GetScale3D().Y, Scale.Z)); Stand(Kit, T); };
	const FVector One(1.);
	// Nachbarhaeuser: Wo Wand an Wand steht, gibt es keine Fenster
	TArray<int32> Around; for (int32 DX = -1; DX <= 1; ++DX) for (int32 DY = -1; DY <= 1; ++DY) { const int32 X = Tile % TilesX + DX, Y = Tile / TilesX + DY; if (X >= 0 && Y >= 0 && X < TilesX && Y < TilesY) Around.Append(Tiles[X + Y * TilesX].Houses); }
	for (const int32 I : Here.Houses)
	{
		const FHouse& H = Houses[I]; const calloway::FWandart& G = calloway::Wandart(H.Art); TArray<int32> Beside; for (const int32 J : Around) if (J != I && FVector::Dist2D(Houses[J].Where, H.Where) < (H.W + H.D + Houses[J].W + Houses[J].D) * .5f + 120.f) Beside.Add(J);
		// Hoehe des Nachbarn an diesem Punkt des Plans, 0: dort ist frei
		const auto Hidden = [&](const FVector& Plan)
		{
			const FVector P = H.Where + FRotator(0, H.Turn, 0).RotateVector(FVector(Plan.X - H.At.X, Plan.Y - H.At.Y, 0)); float High = 0.f;
			for (const int32 J : Beside) { const FHouse& N = Houses[J]; const FVector Q = FRotator(0, -N.Turn, 0).RotateVector(P - N.Where); if (FMath::Abs(Q.X) < N.W * .5f && FMath::Abs(Q.Y) < N.D * .5f) High = FMath::Max(High, N.H); }
			return High;
		};
		const bool bStairs = !H.bPlace && !H.bVilla && H.H > 1400.f && R.FRand() < .4f; bool bStairsDone = false;
		for (int32 S = 0; S < 4; ++S)
		{
			// 0 rechts, 1 hinten, 2 links, 3 vorn zur Strasse
			const float Yaw = S * 90.f; const bool bX = S % 2 == 0, bFront = S == 3; const FVector Out = bX ? FVector(S == 0 ? 1 : -1, 0, 0) : FVector(0, S == 1 ? 1 : -1, 0), Along = bX ? FVector(0, 1, 0) : FVector(1, 0, 0), Foot = H.At + Out * ((bX ? H.W : H.D) * .5f);
			const float Half = (bX ? H.D : H.W) * .5f; const double Mid = bX ? H.At.Y : H.At.X; const bool bEntry = bFront && !H.bShop;
			if (bEntry)
			{	// Die drei Stufen tragen: je ein unsichtbarer Block, Masse aus eingang() in Tools/requisiten_bauen.py. Dazu das Gelaender links und rechts
				Put(KEingang, Foot + FVector(0, 0, 16), Yaw, One); const FTransform Door = To[KEingang].Last();
				const auto Firm = [&Door, &Block](const FVector& At, const FVector& Size) { Block.Add(FTransform(FQuat::Identity, At, Size / 100.) * Door); };
				for (int32 K = 0; K < 3; ++K) Firm(FVector(65. - K * 22., 0, 8. + K * 16.), FVector(130. - K * 44., 260. - K * 30., 16.));
				for (const double Rail : {-115., 115.}) Firm(FVector(75., Rail, 60.), FVector(104., 5., 110.));
			}
			if (bFront && H.bShop && !H.bPlace && H.Open > 0.f && R.FRand() < .5f) for (const float Half0 : {-1.f, 1.f}) if ((H.Step > 0.f || Half0 > 0.f) && !AtShop(Foot + Along * (Half0 * H.Step)))
			{
				const float Wide = H.Open * 2.f; const int32 N = FMath::Max(1, FMath::RoundToInt(Wide / 240.f)); for (int32 K = 0; K < N; ++K) Put(KMarkise, Foot + Out * 40.f + Along * (Half0 * H.Step + (K + .5f) * Wide / N - Wide * .5f) + FVector(0, 0, 350), Yaw, FVector(1, Wide / N / 100.f, .8f));
			}
			const int32 Floors = FMath::Min(FMath::FloorToInt32(H.H / Storey), 9);
			if (bStairs && !bFront && !bStairsDone && Hidden(Foot + Out * 150.f) <= 0.f) { bStairsDone = true; for (int32 F = 1; F < FMath::Min(Floors, 8); ++F) Put(KFeuertreppe, Foot + FVector(0, 0, F * Storey + 20.f), Yaw, One); }
			// Rahmen genau um die gemalten Fenster: gleiches Raster wie im Fassadenmaterial
			for (int32 K = FMath::FloorToInt32((Mid - Half) / G.Breite); K <= FMath::FloorToInt32((Mid + Half) / G.Breite); ++K)
			{
				const double U = (K + .5) * G.Breite, Shift = U - Mid, Wide = G.Breite * G.Offen;
				if (FMath::Abs(Shift) + Wide * .75 > Half)
				{	// Hier waere das Fenster an der Hausecke abgeschnitten: ein Mauerstreifen verdeckt es
					const double From = FMath::Abs(Shift) - Wide * .5 - 10., Edge = (Shift < 0. ? -.5 : .5) * (From + Half), Base = FMath::Max<double>(bFront && H.bShop ? Storey : 16., Hidden(Foot + Out * 40.f + Along * Edge)), High = FMath::Min<double>(H.H, Floors * Storey) - Base;
					if (From < Half && High > 0.) Put(KLisene, Foot + Along * Edge + FVector(0, 0, Base), Yaw, FVector(1.f, (Half - From) / 100., High / 100.));
					continue;
				}
				const float Cover = Hidden(Foot + Out * 40.f + Along * Shift);
				for (int32 F = 0; F < Floors; ++F)
				{
					if (F == 0 && ((bFront && H.bShop && FMath::Abs(FMath::Abs(Shift) - H.Step) < H.Open + 170.0) || (bEntry && FMath::Abs(Shift) < 118.0 + G.Breite * G.Offen * .5))) continue;
					if ((F + 1) * Storey > H.H + 16.f) break;
					if ((F + 1) * Storey - 60.f < Cover || (F == 0 && bFront && AtShop(Foot + Along * Shift))) continue; // vom Nachbarn verdeckt, oder hier ist die Glasfront eines Ladens
					Put(KFenster, Foot + Along * Shift + FVector(0, 0, (F + .5) * Storey), Yaw, FVector(1.f, G.Breite * G.Offen / 100.f, 2.38f));
				}
			}
		}
	}
	// Die Bank zum Hinsetzen steht an jedem Ort immer schon da, auf dem Friedhof direkt vor dem neuen Grab
	for (const int32 I : Here.Places)
	{
		const Ne::FAdresse& A = Ne::Adressen()[static_cast<size_t>(I)]; const bool bYard = calloway::Friedhof(A.CX, A.CY); const FVector C = PlanCell(A.CX, A.CY); if (bYard) { Put(KBank, C + FVector(-330, -200, 24), 0.f, One); Put(KBank, C + FVector(330, -200, 24), 180.f, One); }
		for (int32 L = 0; L < calloway::kLocations; ++L) if (const calloway::FLocation& Place = calloway::Locations()[static_cast<size_t>(L)]; Place.CellX == A.CX && Place.CellY == A.CY) { const calloway::FSitzbank S = calloway::Bank(L); Put(KBank, FromCore(S.Ort) + FVector(0, 0, bYard ? 24 : 16), S.Blick, One); }
	}
	for (const FTransform& Seat : Here.Seats) Stand(KBank, Seat); // rund um Brunnen und Denkmal
	// Gehweg und Strassenrand: Plaetze alle sieben Meter auf beiden Seiten. Ladentueren, Treffpunkte und Laternen bleiben frei.
	const FVector Middle((Tile % TilesX - TilesX / 2 + .5) * TileSize, (Tile / TilesX - TilesY / 2 + .5) * TileSize, 0); TArray<FVector> Clear; for (const FVector& D : Doors) if (FVector::Dist2D(D, Middle) < TileSize) Clear.Add(D);
	const auto Free = [&Clear](const FVector& P, double Room) { for (const FVector& D : Clear) if (FVector::DistSquared2D(D, P) < Room * Room) return false; return !calloway::ring::ImWeg(ToCore(P), .4f) && !calloway::bruecke::ImWeg(ToCore(P), 1.f); };
	EKit Before = KitCount; for (const FKerb& Kerb : Here.Kerbs)
	{
		const Ne::FStrasse& G = Ne::Strassen()[static_cast<size_t>(Kerb.Street)]; const Ne::FStelle B = Ne::Bei(G, Kerb.S), Next = Ne::Bei(G, FMath::Min(Kerb.S + 3.5f, G.Lang())); const int32 Zone = Ne::Bezirk(B.P); const bool bVilla = Zone >= 0 && calloway::Districts()[static_cast<size_t>(Zone)].Id == "villen";
		for (int32 Half = 0; Half < 2; ++Half)
		{
			const float Side = Half ? -1.f : 1.f, Dice = R.FRand(), Turn = R.FRandRange(-6.f, 6.f), Want = R.FRand(), WantCar = R.FRand(), Slip = R.FRandRange(-60.f, 60.f), Hole = R.FRand(), Smoke = R.FRand(); const int32 Pick = R.RandRange(0, 3);
			const FVector Mid = FromCore(B.P), V(B.V.X, B.V.Y, 0), Right(-B.V.Y * Side, B.V.X * Side, 0), Right1(-Next.V.Y * Side, Next.V.X * Side, 0); const bool bStop = Kerb.Stop == Half + 1, bByStop = bStop || Kerb.Stop == Half + 3;
			// Moebel stehen zwischen zwei Wagen, 60 Zentimeter hinter dem Bordstein
			FVector Foot = FromCore(Next.P) + Right1 * (G.Halb * 100.f + 58.f); Foot.Z = Paved(Foot); const float Road = static_cast<float>((-Right1).Rotation().Yaw); // zur Strasse
			if (bStop) { FVector P = Mid + Right * (G.Halb * 100.f + 70.f); P.Z = Paved(P); if (P.Z > 1.f && Free(P, 420.)) Stand(KHaltestelle, FTransform(FRotator(0, (-Right).Rotation().Yaw, 0), P)); }
			else if (!bByStop && Foot.Z > 1.f && G.Weg > 1.6f && Want < (bVilla ? .22f : .5f) && Free(Foot, 330.))
			{
				EKit Kit = Dice < .20f ? KBank : Dice < .38f ? KTonne : Dice < .46f ? KHydrant : Dice < .53f ? KBriefkasten : Dice < .59f ? KZeitung : Dice < .72f ? KVitrine : Dice < .84f ? KFahrrad : Dice < .91f ? KAutomat : Dice < .96f ? KLitfass : KKisten; const bool bNarrow = G.Weg < 2.6f;
				if ((Kit == Before && Kit != KBank && Kit != KTonne && Kit != KFahrrad) || (bNarrow && (Kit == KZeitung || Kit == KVitrine || Kit == KLitfass || Kit == KKisten))) Kit = bNarrow ? KTonne : KBank; // nie zwei Kioske nebeneinander
				Before = Kit; bool bLamp = false; for (const FVector& M : Here.Masts) bLamp |= FVector::DistSquared2D(M, Foot) < 210. * 210.;
				// Baenke, Tonnen und Hydranten blicken zur Strasse, Briefkasten, Kiosk und Automat zum Gehweg. Leuchtkaesten stehen quer, Raeder laengs.
				const bool bBack = Kit == KBriefkasten || Kit == KZeitung || Kit == KAutomat, bCross = Kit == KVitrine || Kit == KFahrrad;
				if (!bLamp) Stand(Kit, FTransform(FRotator(0, Road + (bBack ? 180.f : bCross ? 90.f : 0.f) + (Kit == KTonne || Kit == KKisten || Kit == KLitfass ? Turn * 5.f : 0.f), 0), Foot, Kit == KVitrine ? FVector(.84f) : One));
			}
			if (Hole < .06f && G.Rang >= 2) { const FVector At = Mid + Right * (G.Halb * 45.f) + FVector(0, 0, 2); Stand(KGully, FTransform(FRotator(0, V.Rotation().Yaw, 0), At)); if (!bVilla && Smoke < .5f) Steam.Add(FTransform(FRotator::ZeroRotator, At + FVector(0, 0, 170), FVector(1.1f, 1.1f, 3.4f))); }
			// Parkwagen in Fahrtrichtung, rechts am Rand
			const float Row = Ne::Parkreihe(G); const FVector At = Mid + Right * (Row * 100.f) + V * Slip; if (Row <= 0.f || bByStop || WantCar > (bVilla ? .25f : .44f) || !Free(At, 430.)) continue;
			const int32 Key = Kerb.Street * 256 + Kerb.Slot * 2 + Half; if (!Taken.Contains(Key)) Patch.Cars.Add({At, static_cast<float>(V.Rotation().Yaw) + (Half ? 180.f : 0.f), Pick, Key});
		}
	}
	// Parkplaetze in den Hoefen: zwei Reihen zu sechs, gut die Haelfte belegt
	for (const int32 Nr : Here.Lots)
	{
		const Ne::FFuellung& F = Ne::Fuellungen()[static_cast<size_t>(Nr)]; FRandomStream Q(911 + Nr * 31); FVector Foot = FromCore(F.P); Foot.Z = Paved(Foot) + 4.f; const FTransform Lot(FRotator(0, F.Dreh, 0), Foot);
		for (int32 I = 0; I < 12; ++I)
		{
			const float Side = I < 6 ? 1.f : -1.f, Want = Q.FRand(), Slip = Q.FRandRange(-12.f, 12.f), Way = Q.FRand() < .7f ? 90.f : -90.f, Skew = Q.FRandRange(-1.5f, 1.5f); const int32 Pick = Q.RandRange(0, 3), Key = (1 << 22) + Nr * 16 + I;
			if (Want < .58f && !Taken.Contains(Key)) Patch.Cars.Add({Lot.TransformPosition(FVector((I % 6) * 260.f - 650.f + Slip, Side * 525.f, 0)), F.Dreh + Side * Way + Skew, Pick, Key});
		}
	}
	for (const FParked& P : Patch.Cars)
	{
		const FParkCar& M = ParkCars[P.Car]; Stand(static_cast<EKit>(KLimousine + P.Car), FTransform(FRotator(0, P.Yaw, 0), P.At, One)); const FRotator Turn(0, P.Yaw, 0);
		const calloway::glas::FWagenmass* Size = calloway::glas::Finde(M.Name); if (!Size) continue;
		To[KTuerLimousine + P.Car].Add(FTransform(FRotator(0, P.Yaw, 0), P.At + Turn.RotateVector(FVector(Size->AngelX, Size->AngelY, Size->AngelZ)))); To[KTuer2Limousine + P.Car].Add(FTransform(FRotator(0, P.Yaw, 0), P.At + Turn.RotateVector(FVector(Size->AngelX, -Size->AngelY, Size->AngelZ))));
		for (const double WX : {Size->Vorn, Size->Hinten}) for (const float WY : {-74.f, 74.f}) To[Rims(P.Car)].Add(FTransform(FRotator(0, P.Yaw + (WY < 0.f ? 0.f : 180.f), 0), P.At + Turn.RotateVector(FVector(WX, WY, 37.5))));
	}
}
void ACallowayCity::StepPatch(double Milli)
{
	const TSharedPtr<FPatchWork> Now = Work; if (!Now) return;
	FPatch& Patch = Now->Patch; TArray<FTransform>(&To)[KitCount] = Now->To; const int32 Cell = Patch.Cell; const double End = FPlatformTime::Seconds() + Milli * .001;
	const auto Rims = [](int32 Car) { return Car == 0 ? static_cast<int32>(KRad) : KRadCoupe + Car - 1; };
	const auto Keep = [&](UInstancedStaticMeshComponent* Part) { if (Part) { PatchParts.Add(Part); PartCell.Add(Cell); } };
	for (; Now->Next < KitCount; ++Now->Next)
	{
		if (FPlatformTime::Seconds() > End) return;
		const int32 K = Now->Next; if (To[K].Num() == 0) continue;
		UInstancedStaticMeshComponent* Part = Swarm(Kits[K].Model, To[K], Kits[K].Cull, Kits[K].bShadow); Keep(Part); Now->bAny |= Part != nullptr;
		for (int32 I = 0; I < Looses.Num(); ++I) { if (Looses[I].Cell != Cell) continue; if (Looses[I].Kit == K) Looses[I].Part = Part; if (Looses[I].Wheel >= 0 && K == Rims(Looses[I].Kit - KLimousine)) Looses[I].Wheels = Part; if (K >= KTuerLimousine && K < KRadCoupe && Looses[I].Kit == (K - KTuerLimousine) % 4 + KLimousine) (K < KTuer2Limousine ? Looses[I].Door : Looses[I].Door2) = Part; }
		if (Part && K >= KLimousine && K != KRad && K < KRadCoupe) if (const int32 Slot = Part->GetMaterialIndex(TEXT("Lack")); Slot >= 0) Part->SetMaterial(Slot, ParkedPaint[K > KRad ? (K - KTuerLimousine) % 4 : K - KLimousine]);
		if (const int32 Slot = Part && K >= KLimousine && K < KRad ? Part->GetMaterialIndex(TEXT("Kennzeichen")) : -1; Slot >= 0)
		{	// Jeder geparkte Wagen hat sein eigenes Kennzeichen. Wer ihn mitnimmt, behaelt es, siehe TakeParked
			Part->SetMaterial(Slot, UCallowayInstance::Material(TEXT("M_Kennzeichen_Park"))); Part->SetNumCustomDataFloats(1); int32 N = 0;
			for (const FParked& P : Patch.Cars) if (P.Car == K - KLimousine) Part->SetCustomDataValue(N++, 0, static_cast<float>(ACallowayCar::PlateFor(P.Key)), true);
		}
	}
	if (FPlatformTime::Seconds() > End) return;
	if (Now->bAny)
	{
		// Was man anfassen kann, kommt haeppchenweise dazu: Jedes Stueck wird einzeln in die Physik eingetragen
		if (!Now->Walls) { Now->Walls = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Now->Walls->SetVisibility(false); Keep(Now->Walls); }
		UInstancedStaticMeshComponent* Walls = Now->Walls;
		while (Now->Solid < Now->Block.Num())
		{
			TArray<FTransform> Some; for (int32 I = 0; I < 12 && Now->Solid < Now->Block.Num(); ++I) Some.Add(Now->Block[Now->Solid++]);
			Walls->AddInstances(Some, false); if (FPlatformTime::Seconds() > End) return;
		}
	 for (int32 I = 0; I < Looses.Num(); ++I) if (Looses[I].Cell == Cell) Looses[I].Wall = Walls;
		if (Now->Steam.Num() > 0) { UInstancedStaticMeshComponent* Puffs = Batch(TEXT("Cylinder"), TEXT("M_Dampf"), false, false); Puffs->AddInstances(Now->Steam, false); Keep(Puffs); }
	}
	else Patch.Cars.Reset(); // Modelle fehlen noch: nichts da, was man mitnehmen koennte
	Patches.Add(Patch); Work.Reset();
}
int32 ACallowayCity::FindParked(const FVector& At) const
{
	int32 Best = -1; double Far = 400.0;
	for (const FPatch& P : Patches) for (const FParked& C : P.Cars) { const double D = FVector::Dist2D(C.At, At); if (D < Far) { Far = D; Best = C.Key; } }
	return Best;
}
bool ACallowayCity::BenchAt(int32 L, FTransform& Where) const
{
	const calloway::FSitzbank S = calloway::Bank(L); const FVector At = ToWorld(FromCore(S.Ort)); Where = FTransform(Facing(At, S.Blick), At);
	for (const FLoose& X : Looses) if (X.Kit == KBank && !X.bGone && FVector::Dist2D(X.Where.GetLocation(), At) < 60.0) return true;
	return false; // umgefahren oder noch nicht gebaut
}
bool ACallowayCity::ParkedAt(const FVector& At, FTransform& Where) const
{
	const int32 Key = FindParked(At); for (const FPatch& P : Patches) for (const FParked& C : P.Cars) if (C.Key == Key) { Where = FTransform(FRotator(0, C.Yaw, 0), C.At + FVector(0, 0, 75)); return true; }
	return false;
}
bool ACallowayCity::TakeParked(const FVector& At, FTransform& Where, int32& Form, FLinearColor& Color, int32& Plate)
{
	const int32 Key = FindParked(At); if (Key < 0) return false;
	for (FPatch& P : Patches) for (int32 I = 0; I < P.Cars.Num(); ++I) if (P.Cars[I].Key == Key)
	{
		const FParked C = P.Cars[I]; Where = FTransform(FRotator(0, C.Yaw, 0), C.At + FVector(0, 0, 75)); Form = ParkCars[C.Car].Form; Color = ParkCars[C.Car].Color; Plate = ACallowayCar::PlateFor(Key); Taken.Add(Key); P.Cars.RemoveAt(I);
		for (FLoose& L : Looses) if (L.Cell == P.Cell && L.Kit >= KLimousine && FVector::Dist2D(L.Where.GetLocation(), C.At) < 5.0) Vanish(L);
		return true;
	}
	return false;
}

// ---------------------------------------------------------------- Was kaputtgeht
namespace
{
	/** Gewicht in kg und ab welchem Tempo (cm/s) es nachgibt. Reihenfolge ab KBank. */
	struct FWeak { float Mass, From; const TCHAR* Sound; };
	const FWeak Weaks[] = {{60, 220, TEXT("Kiste")}, {90, 480, TEXT("Blech")}, {25, 80, TEXT("Blech")}, {70, 340, TEXT("Blech")}, {260, 850, TEXT("Kiste")}, {190, 560, TEXT("Scherben")}, {45, 110, TEXT("Kiste")}, {420, 800, TEXT("Scherben")}, {900, 1300, TEXT("Kiste")}, {34, 110, TEXT("Blech")}, {80, 380, TEXT("Blech")}, {240, 560, TEXT("Blech")}};
	const FWeak WeakLamp = {190, 480, TEXT("Blech")}, WeakRim = {420, 760, TEXT("Kiste")};
	const FVector Away(0, 0, -90000);
	calloway::fahrt::V3 ToV3(const FVector& V) { return {V.X, V.Y, V.Z}; }
	FVector FromV3(const calloway::fahrt::V3& V) { return FVector(V.X, V.Y, V.Z); }
}
float ACallowayCity::GroundAt(const UWorld* In, const FVector& At, const AActor* Ignore)
{
	if (float High; calloway::bruecke::Boden(ToCore(At), High) && At.Z > High * 100.f - 150.f) return High * 100.f; // auf der Bruecke
	if (calloway::ring::FAuf A; calloway::ring::Finde(ToCore(At), static_cast<float>(At.Z) * .01f + 1.5f, A)) return A.Hoch * 100.f; // Autobahn, Rampe oder Landstrasse
	float Base = 0.f; if (float Tall; !calloway::netz::AufPlatte(ToCore(At)) && calloway::land::Boden(ToCore(At), Tall)) Base = Tall * 100.f;
	FHitResult Hit; FCollisionQueryParams Q; if (Ignore) Q.AddIgnoredActor(Ignore);
	if (!In || !In->LineTraceSingleByObjectType(Hit, FVector(At.X, At.Y, Base + 44), FVector(At.X, At.Y, Base - 30), FCollisionObjectQueryParams(ECC_WorldStatic), Q) || Hit.bStartPenetrating || Hit.Normal.Z < .8) return Base;
	return static_cast<float>(Hit.ImpactPoint.Z);
}
void ACallowayCity::UpdateSignals()
{
	if (Signals.Num() < 6) return;
	for (int32 G = 0; G < 2; ++G)
	{
		using calloway::ampel::EBild; const EBild Now = calloway::ampel::Bild(GetWorld()->GetTimeSeconds(), G); if (SignalNow[G] == static_cast<int32>(Now)) continue;
		SignalNow[G] = static_cast<int32>(Now); const bool On[3] = {Now == EBild::Rot || Now == EBild::RotGelb, Now == EBild::RotGelb || Now == EBild::Gelb, Now == EBild::Gruen};
		for (int32 I = 0; I < 3; ++I) if (UMaterialInstanceDynamic* M = Signals[G * 3 + I]) M->SetScalarParameterValue(TEXT("Hell"), On[I] ? 1.f : .02f);
	}
}
void ACallowayCity::Vanish(FLoose& L)
{
	// Nicht loeschen, nur wegstellen: Sonst rutschen die Nummern der anderen durch
	const FTransform Gone(FRotator::ZeroRotator, Away, FVector(.01f)); L.bGone = true;
	if (L.Part) L.Part->UpdateInstanceTransform(L.Index, Gone, true, true, true);
	for (UInstancedStaticMeshComponent* D : {L.Door, L.Door2}) if (D) D->UpdateInstanceTransform(L.Index, Gone, true, true, true); // je Wagen eine Tuer auf jeder Seite, gleiche Nummer
	if (L.Wall) L.Wall->UpdateInstanceTransform(L.WallIndex, Gone, true, true, true);
	if (L.Wheels) for (int32 I = 0; I < 4; ++I) L.Wheels->UpdateInstanceTransform(L.Wheel + I, Gone, true, I == 3, true);
	if (L.Spot >= 0) Spots[L.Spot].Candela = 0.f;
}
/** Umgefahrene Laternen stehen wieder, wenn niemand mehr in der Naehe ist. */
void ACallowayCity::MendLamps(const FVector& Eye)
{
	for (FLoose& L : Looses) if (L.bGone && L.Cell < 0 && FVector::Dist2D(L.Where.GetLocation(), Eye) > 26000.0)
	{
		L.bGone = false; if (L.Spot >= 0) Spots[L.Spot].Candela = L.Candela; if (L.Part) L.Part->UpdateInstanceTransform(L.Index, L.Where, true, true, true); if (L.Wall) L.Wall->UpdateInstanceTransform(L.WallIndex, L.WallAt, true, true, true);
	}
}
ACallowayCity::FDebris* ACallowayCity::AddDebris(UStaticMesh* Form, const FTransform& Foot, const FVector& Half, float Mass, float Seconds)
{
	if (!Form) return nullptr;
	if (Debris.Num() >= 48) { if (DebrisParts[0]) DebrisParts[0]->DestroyComponent(); DebrisParts.RemoveAt(0); Debris.RemoveAt(0); }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(RootComponent); C->SetStaticMesh(Form); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCullDistance(16000.f); C->RegisterComponent(); C->SetWorldScale3D(Foot.GetScale3D()); DebrisParts.Add(C);
	FDebris D; const FQuat Q = Foot.GetRotation(); D.Body.Lage = {Q.X, Q.Y, Q.Z, Q.W}; D.Body.Halb = ToV3(Half); D.Body.Masse = Mass; D.Body.Ort = ToV3(Foot.GetLocation() + Q.RotateVector(FVector(0, 0, Half.Z))); D.Until = GetWorld()->GetTimeSeconds() + Seconds;
	Debris.Add(D); PlaceDebris(Debris.Num() - 1); return &Debris.Last();
}
void ACallowayCity::PlaceDebris(int32 Index)
{
	const calloway::fahrt::FKoerper& B = Debris[Index].Body; const FQuat Q(B.Lage.X, B.Lage.Y, B.Lage.Z, B.Lage.W);
	if (UStaticMeshComponent* C = DebrisParts[Index]) C->SetWorldLocationAndRotation(FromV3(B.Ort) - Q.RotateVector(FVector(0, 0, B.Halb.Z)), Q.Rotator());
}
float ACallowayCity::Smash(const UPrimitiveComponent* Part, int32 Item, const FVector& Where, const FVector& Velocity)
{
	for (FLoose& L : Looses)
	{
		if (L.bGone || L.WallIndex != Item || L.Wall != Part) continue;
		if (L.Kit >= KLimousine) return -1.f;
		const bool bRim = L.Kit == -3, bLamp = L.Kit < 0 && !bRim; const FWeak& W = bRim ? WeakRim : bLamp ? WeakLamp : Weaks[L.Kit - KBank]; const float Pace = static_cast<float>(Velocity.Size2D()); if (Pace < W.From) return 0.f;
		if (bRim)
		{	// Die Bruestung zerspringt in Brocken
			const FTransform At = L.Where; Vanish(L); for (int32 I = 0; I < 5; ++I)
			{
				const FVector Size(FMath::FRandRange(60.f, 120.f), 50.f, FMath::FRandRange(30.f, 52.f)); FDebris* D = AddDebris(UCallowayInstance::Shape(TEXT("Cube")), FTransform(At.GetRotation().Rotator(), At.TransformPosition(FVector((I - 2) * 20.f, 0, -40.f)), Size / 100.f), Size * .5f, 90.f, 60.f); if (!D) break;
				DebrisParts.Last()->SetMaterial(0, UCallowayInstance::Material(TEXT("M_Stein"))); D->Body.Tempo = ToV3(Velocity * FMath::FRandRange(.5f, .95f) + FVector(0, 0, FMath::FRandRange(60.f, 260.f))); D->Body.Drall = {FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(-4.f, 4.f)};
			}
			UCallowayInstance::SoundAt(this, W.Sound, Where, 1.f, 9000.f, .8f); return W.Mass;
		}
		const FTransform Foot = L.Where; const float Ground = static_cast<float>(Foot.GetLocation().Z); Vanish(L);
		const FVector Half = bLamp ? FVector(14, 14, 290) : FVector(Kits[L.Kit].HalfX, Kits[L.Kit].HalfY, Kits[L.Kit].High * .5f);
		if (FDebris* D = AddDebris(UCallowayInstance::Model(L.Kit == -2 ? TEXT("SM_Leuchte") : bLamp ? TEXT("SM_Laterne") : Kits[L.Kit].Model), Foot, Half, W.Mass, 150.f))
			D->Body.Schlag({Where.X, Where.Y, Ground + FMath::Min(52.0, Half.Z)}, ToV3((Velocity + FVector(0, 0, Pace * .13f)) * (W.Mass * .82f)));
		// Was umliegt, leuchtet nicht mehr
		if (Debris.Num() > 0) if (UStaticMeshComponent* C = DebrisParts.Last()) for (const TCHAR* Light : {TEXT("Laternenlicht"), TEXT("Ampelrot"), TEXT("Ampelgelb"), TEXT("Ampelgruen")}) if (const int32 Slot = C->GetMaterialIndex(Light); Slot >= 0) C->SetMaterial(Slot, UCallowayInstance::Material(TEXT("M_DunklesGlas")));
		if (L.Kit == KHydrant && UCallowayInstance::Material(TEXT("M_Dampf")))
			if (FDebris* D = AddDebris(UCallowayInstance::Shape(TEXT("Cylinder")), FTransform(FRotator::ZeroRotator, Foot.GetLocation() + FVector(0, 0, 210), FVector(.8f, .8f, 4.6f)), FVector::ZeroVector, 1.f, 40.f)) { D->bWater = true; DebrisParts.Last()->SetMaterial(0, UCallowayInstance::Material(TEXT("M_Dampf"))); UCallowayInstance::SoundAt(this, TEXT("Wasser"), Foot.GetLocation(), .8f, 4000.f, 1.f); }
		if (bLamp || L.Kit == KVitrine || L.Kit == KHaltestelle || L.Kit == KAmpel) Shards(Where + FVector(0, 0, 60), Velocity, 5);
		UCallowayInstance::SoundAt(this, W.Sound, Where, FMath::Clamp(Pace / 1400.f, .45f, 1.f), 9000.f, FMath::FRandRange(.9f, 1.1f)); return W.Mass;
	}
	return 0.f;
}
void ACallowayCity::Shards(const FVector& At, const FVector& Velocity, int32 Many)
{
	for (int32 I = 0; I < Many; ++I)
	{
		const FVector Size(FMath::FRandRange(3.f, 9.f), FMath::FRandRange(3.f, 12.f), FMath::FRandRange(.6f, 1.6f));
		FDebris* D = AddDebris(UCallowayInstance::Shape(TEXT("Cube")), FTransform(FRotator(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(0.f, 360.f), 0), At + FVector(FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(-20.f, 20.f), 0), Size / 100.f), Size * .5f, .3f, 22.f); if (!D) return;
		D->Body.Tempo = ToV3(Velocity * FMath::FRandRange(.25f, .8f) + FVector(FMath::FRandRange(-190.f, 190.f), FMath::FRandRange(-190.f, 190.f), FMath::FRandRange(120.f, 420.f))); D->Body.Drall = {FMath::FRandRange(-14.f, 14.f), FMath::FRandRange(-14.f, 14.f), FMath::FRandRange(-9.f, 9.f)};
		DebrisParts.Last()->SetMaterial(0, UCallowayInstance::Material(I % 3 ? TEXT("M_DunklesGlas") : TEXT("M_Metall")));
	}
}
void ACallowayCity::Splash(const FVector& At, float Big)
{
	UMaterialInterface* Spray = UCallowayInstance::Material(TEXT("M_Dampf")); if (!Spray) return;
	for (int32 I = 0; I < 3; ++I) if (FDebris* D = AddDebris(UCallowayInstance::Shape(TEXT("Cylinder")), FTransform(FRotator(0, I * 70.f, 0), At + FVector(FMath::FRandRange(-40.f, 40.f) * Big, FMath::FRandRange(-40.f, 40.f) * Big, 0), FVector(1.1f, 1.1f, 1.3f - .3f * I) * Big), FVector::ZeroVector, 1.f, .45f + .3f * I)) { D->bWater = true; DebrisParts.Last()->SetMaterial(0, Spray); }
}
void ACallowayCity::Kick(calloway::fahrt::FWagen& By)
{
	namespace F = calloway::fahrt; const float Pace = static_cast<float>(F::Lang(By.Tempo)); if (Pace < 60.f) return;
	for (FDebris& D : Debris)
	{
		F::FKoerper& B = D.Body; if (D.bWater || B.Ort.Z > 120. || B.Masse < 5.) continue;
		const F::FKontakt K = F::Beruehrt(By, F::V2{B.Ort.X, B.Ort.Y}, FMath::Min(FMath::Max(B.Halb.X, B.Halb.Y) + 8., 70.)); if (!K.bDa) continue;
		const F::V2 Old = By.Tempo; if (F::Stoss(By, K.Wo, K.N, B.Masse, {B.Tempo.X, B.Tempo.Y}, .1, .2) > 0.) B.Schlag({K.Wo.X, K.Wo.Y, B.Ort.Z}, {(Old.X - By.Tempo.X) * By.Masse, (Old.Y - By.Tempo.Y) * By.Masse, B.Masse * Pace * .08});
	}
}
void ACallowayCity::UpdateDebris(float DT)
{
	const float Now = GetWorld()->GetTimeSeconds(); DT = FMath::Min(DT, .05f);
	for (int32 I = Debris.Num() - 1; I >= 0; --I)
	{
		FDebris& D = Debris[I]; if (Now > D.Until) { if (DebrisParts[I]) DebrisParts[I]->DestroyComponent(); DebrisParts.RemoveAt(I); Debris.RemoveAt(I); continue; }
		if (D.bWater || D.Body.bLiegt) continue;
		const FVector Old = FromV3(D.Body.Ort); float High; const bool bSea = calloway::wasser::ImWasser(ToCore(Old)) && !calloway::bruecke::Boden(ToCore(Old), High); D.Body.Schritt(DT, bSea ? -880.f : GroundAt(GetWorld(), Old)); const FVector New = FromV3(D.Body.Ort); FHitResult Hit;
		// Hauswaende halten auf
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Old + FVector(0, 0, 20), New + FVector(0, 0, 20), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams()) && !Hit.bStartPenetrating && FMath::Abs(Hit.Normal.Z) < .6)
		{
			const FVector V = FromV3(D.Body.Tempo); D.Body.Ort = ToV3(Old); D.Body.Tempo = ToV3((V - Hit.Normal * (2.0 * FVector::DotProduct(V, Hit.Normal))) * .35);
		}
		PlaceDebris(I);
	}
}
