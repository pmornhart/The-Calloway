#include "CallowayCity.h"
#include "CallowayCar.h"
#include "CallowayInstance.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayBruecke.h"
#include "Core/CallowayGlas.h"
#include "Core/CallowayLaden.h"
#include "Core/CallowayLage.h"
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
		{TEXT("SM_Rad_Coupe"), 15000, false, 0, 0, 0}, {TEXT("SM_Rad_Lieferwagen"), 15000, false, 0, 0, 0}, {TEXT("SM_Rad_Staatskarosse"), 15000, false, 0, 0, 0}};
	/** Parkwagen: Form wie im Spielkern, Lack. Achsen und Tuerangel stehen in Core/WagenData.inl. Die Fahrertuer ist ein eigenes Modell. */
	struct FParkCar { int32 Form; const char* Name; FLinearColor Color; };
	const FParkCar ParkCars[] = {{0, "SM_Limousine", FLinearColor(.010f, .012f, .016f)}, {1, "SM_Coupe", FLinearColor(.20f, .21f, .22f)}, {3, "SM_Lieferwagen", FLinearColor(.48f, .48f, .46f)}, {4, "SM_Staatskarosse", FLinearColor(.012f, .032f, .075f)}};
	constexpr float Storey = 350.f;
	// Orte auf dem geraden Plan, in Zentimetern
	FVector FromCore(const calloway::FPoint& P) { return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
	FVector PlanCell(int32 X, int32 Y) { return FVector((X + .5f - ACallowayCity::CellsX * .5f) * ACallowayCity::CellSize, (Y + .5f - ACallowayCity::CellsY * .5f) * ACallowayCity::CellSize, 0.f); }
	calloway::FPoint ToCore(const FVector& P) { return {static_cast<float>(P.X / 100.0), static_cast<float>(P.Y / 100.0)}; }
	/** Breite einer Ladenfront. Lange Haeuser haben zwei davon. */
	float FrontWidth(float W) { return FMath::Min(W * .7f, 1900.f); }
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

// Kopfsteinpflaster wie im Boden-Shader (belag in calloway_shader.py): Linie 0 liegt in der Stadtmitte. Dort gibt es keine Mittelstreifen.
static bool Cobbled(int32 Axis, int32 Line)
{
	uint32 N = static_cast<uint32>(Line) * 1597334677u ^ (Axis ? 91u : 92u) * 3812015801u; N = (N ^ (N >> 15u)) * 2246822519u; N ^= N >> 13u;
	return static_cast<float>(N & 16777215u) / 16777216.f < .5f;
}

bool ACallowayCity::HasSignal(int32 NodeX, int32 NodeY) { return NodeX > 0 && NodeY > 0 && NodeX < CellsX && NodeY < CellsY && !Cobbled(0, NodeY - CellsY / 2) && !Cobbled(1, NodeX - CellsX / 2); }
FVector ACallowayCity::ToWorld(const FVector& Plan) { const calloway::FLage L = calloway::Lage(ToCore(Plan)); return FVector(L.Ort.X * 100.0, L.Ort.Y * 100.0, Plan.Z); }
FVector ACallowayCity::ToPlan(const FVector& World) { const calloway::FPoint P = calloway::Plan(ToCore(World)); return FVector(P.X * 100.0, P.Y * 100.0, World.Z); }
float ACallowayCity::Twist(const FVector& Plan) { return calloway::Lage(ToCore(Plan)).Dreh; }
float ACallowayCity::Stretch(const FVector& World) { return calloway::Lage(calloway::Plan(ToCore(World))).Mass; }
FRotator ACallowayCity::Facing(const FVector& World, float Yaw) { return FRotator(0, Yaw + Twist(ToPlan(World)), 0); }
FVector ACallowayCity::Off(const FVector& World, const FVector& Offset) { return World + Facing(World, 0.f).RotateVector(Offset); }
FTransform ACallowayCity::Bent(const FTransform& Plan, bool bScale)
{
	const FVector At = Plan.GetLocation(); const calloway::FLage L = calloway::Lage(ToCore(At)); FVector Scale = Plan.GetScale3D(); if (bScale) { Scale.X *= L.Mass; Scale.Y *= L.Mass; }
	return FTransform(FRotator(0, L.Dreh, 0).Quaternion() * Plan.GetRotation(), FVector(L.Ort.X * 100.0, L.Ort.Y * 100.0, At.Z), Scale);
}
FVector ACallowayCity::CellCenter(int32 X, int32 Y) { return ToWorld(PlanCell(X, Y)); }
FVector ACallowayCity::HouseDoor(int32 L) { return ToWorld(FromCore(calloway::Haustuer(L))); }
FVector ACallowayCity::StepPoint(int32 L, calloway::EStep Kind) { return ToWorld(FromCore(calloway::Treffpunkt(L, Kind))); }
FVector ACallowayCity::LocationPoint(int32 L) { return ToWorld(FromCore(calloway::Doorstep(L))); }
FVector ACallowayCity::PagePoint(int32 I) { const calloway::FPage P = calloway::Page(I); return ToWorld(PlanCell(P.CellX, P.CellY) + FVector(P.X * 100.f, P.Y * 100.f, 0.f)); }
FVector ACallowayCity::ShopPoint(int32 I) { return ToWorld(FromCore(calloway::ShopDoor(I))); }
FVector ACallowayCity::EstatePoint(int32 I) { return ToWorld(FromCore(calloway::EstateDoor(I))); }
FVector ACallowayCity::HideoutPoint(int32 I) { return ToWorld(FromCore(calloway::HideoutDoor(I))); }
FTransform ACallowayCity::Parking(const FVector& Near)
{
	// Auf der Bruecke: rechts am Bordstein, auf der Seite, auf der man gerade ist
	if (float High; calloway::bruecke::Boden(ToCore(Near), High) && Near.Z > High * 100.f - 150.f)
	{
		namespace Br = calloway::bruecke; float S, Q; Br::Auf(ToCore(Near), S, Q); const float Way = Q >= 0.f ? 1.f : -1.f; S = FMath::Clamp(S, 30.f, Br::kKopf - 14.f); const calloway::FPoint At = Br::Punkt(S, Way * (Br::kFahrbahn - 1.3f));
		return FTransform(FRotator(0, Br::Achse().Dreh + (Way > 0.f ? 0.f : 180.f), 0), FVector(At.X * 100.0, At.Y * 100.0, Br::Hoehe(S) * 100.0));
	}
	const FVector N = ToPlan(Near); FVector P = FromCore(calloway::NearestRoad(ToCore(N)));
	const bool bAlongX = FMath::Abs(FMath::Fmod(FMath::Abs(P.Y) + 1.f, CellSize)) < 2.f;
	// Rechts parken und nie mitten auf einer Kreuzung.
	double& Along = bAlongX ? P.X : P.Y; const double Cell = FMath::FloorToDouble(Along / CellSize) * CellSize; Along = FMath::Clamp(Along, Cell + 1700.0, Cell + CellSize - 1700.0);
	const FVector Dir = bAlongX ? FVector(N.Y >= P.Y ? 1 : -1, 0, 0) : FVector(0, N.X >= P.X ? -1 : 1, 0);
	return Bent(FTransform(Dir.Rotation(), P + FVector(-Dir.Y, Dir.X, 0) * 560.f), false);
}
void ACallowayCity::ShowRoute(const TArray<FVector>& Points)
{
	if (!Navi) return;
	for (int32 I = 0; I < NaviSize; ++I)
	{
		FTransform T(FRotator::ZeroRotator, FVector(0, 0, -5000), FVector(.01f));
		if (I + 1 < Points.Num()) T = FTransform((Points[I + 1] - Points[I]).Rotation(), Points[I] + FVector(0, 0, 3), FVector(2.2f, .22f, .02f));
		Navi->UpdateInstanceTransform(I, T, true, I + 1 == NaviSize, true);
	}
}

UInstancedStaticMeshComponent* ACallowayCity::Batch(const TCHAR* Shape, const TCHAR* Material, bool bCollision, bool bShadow)
{
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(RootComponent);
	C->SetStaticMesh(UCallowayInstance::Shape(Shape));
	C->SetMaterial(0, UCallowayInstance::Material(Material));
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

	UInstancedStaticMeshComponent* Walk = Batch(TEXT("Cube"), TEXT("M_Gehweg"), true, true);
	UInstancedStaticMeshComponent* Lines = Batch(TEXT("Cube"), TEXT("M_Markierung"), false, false);
	Mood(Walk);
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

	const float Block = CellSize - Street;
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
	TArray<FTransform> Fences, Gates, Graves[3]; TArray<FTransform> Springs, Statues; const bool bSpringModel = UCallowayInstance::Model(TEXT("SM_Brunnen")) && UCallowayInstance::Model(TEXT("SM_Denkmal"));
	const bool bLampModel = UCallowayInstance::Model(TEXT("SM_Laterne")) != nullptr; BuildShore(Masts, Solid); const int32 ShoreMasts = Masts.Num(); // die Uferlaternen stehen fest
	for (int32 X = 0; X < CellsX; ++X) for (int32 Y = 0; Y < CellsY; ++Y)
	{
		const FVector C = PlanCell(X, Y); const calloway::EBlock Plot = calloway::Block(X, Y); FirstHouse.Add(Houses.Num());
		Box(Walk, C + FVector(0, 0, 8), FVector(Block, Block, 16));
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
		if (Loc >= 0)
		{
			// Besonderer Ort: eigenes Gebaeude mit grosser Leuchtschrift zur Suedstrasse
			const calloway::FLocation& Place = calloway::Locations()[static_cast<size_t>(Loc)];
			const calloway::FOrtshaus Size = calloway::Ortshaus(Place.Id.c_str(), 1300.f + Face.Low * 45.f + (Loc * 37 % 9) * 90.f); const float H = Size.H, W = Size.W, D = Size.D, Front = C.Y - D * .5f + Size.Y;
			const unsigned Nr = static_cast<unsigned>(X * 1000 + Y * 10); const calloway::FHausform Form = calloway::Wahrzeichen(Place.Id, C.X, C.Y + Size.Y, W, D, H, calloway::WandartFuer(Bezirk, Nr), Nr);
			const int32 Base = Pieces.Num();
			for (const calloway::FTeil& T : Form.Teile)
			{
				Pieces.Add(T); const FVector Foot(T.X, T.Y, T.Z);
				// Der Hochofen glueht: Abstich vorn, Gicht oben. Saeulen und Lichtfront werfen Licht auf die Strasse davor.
				if (T.Form == calloway::ETeil::Hochofen) { Lamp(Foot + FVector(0, -1550, 420), FLinearColor(1.f, .30f, .06f), 2600.f, 4200.f); Lamp(Foot + FVector(200, -1000, 1700), FLinearColor(1.f, .36f, .10f), 1500.f, 3600.f); Lamp(Foot + FVector(1150, 950, 4300), FLinearColor(1.f, .40f, .12f), 1800.f, 4500.f); }
				if (T.Form == calloway::ETeil::Portikus) for (const float K : {-1.f, 1.f}) Lamp(Foot + FVector(K * T.W * .28f, -T.D * .75f, T.H * .22f), FLinearColor(1.f, .74f, .46f), 700.f, 2400.f);
				if (T.Form == calloway::ETeil::Lichtfront) for (const float K : {-1.f, 0.f, 1.f}) Lamp(Foot + FVector(K * T.W * .33f, -T.D * .5f - 260.f, T.H * .2f), K == 0.f ? FLinearColor(1.f, .7f, .35f) : K < 0.f ? FLinearColor(1.f, .08f, .16f) : FLinearColor(.12f, .32f, 1.f), 900.f, 2600.f);
				if (T.Form == calloway::ETeil::Portalkran) Lamp(Foot + FVector(0, 0, T.H * .7f), FLinearColor(1.f, .85f, .62f), 2200.f, 4200.f);
			}
			const bool bYard = calloway::Friedhof(X, Y); Houses.Add({C + FVector(0, Size.Y, 0), W, D, Form.Teile[0].H, Form.Teile[0].Art, -1.f, !bYard, false, true, Form.Flachdach, Form.bFlach, 0.f});
			if (bYard)
			{
				// Friedhof: zwei Wiesen, in der Mitte der Weg zur Kapelle, vorn das Tor, ringsum ein Zaun auf niedriger Mauer, rechts der Blumenladen
				for (const float S : {-1.f, 1.f}) Box(Lawn, C + FVector(S * 1610.f, 0, 12), FVector(2780, 5980, 24));
				const auto Fence = [&](const FVector& From, const FVector& To)
				{
					const FVector Dir = To - From; const float Long = Dir.Size(), Yaw = Dir.Rotation().Yaw; const int32 N = FMath::Max(1, FMath::RoundToInt(Long / 200.f)); const bool bX = FMath::Abs(Dir.X) > FMath::Abs(Dir.Y);
					Box(Trim, C + (From + To) * .5f + FVector(0, 0, 32), bX ? FVector(Long, 30, 64) : FVector(30, Long, 64));
					for (int32 I = 0; I < N; ++I) Fences.Add(Bent(FTransform(FRotator(0, Yaw, 0), C + From + Dir * ((I + .5f) / N) + FVector(0, 0, 64), FVector(Long / N / 200.f, 1, 1)), true));
				};
				Fence(FVector(-2970, -2960, 0), FVector(-640, -2960, 0)); Fence(FVector(640, -2960, 0), FVector(1700, -2960, 0)); Fence(FVector(-2970, -2960, 0), FVector(-2970, 2970, 0)); Fence(FVector(2970, -1500, 0), FVector(2970, 2970, 0)); Fence(FVector(-2970, 2970, 0), FVector(2970, 2970, 0));
				Gates.Add(Bent(FTransform(FRotator(0, -90, 0), C + FVector(0, -2350, 16)), false)); for (const float S : {-1.f, 1.f}) Post(C + FVector(S * 235.f, -2350, 0), .6f);
				Neon(Place.Name, C + FVector(0, -2368, 398), -1.f, 52.f, 420.f, FColor(255, 196, 120));
				for (const calloway::FGrab& T : calloway::Graeber()) { const FVector Foot = C + FVector(T.X * 100.f, T.Y * 100.f, 22); Graves[T.Art].Add(Bent(FTransform(FRotator(0, -90.f + T.Dreh, T.Dreh * .35f), Foot, FVector(T.Gross)), false)); Post(Foot, .5f); }
				for (const calloway::FBaum& T : calloway::Baeume(X, Y)) Tree(ToWorld(C + FVector(T.X * 100.f, T.Y * 100.f, 20)), T.Gross, T.Gross * 977.f);
				for (const float Q : {-1650.f, -350.f}) for (const float S : {-1.f, 1.f}) if (bLampModel) { const FVector Foot = C + FVector(S * 270.f, Q + S * 250.f, 20); Masts.Add(Bent(FTransform(FRotator(0, S > 0.f ? 180.f : 0.f, 0), Foot), false)); LampPosts.Add({Post(Foot, .3f), Spots.Num(), Masts.Last()}); Lamp(Foot - FVector(S * 135.f, 0, -530), FLinearColor(1.f, .7f, .42f), 240.f, 2000.f); }
				// Der Blumenladen ist ein eigenes kleines Haus mit Satteldach
				const auto& Yard = calloway::laden::kHofladen; const float YX = static_cast<float>(C.X) + Yard.X, YY = static_cast<float>(C.Y) + Yard.Y; const int32 Hut = Pieces.Num();
				Pieces.Add({calloway::ETeil::Wand, YX, YY, 16.f, Yard.W, Yard.D, 460.f, Form.Teile[0].Art}); Pieces.Add({calloway::ETeil::Sattel, YX, YY, 476.f, Yard.W + 80.f, Yard.D + 80.f, 330.f});
				for (size_t I = 0; I < calloway::Shops().size(); ++I) if (calloway::Shops()[I].Location == Loc) ShopFront(static_cast<int32>(I), C.Y - 1950.f, 640.f, Hut);
				continue;
			}
			Storefront(FVector(C.X, Front, 0), -1.f, W * .62f, DisplayOf(Place.Id), Frame, Glass, Brass);
			Box(Trim, FVector(C.X, Front - 90, 370), FVector(W * .7f, 200, 36));
			for (const float Pillar : {-.335f, .335f}) Box(Trim, FVector(C.X + Pillar * W, Front - 150, 184), FVector(46, 46, 336));
			Neon(Place.Name, FVector(C.X, Front - 40, 560), -1.f, 270.f, W * .8f, NeonColors[Loc % NeonColors.Num()]);
			Box(Stripe, FVector(C.X, Front - 14, 720), FVector(W * .8f, 10, 9));
			for (size_t I = 0; I < calloway::Shops().size(); ++I) if (calloway::Shops()[I].Location == Loc) ShopFront(static_cast<int32>(I), Front, 640.f, Base);
			for (size_t I = 0; I < calloway::Hideouts().size(); ++I) if (calloway::Hideouts()[I].Location == Loc)
			{
				const FVector H0 = FromCore(calloway::HideoutDoor(static_cast<int>(I))); // schlichte Seitentuer mit einer warmen Lampe
				Box(Trim, FVector(H0.X, Front - 6, 130), FVector(190, 14, 250)); Box(Glass, FVector(H0.X, Front - 14, 125), FVector(120, 8, 215)); Box(Bulb, FVector(H0.X, Front - 26, 275), FVector(40, 30, 14));
				Lamp(FVector(H0.X, Front - 90, 260), FLinearColor(1.f, .6f, .28f), 220.f, 900.f);
			}
			if (!UCallowayInstance::Model(Kits[KLimousine].Model)) Limousine(FVector(C.X + 1500, C.Y - Block * .5f - 230, 0), Paint, Glass, Bulb);
			continue;
		}
		if (Plot == calloway::EBlock::Park)
		{
			// Park: vier Rasenstuecke, Wege als Kreuz, in der Mitte ein Brunnen oder ein Denkmal
			for (const float SX : {-1.f, 1.f}) for (const float SY : {-1.f, 1.f}) Box(Lawn, C + FVector(SX * 1525.f, SY * 1525.f, 12), FVector(2450, 2450, 24));
			Disc(Rounds, C, 1200.f, 26.f);
			if (calloway::Teich(X, Y) && bSpringModel) { const float Edge = calloway::kTeichRadius * 100.f; Disc(Rounds, C, Edge + 55.f, 66.f); Disc(Pond, C, Edge, 68.f); Springs.Add(Bent(FTransform(FRotator::ZeroRotator, C), false)); Post(C, 3.f); }
			else if (calloway::Teich(X, Y)) { const float Edge = calloway::kTeichRadius * 100.f; Disc(Rounds, C, Edge + 55.f, 66.f); Disc(Pond, C, Edge, 68.f); Disc(Rounds, C, 70.f, 190.f); Disc(Rounds, C + FVector(0, 0, 180), 210.f, 26.f); Disc(Pond, C + FVector(0, 0, 180), 190.f, 28.f); Disc(Rounds, C + FVector(0, 0, 200), 30.f, 110.f); }
			else if (bSpringModel) { Statues.Add(Bent(FTransform(FRotator::ZeroRotator, C), false)); Post(C, 4.4f); }
			else { Box(Trim, C + FVector(0, 0, 45), FVector(420, 420, 40)); Box(Trim, C + FVector(0, 0, 80), FVector(330, 330, 40)); Box(Trim, C + FVector(0, 0, 190), FVector(210, 210, 200)); Box(Trim, C + FVector(0, 0, 300), FVector(250, 250, 22)); Box(Trim, C + FVector(0, 0, 640), FVector(105, 105, 660)); Box(Brass, C + FVector(0, 0, 985), FVector(60, 60, 60)); Post(C, 2.6f); }
			for (const calloway::FBaum& T : calloway::Baeume(X, Y)) { const FVector Foot = C + FVector(T.X * 100.f, T.Y * 100.f, FMath::Max(FMath::Abs(T.X), FMath::Abs(T.Y)) > 30.f ? 10.f : 20.f); Tree(ToWorld(Foot), T.Gross, T.Gross * 977.f); }
			for (int32 S = 0; S < 4; ++S)
			{
				const FVector Out(S == 0 ? 1 : S == 2 ? -1 : 0, S == 1 ? 1 : S == 3 ? -1 : 0, 0), Along(-Out.Y, Out.X, 0); const float Strip = calloway::kSaum * 100.f;
				if (calloway::Gruenseite(X, Y, S)) Box(Lawn, C + Out * (Block * .5f + Strip * .5f) + FVector(0, 0, 6), FVector(S % 2 ? Block : Strip, S % 2 ? Strip : Block, 12));
				const FVector Foot = C + Out * 1750.f + Along * 350.f + FVector(0, 0, 16); if (!bLampModel) continue;
				Masts.Add(Bent(FTransform((-Along).Rotation(), Foot), false)); LampPosts.Add({Post(Foot, .3f), Spots.Num(), Masts.Last()}); Lamp(Foot - Along * 135.f + FVector(0, 0, 530), FLinearColor(1.f, .66f, .36f), 300.f, 2200.f);
			}
		}
		// Normaler Block: vier Haeuser oder zusammengelegte Zeilen, dazwischen Gassen, in denen die Buchseiten versteckt sind
		for (int32 I = 0; I < 4; ++I)
		{
			const calloway::FGrund Lot = calloway::Grund(Plot, I); const float Side = I / 2 ? 1.f : -1.f; const FVector At = C + FVector(Lot.X, Lot.Y, 0); const bool bVilla = Face.Shops <= 0.f;
			const float H = 100.f * (Face.Low * R.FRandRange(.8f, 1.35f) + Face.Tall * FMath::Pow(R.FRand(), 2.2f)), W = (bVilla ? 1700.f : 2600.f) + Lot.MehrW - R.FRandRange(0.f, 260.f), D = (bVilla ? 1500.f : 2600.f) + Lot.MehrD - R.FRandRange(0.f, 260.f);
			if (R.FRand() >= .65f) R.RandRange(0, 2); // der Zufall zaehlt weiter wie frueher, damit Tueren und Schilder an ihrem Platz bleiben
			// Aussehen des Hauses: Fassade, Stufen, Dach und Krone kommen aus dem Spielkern
			const unsigned Nr = static_cast<unsigned>(X * 1000 + Y * 10 + I); const int32 Art = calloway::WandartFuer(Bezirk, Nr); const calloway::FHausform Form = calloway::Haus(Bezirk, At.X, At.Y, W, D, H, Art, bVilla, Nr);
			const int32 Base = Pieces.Num(); if (Lot.bDa) for (const calloway::FTeil& T : Form.Teile) Pieces.Add(T);
			if (bVilla) for (int32 K = 0; K < 3; ++K)
			{
				const float S = R.FRandRange(2.4f, 3.8f), Yaw = R.FRandRange(0.f, 360.f); if (Lot.bDa) Tree(ToWorld(At + FVector((K - 1) * 900.f, Side * (D * .5f + 330.f), 12)), S / 3.4f, Yaw);
			}
			const bool bShop = R.FRand() < Face.Shops; int32 Show = (X * 7 + Y * 13 + I * 5) % Tor; // Auslage passend zum Schild, sonst bunt gemischt
			if (Own >= 0 && I == 0) ShopFront(Own, At.Y - D * .5f, 1300.f, Base);
			if (Estate >= 0 && I == 0)
			{
				// Club: Leuchtschrift, Lichtkante und roter Teppich. Wohnung: ruhiger Eingang mit Vordach und warmem Licht.
				const calloway::FEstate& E = calloway::Estates()[static_cast<size_t>(Estate)]; const FVector E0 = FromCore(calloway::EstateDoor(Estate)); const double Face0 = At.Y - D * .5f;
				Box(Trim, FVector(E0.X, Face0 - 6, 150), FVector(260, 14, 290)); Box(Glass, FVector(E0.X, Face0 - 14, 140), FVector(190, 8, 250)); Box(Trim, FVector(E0.X, Face0 - 90, 320), FVector(E.Club ? 900 : 380, 190, 20));
				Lamp(FVector(E0.X, Face0 - 110, 290), E.Club ? FLinearColor(1.f, .18f, .3f) : FLinearColor(1.f, .62f, .3f), E.Club ? 520.f : 300.f, 1300.f);
				if (E.Club) { Neon(E.Name, FVector(E0.X, Face0 - 60, 430), -1.f, 180.f, 1500.f, NeonColors[(Estate + 1) % NeonColors.Num()]); Box(Stripe, FVector(E0.X, Face0 - 188, 332), FVector(900, 8, 8)); }
			}
			if (R.FRand() < Face.Signs)
			{
				struct FName0 { const char* Text; EDisplay Show; }; // Umlaute als UTF-8-Bytes, wie im Schilderblatt
				static const FName0 Names[] = {{"HOTEL", Halle}, {"KINO", Halle}, {"JAZZ", Bar}, {"CAF\303\211", Baeckerei}, {"PFANDHAUS", Pfand}, {"NACHTCLUB", Bar}, {"BILLARD", Bar}, {"APOTHEKE", Apotheke}, {"BLUMEN", Blumen}, {"TANZ", Bar}, {"B\303\204CKEREI", Baeckerei}, {"RADIO", Radio}};
				const int32 Pick = R.RandRange(0, 11); const FColor Tone = NeonColors[R.RandRange(0, NeonColors.Num() - 1)]; Show = Names[Pick].Show;
				if (Lot.bDa && ((Own < 0 && Estate < 0) || I != 0)) Neon(Names[Pick].Text, At + FVector(0, Side * (D * .5f + 30), 470), Side, 175.f, FMath::Min(W * .8f, 2100.f), Tone);
			}
			if (!Lot.bDa) continue;
			const float Step = Lot.MehrW > 0.f ? 1400.f : 0.f; const bool bSpecial = (Own >= 0 || Estate >= 0) && I == 0; Houses.Add({At, W, D, FMath::Min(H, Form.Teile[0].H), Art, Side, bShop || bSpecial, bVilla, false, Form.Flachdach, Form.bFlach, Step});
			if (bShop && !bSpecial) for (const float K : {-1.f, 1.f}) if (Step > 0.f || K > 0.f) Storefront(At + FVector(K * Step, Side * D * .5f, 0), Side, FrontWidth(W), K > 0.f ? Show : (Show + 5) % Tor, Frame, Glass, Brass);
		}
	}
	FirstHouse.Add(Houses.Num());
	for (const calloway::FTeil& T : calloway::Hafenbauten()) Pieces.Add(T);
	const int32 OnPlan = Pieces.Num(); for (const calloway::FTeil& T : calloway::Ferne()) if (T.Form != calloway::ETeil::Fern) Pieces.Add(T); // die Haeuser drueben sind ein einziges Netz
	BuildBridge(Solid); BuildPieces(OnPlan); BuildFarShore();
	for (const calloway::FBaum& T : calloway::Uferbaeume()) if (!calloway::bruecke::ImWeg({T.X, T.Y}, 5.f)) Tree(FVector(T.X * 100.f, T.Y * 100.f, 0), T.Gross, T.Gross * 977.f);
	if (!Swarm(TEXT("SM_Baum"), Trees, 90000.f, true)) for (const FTransform& T : Trees) { const float S = 3.f * T.GetScale3D().X; Pole->AddInstance(FTransform(T.GetRotation(), T.GetLocation() + FVector(0, 0, 150), FVector(.25f, .25f, 3.f))); Leaves->AddInstance(FTransform(T.GetRotation(), T.GetLocation() + FVector(0, 0, 420), FVector(S, S * .9f, S * 1.15f))); }
	// Schornsteine und Wassertuerme sieht man von weitem, sie stehen immer da
	TArray<FTransform> Tanks, Chimneys; FRandomStream Q(1931);
	for (const FHouse& H : Houses) if (!H.bPlace && H.bFlat && H.Roof <= 3200.f)
	{
		const FVector Roof = H.At + FVector(0, 0, H.Roof + 60.f); const float DX = H.W * .5f - 260.f, DY = H.D * .5f - 260.f; const bool bTank = !H.bVilla && H.Roof > 1300.f && Q.FRand() < .34f;
		if (bTank) Tanks.Add(Bent(FTransform(FRotator(0, Q.FRandRange(0.f, 90.f), 0), Roof + FVector(Q.FRandRange(-.5f, .5f) * DX, Q.FRandRange(-.5f, .5f) * DY, 0)), false));
		for (int32 K = Q.RandRange(H.bVilla ? 1 : 0, 2); K > 0; --K) Chimneys.Add(Bent(FTransform(FRotator(0, Q.FRand() < .5f ? 0 : 90, 0), Roof + FVector((K == 1 ? -1.f : 1.f) * DX, (Q.FRand() < .5f ? -1.f : 1.f) * DY, 0)), false));
	}
	Swarm(TEXT("SM_Zaun"), Fences, 14000.f, true); Swarm(TEXT("SM_Friedhofstor"), Gates, 30000.f, true); Swarm(TEXT("SM_Grab_Rund"), Graves[0], 16000.f, true); Swarm(TEXT("SM_Grab_Kreuz"), Graves[1], 16000.f, true); Swarm(TEXT("SM_Grab_Stele"), Graves[2], 16000.f, true);
	Swarm(TEXT("SM_Brunnen"), Springs, 60000.f, true); Swarm(TEXT("SM_Denkmal"), Statues, 60000.f, true); Swarm(TEXT("SM_Wasserturm"), Tanks, 90000.f, true); Swarm(TEXT("SM_Schornstein"), Chimneys, 60000.f, false);
	// Strassen: Mittelstreifen und Laternen, erst alle in X-Richtung, dann alle in Y-Richtung
	TArray<FTransform> Modern; TArray<FMast> ModernPosts; const bool bModern = bLampModel && UCallowayInstance::Model(TEXT("SM_Leuchte")) != nullptr;
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		const int32 NLine = Axis ? CellsX : CellsY, NCell = Axis ? CellsY : CellsX; const float Long = NCell * CellSize;
		const auto Turn = [Axis](float Along, float Across, float Z) { return Axis ? FVector(Across, Along, Z) : FVector(Along, Across, Z); };
		const auto Size = [Axis](float Along, float Across, float Z) { return Axis ? FVector(Across, Along, Z) : FVector(Along, Across, Z); };
		for (int32 I = 0; I <= NLine; ++I)
		{
			const float S = (I - NLine * .5f) * CellSize;
			for (int32 K = 0; K < NCell; ++K)
			{
				const float Mid = K * CellSize - Long * .5f + CellSize * .5f;
				if (!Cobbled(Axis, I - NLine / 2)) for (float T = -2400.f; T <= 2400.f; T += 800.f) Box(Lines, Turn(Mid + T, S, 1), Size(320, 16, 2));
				for (const float Off : {-1700.f, 1700.f})
				{
					const FVector Foot = Turn(Mid + Off, S + Street * .5f + 60.f, 0);
					if (bLampModel)
					{
						// Der Schwanenhals zeigt zur Strasse. Das Hindernis ist ein unsichtbarer Pfosten.
						// An Asphaltstrassen stehen neue Leuchten, am Kopfsteinpflaster die alten. Das Licht haengt an derselben Stelle.
						const bool bNew = bModern && !Cobbled(Axis, I - NLine / 2); TArray<FTransform>& Row = bNew ? Modern : Masts;
						Row.Add(Bent(FTransform(FRotator(0, Axis ? 180 : -90, 0), Foot), false)); (bNew ? ModernPosts : LampPosts).Add({Post(Foot, .3f), Spots.Num(), Row.Last()});
						Lamp(Foot + Turn(0, -135, 530), bNew ? FLinearColor(1.f, .74f, .48f) : FLinearColor(1.f, .66f, .36f), 300.f, 2200.f); continue;
					}
					Pole->AddInstance(Bent(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 300), FVector(.12f, .12f, 6.f)), false));
					Box(Bulb, Foot + Turn(0, -110, 596), Size(34, 120, 12)); Box(Trim, Foot + Turn(0, -80, 606), Size(12, 170, 8));
					Lamp(Foot + Turn(0, -130, 560), FLinearColor(1.f, .66f, .36f), 300.f, 2200.f);
				}
			}
		}
	}
	for (const bool bNew : {false, true}) if (UInstancedStaticMeshComponent* M = Swarm(bNew ? TEXT("SM_Leuchte") : TEXT("SM_Laterne"), bNew ? Modern : Masts, 32000.f, true))
	{
		const TArray<FMast>& Row = bNew ? ModernPosts : LampPosts; Mood(M, M->GetMaterialIndex(TEXT("Laternenlicht")));
		for (int32 I = 0; I < Row.Num(); ++I) { FLoose L; L.Kit = bNew ? -2 : -1; L.Part = M; L.Index = (bNew ? 0 : ShoreMasts) + I; L.Wall = Solid; L.WallIndex = Row[I].Post; L.Where = Row[I].At; L.WallAt = FTransform(FRotator::ZeroRotator, L.Where.GetLocation() + FVector(0, 0, 150), FVector(.3f, .3f, 3.f)); L.Spot = Row[I].Spot; L.Candela = Spots[L.Spot].Candela; Looses.Add(L); }
	}
	// Zebrastreifen und Haltelinien an jeder Ampel, genau dort, wo die Leute hinueber gehen
	for (int32 X = 1; X < CellsX; ++X) for (int32 Y = 1; Y < CellsY; ++Y) if (HasSignal(X, Y)) for (int32 D = 0; D < 4; ++D)
	{
		const bool bX = D % 2 == 0; const float Way = D < 2 ? 1.f : -1.f; const FVector Mid((X - CellsX * .5f) * CellSize, (Y - CellsY * .5f) * CellSize, 1.f);
		const auto At = [&](float Along, float Across) { return Mid + (bX ? FVector(Along * Way, Across * Way, 0) : FVector(-Across * Way, Along * Way, 0)); };
		for (int32 K = -6; K <= 6; ++K) Box(Lines, At(-1195.f, K * 148.f), bX ? FVector(270, 62, 2) : FVector(62, 270, 2));
		Box(Lines, At(-1395.f, 490.f), bX ? FVector(36, 900, 2) : FVector(900, 36, 2));
	}
	// Ampeln stehen hinter der Kreuzung rechts, der Arm ragt ueber die Fahrbahn. So sieht man sie auch noch, wenn man an der Linie steht.
	if (UCallowayInstance::Model(TEXT("SM_Ampel"))) for (int32 Group = 0; Group < 2; ++Group)
	{
		TArray<FTransform> Row; TArray<int32> Posts;
		for (int32 X = 1; X < CellsX; ++X) for (int32 Y = 1; Y < CellsY; ++Y) if (HasSignal(X, Y)) for (int32 D = 0; D < 4; ++D)
		{
			if (calloway::ampel::Gruppe(X, Y, D % 2 == 0) != Group) continue;
			const FVector F(D == 0 ? 1 : D == 2 ? -1 : 0, D == 1 ? 1 : D == 3 ? -1 : 0, 0), Right(-F.Y, F.X, 0), Foot = FVector((X - CellsX * .5f) * CellSize, (Y - CellsY * .5f) * CellSize, 0) + (F + Right) * (Street * .5f + 62.f);
			Row.Add(Bent(FTransform(FRotator(0, D * 90.f - 90.f, 0), Foot), false)); Posts.Add(Post(Foot, .28f));
		}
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

void ACallowayCity::BuildShore(TArray<FTransform>& Masts, UInstancedStaticMeshComponent* Solid)
{
	// Sichtbarer Boden: je Feld eine gedrehte Platte, etwas groesser als das Feld, dazu Streifen am Stadtrand. Gelaufen und gefahren wird auf unsichtbaren Platten darunter, die am Wasser aufhoeren.
	BuildGround();
	UInstancedStaticMeshComponent* Ground = Batch(TEXT("Cube"), TEXT("M_NasserAsphalt"), false, false); Mood(Ground);
	for (int32 X = -1; X <= CellsX; ++X) for (int32 Y = -1; Y <= CellsY; ++Y)
	{
		const bool bEdgeX = X < 0 || X == CellsX, bEdgeY = Y < 0 || Y == CellsY; FVector P = PlanCell(X, Y);
		if (bEdgeX) P.X = (X < 0 ? -1.f : 1.f) * (CellsX * CellSize * .5f + 800.f);
		if (bEdgeY) P.Y = (Y < 0 ? -1.f : 1.f) * (CellsY * CellSize * .5f + 800.f);
		const calloway::FLage L = calloway::Biegung(ToCore(P)); Ground->AddInstance(FTransform(FRotator(0, L.Dreh, 0), FVector(L.Ort.X * 100.0, L.Ort.Y * 100.0, -50), FVector((bEdgeX ? 1800.f : CellSize + 300.f) * L.Mass, (bEdgeY ? 1800.f : CellSize + 300.f) * L.Mass, 100) / 100.f));
	}
	// Vom Stadtrand bis ans Wasser: Pflaster, darauf die Wiesen, aussen die Kaimauer. Bruestung und Leitern baut BuildRim.
	FPanels Pave, Green, Quay, Walk; TArray<FTransform> Benches; const auto At = [](const calloway::FPoint& P, float Z) { return FVector(P.X * 100.f, P.Y * 100.f, Z); }; const FVector Up(0, 0, 1);
	const std::vector<calloway::FUfer>& Line = calloway::Ufer();
	for (size_t I = 0; I < Line.size(); ++I)
	{
		const calloway::FUfer& P = Line[I]; const calloway::FUfer& Q = Line[(I + 1) % Line.size()]; Quad(Pave, At(P.Innen, -2), At(P.Aussen, -2), At(Q.Aussen, -2), At(Q.Innen, -2), Up);
		if (P.bWiese && Q.bWiese) Quad(Green, At(P.Wiese0, 4), At(P.Wiese1, 4), At(Q.Wiese1, 4), At(Q.Wiese0, 4), Up);
		const FVector A = At(P.Aussen, 0), B = At(Q.Aussen, 0), Along = B - A; const float Long = static_cast<float>(Along.Size2D()); if (Long < 1.f) continue;
		const FVector Sea = FVector(Along.Y, -Along.X, 0) / Long; Quad(Quay, B, A, A - Up * 900.f, B - Up * 900.f, Sea);
		// Uferweg: sechs Meter Gehweg an der Bruestung, darauf Laternen und Baenke mit Blick aufs Wasser
		if (P.bWiese && Q.bWiese)
		{
			const FVector InP = (At(P.Innen, 0) - A).GetSafeNormal2D(), InQ = (At(Q.Innen, 0) - B).GetSafeNormal2D(); Quad(Walk, A + Up * 3.f, B + Up * 3.f, B + InQ * 620.f + Up * 3.f, A + InP * 620.f + Up * 3.f, Up);
			if (calloway::bruecke::ImWeg(ToCore(A), 12.f)) continue; // hier geht es auf die Bruecke
			if (I % 2 == 0) { const FVector Foot = A + InP * 560.f; Masts.Add(FTransform(Sea.Rotation(), Foot)); Solid->AddInstance(FTransform(FRotator::ZeroRotator, Foot + Up * 150.f, FVector(.3f, .3f, 3.f))); Spots.Add({Foot + Sea * 135.f + Up * 530.f, FLinearColor(1.f, .66f, .36f), 300.f, 2200.f}); }
			else Benches.Add(FTransform(Sea.Rotation(), A + InP * 430.f + Up * 3.f));
		}
	}
	Finish(Pave, TEXT("M_NasserAsphalt"), true); Mood(PanelMeshes.Last()); Finish(Green, TEXT("M_Rasen")); Mood(PanelMeshes.Last()); Finish(Quay, TEXT("M_Stein"), true); Finish(Walk, TEXT("M_Gehweg")); Mood(PanelMeshes.Last()); Swarm(TEXT("SM_Bank"), Benches, 9000.f, true); BuildRim();
}

void ACallowayCity::Indoors(bool bOn)
{
	bIndoors = bOn; NextWorld = 0.f; for (USceneComponent* C : {static_cast<USceneComponent*>(Moon.Get()), static_cast<USceneComponent*>(Skyglow.Get()), static_cast<USceneComponent*>(Fill.Get()), static_cast<USceneComponent*>(Sky.Get()), static_cast<USceneComponent*>(Dome.Get())}) if (C) C->SetVisibility(!bOn);
	if (Rain) Rain->SetVisibility(!bOn && !bShelter && World0.Regen > .02f);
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
	ShopRooms.Add(Room); SwingDoor(Shop, 0.f, false); return true;
}
const ACallowayCity::FShopRoom* ACallowayCity::ShopRoom(int32 Shop) const { for (const FShopRoom& R : ShopRooms) if (R.Shop == Shop) return &R; return nullptr; }
FTransform ACallowayCity::ShopFrame(int32 Shop) const { const FShopRoom* R = ShopRoom(Shop); return R ? R->At : FTransform(Facing(ShopPoint(Shop), 0.f), ShopPoint(Shop)); }
bool ACallowayCity::AtShop(const FVector& Plan) const { for (const FShopRoom& R : ShopRooms) if (FMath::Abs(R.Plan.X - Plan.X) * R.Mass < calloway::laden::kFrontHalb + 100.f && FMath::Abs(R.Plan.Y - Plan.Y) < 60.) return true; return false; }
void ACallowayCity::SwingDoor(int32 Shop, float Open, bool bShut)
{
	const FShopRoom* R = ShopRoom(Shop); if (!R || !ShopLeaves.IsValidIndex(R->Leaf + 2)) return;
	const double Turn = 96.0 * FMath::SmoothStep(0.f, 1.f, Open); // beide Fluegel gehen nach innen auf
	for (int32 I = 0; I < 2; ++I) ShopLeaves[R->Leaf + I]->SetWorldTransform(FTransform(FRotator(0, I ? 180.0 - Turn : Turn, 0), FVector(I ? calloway::laden::kTuerHalb : -calloway::laden::kTuerHalb, -18, 0)) * R->At);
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
	World0 = In; const float Day = bIndoors ? 0.f : In.Tag, T = GetWorld()->GetTimeSeconds(); const bool bFlash = Blitz > .001f || LastFlash > .001f; const auto Tone = [](const calloway::FTon& C) { return FLinearColor(C.R, C.G, C.B); };
	// Helligkeit im Schatten: nachts ein Hauch, am Tag so viel, wie ein heller Himmel gibt. Wolken nehmen der Sonne Kraft, dem Himmel kaum.
	const float Glow0 = .38f * (1.f - In.Tag) + 1.6f * In.Tag;
	if (bFlash) { Skyglow->SetIntensity(Glow0 + 9.f * Blitz); LastFlash = Blitz; }
	if (T < NextWorld && !bNow) { if (bFlash) for (UMaterialInstanceDynamic* M : Moods) if (M) M->SetScalarParameterValue(TEXT("Blitz"), Blitz); return; }
	NextWorld = T + .5f; Lamps = In.Laternen; Skyglow->SetIntensity(Glow0 + 9.f * Blitz);
	// Richtung zur Sonne und zum Mond: genau gegen die Laufrichtung ihres Lichts
	const auto Toward = [](float High, float Yaw) { const FVector D = -FRotator(-High, Yaw, 0.f).Vector(); return FLinearColor(D.X, D.Y, D.Z); };
	const FLinearColor Light = Tone(In.LichtTon); Moon->SetWorldRotation(FRotator(-In.Hoch, In.Seit, 0.f)); Moon->SetIntensity(In.LichtStark); Moon->SetLightColor(Light);
	const FLinearColor Shade = FMath::Lerp(FLinearColor(.10f, .22f, .84f), FLinearColor(.74f, .82f, 1.f), In.Tag); Skyglow->SetLightColor(Shade); Fill->SetLightColor(Shade);
	Skyglow->SetWorldRotation(FRotator(-FMath::Lerp(55.f, 38.f, In.Tag), In.Tag > .02f ? In.Seit + 138.f : -130.f, 0.f)); Fill->SetWorldRotation(FRotator(-24.f, In.Seit - 112.f, 0.f)); Fill->SetIntensity(1.3f * In.Tag); Fill->SetVisibility(!bIndoors && In.Tag > .02f);
	Sky->SetIntensity(FMath::Lerp(1.2f, 2.f, Day)); Sky->SetLowerHemisphereColor(Tone(In.Horizont) * (.30f * Day));
	const FLinearColor Glare = In.bSonne ? Light * (In.LichtStark / 7.5f) : FLinearColor(0.f, 0.f, 0.f);
	struct FSet { const TCHAR* Name; float Value; }; const FSet Values[] = {{TEXT("Feucht"), In.Nass}, {TEXT("Regen"), In.Regen}, {TEXT("Menge"), In.Regen}, {TEXT("Licht"), In.Fenster}, {TEXT("Lampen"), In.Laternen}, {TEXT("Hell"), FMath::Max(In.Laternen, .04f)},
		{TEXT("Phase"), In.MondPhase}, {TEXT("Wolken"), In.Wolken}, {TEXT("Sterne"), In.Sterne}, {TEXT("Tag"), In.Tag}, {TEXT("Blitz"), Blitz}, {TEXT("Dunst"), In.Nebel}};
	for (UMaterialInstanceDynamic* M : Moods) if (M) for (const FSet& S : Values) M->SetScalarParameterValue(S.Name, S.Value);
	if (UMaterialInstanceDynamic* M = Dome ? Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0)) : nullptr)
	{
		M->SetVectorParameterValue(TEXT("Zenit"), Tone(In.Zenit)); M->SetVectorParameterValue(TEXT("Horizont"), Tone(In.Horizont)); M->SetVectorParameterValue(TEXT("SonneFa"), Glare);
		M->SetVectorParameterValue(TEXT("Sonne"), Toward(In.SonneHoch, In.SonneSeit)); M->SetVectorParameterValue(TEXT("Mond"), Toward(In.MondHoch, In.MondSeit));
	}
	// Nebel: klare Luft laesst die andere Uferseite sehen, bei Regen verschwindet sie im Dunst
	Fog->SetFogInscatteringColor(Tone(In.Horizont)); Fog->SetFogDensity(FMath::Lerp(FMath::Lerp(.0045f, .003f, Day), .028f, FMath::Clamp(FMath::Max(In.Regen * 1.33f, In.Wolken * .22f), 0.f, 1.f)) + .055f * In.Nebel * In.Nebel); Fog->SetVolumetricFogExtinctionScale(FMath::Lerp(1.4f, .7f, Day));
	FPostProcessSettings& P = Look->Settings; P.AutoExposureMinBrightness = FMath::Lerp(-1.f, .2f, Day); P.AutoExposureMaxBrightness = FMath::Lerp(2.f, 3.4f, Day); P.AutoExposureBias = FMath::Lerp(-.4f, .62f, Day);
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
	TArray<FTransform> Sights[calloway::kOrtmodelle], Smoke; constexpr int32 FirstSight = static_cast<int32>(calloway::ETeil::Hochofen);
	TArray<FTransform> Roofs[6]; constexpr int32 FirstRoof = static_cast<int32>(calloway::ETeil::Sattel);
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		const calloway::FTeil& T = Pieces[I]; const auto Place = [I, OnPlan](const FTransform& At) { return I < OnPlan ? Bent(At, true) : At; };
		if (const int32 Kind = static_cast<int32>(T.Form) - FirstRoof; Kind >= 0 && Kind < 6) { Roofs[Kind].Add(Place(FTransform(FRotator(0, T.Dreh, 0), FVector(T.X, T.Y, T.Z), FVector(T.W, T.D, T.H) / 100.f))); continue; }
		if (const int32 Kind = static_cast<int32>(T.Form) - FirstSight; Kind >= 0 && Kind < calloway::kOrtmodelle) { Sights[Kind].Add(Place(FTransform(FRotator(0, T.Dreh, 0), FVector(T.X, T.Y, T.Z), FVector(T.W, T.D, T.H) / 100.f))); continue; }
		if (T.Form == calloway::ETeil::Dampf) { Smoke.Add(Place(FTransform(FRotator::ZeroRotator, FVector(T.X, T.Y, T.Z + T.H * .5f), FVector(T.W, T.D, T.H) / 100.f))); continue; }
		UInstancedStaticMeshComponent* To = Stone;
		switch (T.Form)
		{
		case calloway::ETeil::Wand: To = Walls[T.Art]; break;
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
		To->AddInstance(Place(FTransform(FRotator(T.Neigung, T.Dreh, 0), FVector(T.X, T.Y, T.Z + T.H * .5f), FVector(T.W, T.D, T.H) / 100.f)));
	}
	const TCHAR* const RoofModels[] = {TEXT("SM_Dach_Sattel"), TEXT("SM_Dach_Walm"), TEXT("SM_Dach_Mansarde"), TEXT("SM_Dach_Krone"), TEXT("SM_Dach_Spitze"), TEXT("SM_Dach_Kuppel")};
	for (int32 I = 0; I < 6; ++I) if (UInstancedStaticMeshComponent* Roof = Swarm(RoofModels[I], Roofs[I], 420000.f, true)) for (const TCHAR* Slot : {TEXT("Kronenlicht"), TEXT("Fensterlicht")}) Mood(Roof, Roof->GetMaterialIndex(Slot));
	for (int32 I = 0; I < calloway::kOrtmodelle; ++I) if (UInstancedStaticMeshComponent* Sight = Swarm(*(FString(TEXT("SM_Ort_")) + UStr(calloway::Ortmodell(static_cast<calloway::ETeil>(FirstSight + I)).Name)), Sights[I], 420000.f, true)) for (const TCHAR* Slot : {TEXT("Kronenlicht"), TEXT("Fensterlicht"), TEXT("Zifferblatt")}) if (const int32 At = Sight->GetMaterialIndex(Slot); At >= 0) Mood(Sight, At);
	if (Smoke.Num() > 0) Batch(TEXT("Cylinder"), TEXT("M_Dampf"), false, false)->AddInstances(Smoke, false);
	Pieces.Empty();
}
void ACallowayCity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const float T = GetWorld()->GetTimeSeconds();
	if (T > NextLights) { NextLights = T + .12f; UpdateLights(Cam->GetCameraLocation() + Cam->GetCameraRotation().Vector() * 2500.f); }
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
void ACallowayCity::UpdatePatches(const FVector& Eye)
{
	// Rundum drei Felder und noch einmal zwei um den Punkt, an dem man in drei Sekunden ist: Beim Fahren steht alles, bevor man es sieht.
	const FVector P0 = ToPlan(Eye); const double Now = GetWorld()->GetTimeSeconds(), Span = Now - PatchTime; const bool bJump = FVector::Dist2D(P0, PatchEye) > 6000.0;
	if (bJump) PatchWay = FVector::ZeroVector; else if (Span > .001) PatchWay = FMath::Lerp(PatchWay, (P0 - PatchEye) / Span, FMath::Min(1.0, Span * 4.0));
	PatchEye = P0; PatchTime = Now; const FVector P1 = P0 + FVector(PatchWay.X, PatchWay.Y, 0).GetClampedToMaxSize(9000.0) * 3.0;
	const auto CellAt = [](const FVector& P) { return FIntVector(FMath::FloorToInt32(P.X / CellSize + CellsX * .5f), FMath::FloorToInt32(P.Y / CellSize + CellsY * .5f), 0); };
	const FIntVector C0 = CellAt(P0), C1 = CellAt(P1); const auto Off = [](const FIntVector& C, int32 X, int32 Y) { return FMath::Max(FMath::Abs(X - C.X), FMath::Abs(Y - C.Y)); };
	bool bNone = true; bool bThere[CellsX * CellsY] = {};
	for (int32 I = Patches.Num() - 1; I >= 0; --I)
	{
		const int32 Cell = Patches[I].Cell, X = Cell % CellsX, Y = Cell / CellsX; if (Off(C0, X, Y) > 4 && Off(C1, X, Y) > 3) { DropPatch(I); continue; }
		bThere[Cell] = true; bNone &= Off(C0, X, Y) > 1;
	}
	// Je Aufruf ein Feld, das naechste zuerst. Am Anfang und nach einem Sprung alle auf einmal, da ist das Bild noch schwarz.
	bBuilt = false;
	for (int32 Many = bNone ? 49 : 1; Many > 0; --Many)
	{
		int32 BX = -1, BY = -1; double Best = 1e18;
		for (int32 X = 0; X < CellsX; ++X) for (int32 Y = 0; Y < CellsY; ++Y) if ((Off(C0, X, Y) <= 3 || Off(C1, X, Y) <= 2) && !bThere[X + Y * CellsX])
		{
			const FVector C = PlanCell(X, Y); const double Far = FMath::Min(FVector::Dist2D(C, P0), FVector::Dist2D(C, P1) * 1.2); if (Far < Best) { Best = Far; BX = X; BY = Y; }
		}
		if (BX < 0) { bBuilt = true; return; }
		BuildPatch(BX, BY); bThere[BX + BY * CellsX] = true;
	}
}
/** Laedt vorab alles, was unterwegs auftaucht, und haelt es fest. Sonst stockt das Bild, wenn ein Modell zum ersten Mal gebraucht wird. */
void ACallowayCity::Warm()
{
	const auto Hold = [this](UObject* O) { if (O) Warmed.Add(O); };
	for (const FKit& K : Kits) Hold(UCallowayInstance::Model(K.Model));
	for (const TCHAR* Name : {TEXT("SM_Leuchte"), TEXT("SM_Laterne"), TEXT("SM_Baum")}) Hold(UCallowayInstance::Model(Name));
	for (const TCHAR* Name : {TEXT("M_Kennzeichen_Park"), TEXT("M_Dampf"), TEXT("M_Stein"), TEXT("M_Dunkel")}) Hold(UCallowayInstance::Material(Name));
	for (const TCHAR* Name : {TEXT("Platsch"), TEXT("Schwimmzug"), TEXT("Blech"), TEXT("Kiste"), TEXT("Scherben")}) Hold(UCallowayInstance::Sound(Name));
}
void ACallowayCity::DropPatch(int32 Index)
{
	for (int32 I = PatchParts.Num() - 1; I >= 0; --I) if (PartCell[I] == Patches[Index].Cell) { if (PatchParts[I]) PatchParts[I]->DestroyComponent(); PatchParts.RemoveAt(I); PartCell.RemoveAt(I); }
	Looses.RemoveAll([Cell = Patches[Index].Cell](const FLoose& L) { return L.Cell == Cell; });
	Patches.RemoveAt(Index);
}
/** Baut ein Feld aus. Der Zufall haengt nur am Feld, deshalb steht beim Wiederkommen alles am selben Platz. */
void ACallowayCity::BuildPatch(int32 X, int32 Y)
{
	const int32 Cell = X + Y * CellsX, Order = X * CellsY + Y; FRandomStream R(7001 + Cell * 13); FPatch Patch; Patch.Cell = Cell;
	TArray<FTransform> To[KitCount]; TArray<FTransform> Block, Steam; const int32 First = Looses.Num(); const FVector C = PlanCell(X, Y); const bool bPark = calloway::Block(X, Y) == calloway::EBlock::Park; const float Edge = (CellSize - Street) * .5f;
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
	const FVector One(1.); bool bPlace = false, bVilla = false; int32 Loc0 = -1; for (int32 I = 0; I < calloway::kLocations; ++I) if (calloway::Locations()[static_cast<size_t>(I)].CellX == X && calloway::Locations()[static_cast<size_t>(I)].CellY == Y) Loc0 = I;
	for (int32 I = FirstHouse[Order]; I < FirstHouse[Order + 1]; ++I)
	{
		const FHouse& H = Houses[I]; bPlace |= H.bPlace; bVilla |= H.bVilla; const calloway::FWandart& G = calloway::Wandart(H.Art); const float East = H.At.X > C.X ? 0.f : 180.f; // die Seite zur Querstrasse
		const bool bStairs = !H.bPlace && !H.bVilla && H.H > 1400.f && R.FRand() < .5f, bDoor = !H.bPlace && R.FRand() < .7f; const float StairAt = (R.FRand() < .5f ? 1.f : -1.f) * H.D * .27f;
		for (int32 S = 0; S < 4; ++S)
		{
			// 0 Osten, 1 Norden, 2 Westen, 3 Sueden
			const float Yaw = S * 90.f; const bool bX = S % 2 == 0, bFront = !bX && (S == 1) == (H.Side > 0.f), bCross = bX && (FMath::Abs(Yaw - East) < 1.f || FMath::Abs(H.At.X - C.X) < 1.f); // lange Zeilen grenzen an beide Querstrassen
			const FVector Out = bX ? FVector(S == 0 ? 1 : -1, 0, 0) : FVector(0, S == 1 ? 1 : -1, 0), Along = bX ? FVector(0, 1, 0) : FVector(1, 0, 0), Foot = H.At + Out * ((bX ? H.W : H.D) * .5f);
			const float Half = (bX ? H.D : H.W) * .5f; const double Mid = bX ? H.At.Y : H.At.X; const bool bEntry = (bFront && !H.bShop) || (bCross && bDoor);
			if (bEntry) Put(KEingang, Foot + FVector(0, 0, 16), Yaw, One);
			if (bFront && H.bShop && !H.bPlace && R.FRand() < .55f) for (const float Half0 : {-1.f, 1.f}) if (H.Step > 0.f || Half0 > 0.f) { const float Wide = FrontWidth(H.W); const int32 N = FMath::Max(1, FMath::RoundToInt(Wide / 240.f)); for (int32 K = 0; K < N; ++K) Put(KMarkise, Foot + Out * 40.f + Along * (Half0 * H.Step + (K + .5f) * Wide / N - Wide * .5f) + FVector(0, 0, 350), Yaw, FVector(1, Wide / N / 100.f, .8f)); }
			const int32 Floors = FMath::Min(FMath::FloorToInt32(H.H / Storey), 9);
			if (bCross && bStairs) for (int32 F = 1; F < FMath::Min(Floors, 8); ++F) Put(KFeuertreppe, Foot + Along * StairAt + FVector(0, 0, F * Storey + 20.f), Yaw + 0.f, One);
			// Rahmen genau um die gemalten Fenster: gleiches Raster wie im Fassadenmaterial
			for (int32 K = FMath::FloorToInt32((Mid - Half) / G.Breite); K <= FMath::FloorToInt32((Mid + Half) / G.Breite); ++K)
			{
				const double U = (K + .5) * G.Breite, Off = U - Mid, Wide = G.Breite * G.Offen;
				if (FMath::Abs(Off) + Wide * .75 > Half)
				{	// Hier waere das Fenster an der Hausecke abgeschnitten: ein Mauerstreifen verdeckt es
					const double From = FMath::Abs(Off) - Wide * .5 - 10., Base = bFront && H.bShop ? Storey : 16.; const double High = FMath::Min<double>(H.H, Floors * Storey) - Base;
					if (From < Half && High > 0.) Put(KLisene, Foot + Along * ((Off < 0. ? -.5 : .5) * (From + Half)) + FVector(0, 0, Base), Yaw, FVector(1.f, (Half - From) / 100., High / 100.));
					continue;
				}
				for (int32 F = 0; F < Floors; ++F)
				{
					if (F == 0 && ((bFront && H.bShop && FMath::Abs(FMath::Abs(Off) - H.Step) < (H.bPlace ? H.W * .35f : FrontWidth(H.W) * .5f) + 170.0) || (bEntry && FMath::Abs(Off) < 118.0 + G.Breite * G.Offen * .5))) continue;
					if ((F + 1) * Storey > H.H + 16.f) break;
					if (F == 0 && bFront && AtShop(Foot + Along * Off)) continue; // hier ist die Glasfront eines Ladens
					Put(KFenster, Foot + Along * Off + FVector(0, 0, (F + .5) * Storey), Yaw, FVector(1.f, G.Breite * G.Offen / 100.f, 2.38f));
				}
			}
		}
	}
	if (calloway::Friedhof(X, Y)) { Put(KBank, C + FVector(-330, -200, 24), 0.f, One); Put(KBank, C + FVector(330, -200, 24), 180.f, One); }
	// Die Bank zum Hinsetzen steht an jedem Ort immer schon da, auf dem Friedhof direkt vor dem neuen Grab
	if (Loc0 >= 0) { const calloway::FSitzbank S = calloway::Bank(Loc0); Put(KBank, FromCore(S.Ort) + FVector(0, 0, calloway::Friedhof(X, Y) ? 24 : 16), S.Blick, One); }
	if (bPark) for (int32 S = 0; S < 4; ++S) { const float Yaw = 45.f + S * 90.f; Put(KBank, C + FRotator(0, Yaw, 0).RotateVector(FVector(1060, 0, 26)), Yaw + 180.f, One); } // rund um den Brunnen
	// Gehweg und Strassenrand: vier Seiten, je acht Plaetze. Laternen stehen bei +-17 m, Ladentueren und Treffpunkte bleiben frei.
	for (int32 S = 0; S < 4; ++S)
	{
		const bool bX = S % 2 == 0; const float Yaw = S * 90.f; const FVector Out = bX ? FVector(S == 0 ? 1 : -1, 0, 0) : FVector(0, S == 1 ? 1 : -1, 0), Along = bX ? FVector(0, 1, 0) : FVector(1, 0, 0);
		const auto Free = [&](float A, float Room) { return S != 3 || (FMath::Abs(A) > 380.f + Room && FMath::Abs(A + 1450.f) > 330.f + Room && (!bPlace || FMath::Abs(A) > 900.f)); };
		// Bushaltestelle: nur an Asphaltstrassen, davor parkt niemand
		const bool bPaved = !Cobbled(bX ? 1 : 0, bX ? X + (S == 0 ? 1 : 0) - CellsX / 2 : Y + (S == 1 ? 1 : 0) - CellsY / 2); const float Bus = bPaved && !bVilla && R.FRand() < .24f ? (R.FRand() < .5f ? -880.f : 880.f) : 0.f; const bool bBus = Bus != 0.f && Free(Bus, 230.f);
		if (bBus) Put(KHaltestelle, C + Out * (Edge - 60.f) + Along * Bus + FVector(0, 0, 16), Yaw, One);
		EKit Before = KitCount; for (const float Slot : {-2450.f, -2080.f, -1150.f, -640.f, 640.f, 1150.f, 2080.f, 2450.f})
		{
			const float A = Slot + R.FRandRange(-70.f, 70.f), Dice = R.FRand(), Turn = R.FRandRange(-6.f, 6.f); if (!Free(A, 0.f) || R.FRand() > (bVilla ? .3f : .62f) || (bBus && FMath::Abs(A - Bus) < 420.f)) continue;
			EKit Kit = Dice < .20f ? KBank : Dice < .38f ? KTonne : Dice < .46f ? KHydrant : Dice < .53f ? KBriefkasten : Dice < .59f ? KZeitung : Dice < .72f ? KVitrine : Dice < .84f ? KFahrrad : Dice < .91f ? KAutomat : Dice < .96f ? KLitfass : KKisten;
			if (Kit == Before && Kit != KBank && Kit != KTonne && Kit != KFahrrad) Kit = KBank; Before = Kit; // nie zwei Kioske nebeneinander
			// Baenke, Tonnen und Hydranten blicken zur Strasse, Briefkasten, Kiosk und Automat zum Gehweg. Leuchtkaesten stehen quer, Raeder laengs.
			const bool bBack = Kit == KBriefkasten || Kit == KZeitung || Kit == KAutomat, bCross = Kit == KVitrine || Kit == KFahrrad; Put(Kit, C + Out * (Edge - (Kit == KZeitung || Kit == KLitfass || Kit == KVitrine ? 62.f : 52.f)) + Along * A + FVector(0, 0, 16), Yaw + (bBack ? 180.f : bCross ? 90.f : 0.f) + (Kit == KTonne || Kit == KKisten || Kit == KLitfass ? Turn * 5.f : 0.f), Kit == KVitrine ? FVector(.84f) : One);
		}
		if (R.FRand() < .6f)
		{
			const FVector At = C + Out * (Edge + 215.f) + Along * R.FRandRange(-1300.f, 1300.f) + FVector(0, 0, .5f); const bool bLawn = calloway::Gruenseite(X, Y, S); if (!bLawn) Put(KGully, At, 0.f, One);
			if (!bVilla && R.FRand() < .5f && !bLawn) Steam.Add(Bent(FTransform(FRotator::ZeroRotator, At + FVector(0, 0, 170), FVector(1.1f, 1.1f, 3.4f)), false));
		}
		// Parkwagen in Fahrtrichtung, rechts am Rand
		for (const float Slot : {-2250.f, -1250.f, 700.f, 1500.f, 2250.f})
		{
			const float A = Slot + R.FRandRange(-90.f, 90.f); const int32 Pick = R.RandRange(0, 3); const bool bWant = R.FRand() < (bVilla ? .25f : .42f);
			if (!bWant || !Free(A, 260.f) || calloway::Gruenseite(X, Y, S) || (bPlace && S == 3 && Slot < 1000.f) || (bBus && FMath::Abs(A - Bus) < 620.f)) continue;
			const int32 Key = Cell * 64 + S * 8 + FMath::RoundToInt((Slot + 2250.f) / 700.f); bool bGone = false; for (const int32 K : Taken) bGone |= K == Key;
			if (bGone) continue;
			const float Drive = S == 3 ? 0.f : S == 0 ? 90.f : S == 1 ? 180.f : 270.f; const FVector At = C + Out * (Edge + 122.f) + Along * A; Patch.Cars.Add({ToWorld(At), Drive + Twist(At), Pick, Key});
		}
	}
	for (const FParked& P : Patch.Cars)
	{
		const FParkCar& M = ParkCars[P.Car]; Stand(static_cast<EKit>(KLimousine + P.Car), FTransform(FRotator(0, P.Yaw, 0), P.At, One)); const FRotator Turn(0, P.Yaw, 0);
		const calloway::glas::FWagenmass* Size = calloway::glas::Finde(M.Name); if (!Size) continue;
		To[KTuerLimousine + P.Car].Add(FTransform(FRotator(0, P.Yaw, 0), P.At + Turn.RotateVector(FVector(Size->AngelX, Size->AngelY, Size->AngelZ))));
		for (const double WX : {Size->Vorn, Size->Hinten}) for (const float WY : {-74.f, 74.f}) To[Rims(P.Car)].Add(FTransform(FRotator(0, P.Yaw + (WY < 0.f ? 0.f : 180.f), 0), P.At + Turn.RotateVector(FVector(WX, WY, 37.5))));
	}
	const auto Keep = [&](UInstancedStaticMeshComponent* Part) { if (Part) { PatchParts.Add(Part); PartCell.Add(Cell); } };
	bool bAny = false;
	for (int32 K = 0; K < KitCount; ++K)
	{
		UInstancedStaticMeshComponent* Part = Swarm(Kits[K].Model, To[K], Kits[K].Cull, Kits[K].bShadow); Keep(Part); bAny |= Part != nullptr;
		for (int32 I = First; I < Looses.Num(); ++I) { if (Looses[I].Kit == K) Looses[I].Part = Part; if (Looses[I].Wheel >= 0 && K == Rims(Looses[I].Kit - KLimousine)) Looses[I].Wheels = Part; if (K >= KTuerLimousine && K < KRadCoupe && Looses[I].Kit == K - KTuerLimousine + KLimousine) Looses[I].Door = Part; }
		if (Part && K >= KLimousine && K != KRad && K < KRadCoupe) if (const int32 Slot = Part->GetMaterialIndex(TEXT("Lack")); Slot >= 0) Part->SetMaterial(Slot, ParkedPaint[K > KRad ? K - KTuerLimousine : K - KLimousine]);
		if (const int32 Slot = Part && K >= KLimousine && K < KRad ? Part->GetMaterialIndex(TEXT("Kennzeichen")) : -1; Slot >= 0)
		{	// Jeder geparkte Wagen hat sein eigenes Kennzeichen. Wer ihn mitnimmt, behaelt es, siehe TakeParked
			Part->SetMaterial(Slot, UCallowayInstance::Material(TEXT("M_Kennzeichen_Park"))); Part->SetNumCustomDataFloats(1); int32 N = 0;
			for (const FParked& P : Patch.Cars) if (P.Car == K - KLimousine) Part->SetCustomDataValue(N++, 0, static_cast<float>(ACallowayCar::PlateFor(P.Key)), true);
		}
	}
	if (bAny)
	{
		UInstancedStaticMeshComponent* Walls = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Walls->SetVisibility(false); Walls->AddInstances(Block, false); Keep(Walls); for (int32 I = First; I < Looses.Num(); ++I) Looses[I].Wall = Walls;
		if (Steam.Num() > 0) { UInstancedStaticMeshComponent* Puffs = Batch(TEXT("Cylinder"), TEXT("M_Dampf"), false, false); Puffs->AddInstances(Steam, false); Keep(Puffs); }
	}
	else Patch.Cars.Reset(); // Modelle fehlen noch: nichts da, was man mitnehmen koennte
	Patches.Add(Patch);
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
	FHitResult Hit; FCollisionQueryParams Q; if (Ignore) Q.AddIgnoredActor(Ignore);
	if (!In || !In->LineTraceSingleByObjectType(Hit, FVector(At.X, At.Y, 44), FVector(At.X, At.Y, -30), FCollisionObjectQueryParams(ECC_WorldStatic), Q) || Hit.bStartPenetrating || Hit.Normal.Z < .8) return 0.f;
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
	if (L.Door) L.Door->UpdateInstanceTransform(L.Index, Gone, true, true, true); // je Wagen eine Tuer, gleiche Nummer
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
