#include "CallowayCity.h"
#include "CallowayInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
	struct FSignCell { const char* Text; float U0, V0, U1, V1, Aspect; };
	const FSignCell SignCells[] = {
#include "SchilderData.inl"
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
	P.bOverride_ColorGainShadows = true; P.ColorGainShadows = FVector4(.82f, .95f, 1.25f, 1.f);
	P.bOverride_ColorGainHighlights = true; P.ColorGainHighlights = FVector4(1.02f, 1.f, .98f, 1.f);
}

FVector ACallowayCity::CellCenter(int32 X, int32 Y) { return FVector((X + .5f - CellsX * .5f) * CellSize, (Y + .5f - CellsY * .5f) * CellSize, 0.f); }
FVector ACallowayCity::LocationPoint(int32 L) { const calloway::FPoint P = calloway::Doorstep(L); return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
FVector ACallowayCity::PagePoint(int32 I) { const calloway::FPage P = calloway::Page(I); return CellCenter(P.CellX, P.CellY) + FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
FVector ACallowayCity::ShopPoint(int32 I) { const calloway::FPoint P = calloway::ShopDoor(I); return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
FVector ACallowayCity::EstatePoint(int32 I) { const calloway::FPoint P = calloway::EstateDoor(I); return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
FVector ACallowayCity::HideoutPoint(int32 I) { const calloway::FPoint P = calloway::HideoutDoor(I); return FVector(P.X * 100.f, P.Y * 100.f, 0.f); }
FTransform ACallowayCity::Parking(const FVector& Near)
{
	const calloway::FPoint R = calloway::NearestRoad({static_cast<float>(Near.X) / 100.f, static_cast<float>(Near.Y) / 100.f});
	FVector P(R.X * 100.f, R.Y * 100.f, 0.f);
	const bool bAlongX = FMath::Abs(FMath::Fmod(FMath::Abs(P.Y) + 1.f, CellSize)) < 2.f;
	// Rechts parken und nie mitten auf einer Kreuzung.
	double& Along = bAlongX ? P.X : P.Y; const double Cell = FMath::FloorToDouble(Along / CellSize) * CellSize; Along = FMath::Clamp(Along, Cell + 1700.0, Cell + CellSize - 1700.0);
	const FVector Dir = bAlongX ? FVector(Near.Y >= P.Y ? 1 : -1, 0, 0) : FVector(0, Near.X >= P.X ? -1 : 1, 0);
	return FTransform(Dir.Rotation(), P + FVector(-Dir.Y, Dir.X, 0) * 560.f);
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
	To->AddInstance(FTransform(FRotator::ZeroRotator, Center, Size / 100.f));
}
void ACallowayCity::Lamp(const FVector& At, const FLinearColor& Color, float Candela, float Radius) { Spots.Add({At, Color, Candela, Radius}); }
void ACallowayCity::UpdateLights(const FVector& Eye)
{
	TArray<TPair<float, int32>> Near; Near.Reserve(512); float Reach = 16000.f;
	for (int32 I = 0; I < Spots.Num(); ++I) { const float D = FVector::Dist(Spots[I].At, Eye); if (D < Reach) Near.Emplace(D, I); }
	Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	if (Near.Num() > PoolSize) { Reach = Near[PoolSize].Key; Near.SetNum(PoolSize); }
	// Wer schon leuchtet, behaelt sein Licht. Am Rand wird sanft ein- und ausgeblendet.
	TMap<int32, float> Want; for (const TPair<float, int32>& N : Near) Want.Add(N.Value, FMath::Clamp((Reach - N.Key) / (Reach * .25f), 0.f, 1.f));
	TArray<int32> Free;
	for (int32 I = 0; I < Pool.Num(); ++I)
	{
		if (const float* F = Want.Find(Lit[I])) { Pool[I]->SetIntensity(Spots[Lit[I]].Candela * *F); Want.Remove(Lit[I]); }
		else { Lit[I] = -1; Free.Add(I); }
	}
	for (const TPair<int32, float>& W : Want)
	{
		if (Free.Num() == 0) break;
		const int32 I = Free.Pop(); const FSpot& S = Spots[W.Key]; Lit[I] = W.Key;
		Pool[I]->SetRelativeLocation(S.At); Pool[I]->SetLightColor(S.Color); Pool[I]->SetAttenuationRadius(S.Radius); Pool[I]->SetIntensity(S.Candela * W.Value); Pool[I]->SetVisibility(true);
	}
	for (const int32 I : Free) Pool[I]->SetVisibility(false);
}
void ACallowayCity::Panel(FPanels& To, const FVector& Center, float Side, const FVector2D& Size, const FBox2D& Uv, const FVector2D& Info, const FColor& Tint)
{
	// Von vorn gesehen links oben, rechts oben, rechts unten, links unten. Wer nach Sueden schaut (Side -1), hat Osten (+X) links.
	const int32 First = To.Points.Num(); const FVector Right(Side * Size.X * .5, 0, 0), Up(0, 0, Size.Y * .5);
	To.Points.Append({Center - Right + Up, Center + Right + Up, Center + Right - Up, Center - Right - Up});
	To.Uv.Append({FVector2D(Uv.Min.X, Uv.Min.Y), FVector2D(Uv.Max.X, Uv.Min.Y), FVector2D(Uv.Max.X, Uv.Max.Y), FVector2D(Uv.Min.X, Uv.Max.Y)});
	for (int32 I = 0; I < 4; ++I) { To.Normals.Add(FVector(0, Side, 0)); To.Info.Add(Info); To.Size.Add(Size / 100.f); To.Tint.Add(Tint); }
	To.Corners.Append({First, First + 1, First + 2, First, First + 2, First + 3});
}
void ACallowayCity::Finish(FPanels& From, const TCHAR* Material)
{
	UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this);
	M->SetMobility(EComponentMobility::Movable); M->SetupAttachment(RootComponent); M->SetCollisionProfileName(TEXT("NoCollision")); M->SetCastShadow(false); M->RegisterComponent();
	M->CreateMeshSection(0, From.Points, From.Corners, From.Normals, From.Uv, From.Info, From.Size, TArray<FVector2D>(), From.Tint, TArray<FProcMeshTangent>(), false);
	M->SetMaterial(0, UCallowayInstance::Material(Material)); PanelMeshes.Add(M); From = FPanels();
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
	T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(RootComponent); T->SetRelativeLocationAndRotation(At, FRotator(0, 90.f * Side, 0));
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
		for (int32 I = 0; I < N; ++I) Panel(Windows, Foot + FVector(S * (DoorWide * .5f + (I + .5f) * Bay), Side * 12, (Low + High) * .5f), Side, FVector2D(Bay - 12, High - Low), FBox2D(FVector2D(0, 0), FVector2D(1, 1)), FVector2D(Kind, 2.0), FColor::White);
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
	Super::BeginPlay();
	Fog->SetFogDensity(.028f); Fog->SetFogHeightFalloff(.06f); Fog->SetFogMaxOpacity(.96f);
	Fog->SetVolumetricFog(true); Fog->SetVolumetricFogScatteringDistribution(.45f); Fog->SetVolumetricFogExtinctionScale(1.4f);
	Fog->SetFogInscatteringColor(FLinearColor(.009f, .021f, .062f));

	UInstancedStaticMeshComponent* Ground = Batch(TEXT("Cube"), TEXT("M_NasserAsphalt"), true, false);
	UInstancedStaticMeshComponent* Walk = Batch(TEXT("Cube"), TEXT("M_Gehweg"), true, true);
	UInstancedStaticMeshComponent* Lines = Batch(TEXT("Cube"), TEXT("M_Markierung"), false, false);
	UInstancedStaticMeshComponent* House[3] = {Batch(TEXT("Cube"), TEXT("M_FassadeA"), true, true), Batch(TEXT("Cube"), TEXT("M_FassadeB"), true, true), Batch(TEXT("Cube"), TEXT("M_FassadeC"), true, true)};
	UInstancedStaticMeshComponent* Trim = Batch(TEXT("Cube"), TEXT("M_Stein"), false, true);
	UInstancedStaticMeshComponent* Frame = Batch(TEXT("Cube"), TEXT("M_Rahmen"), false, true);
	UInstancedStaticMeshComponent* Pole = Batch(TEXT("Cylinder"), TEXT("M_Metall"), true, true);
	UInstancedStaticMeshComponent* Bulb = Batch(TEXT("Cube"), TEXT("M_LampeWarm"), false, false);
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

	const float WX = CellsX * CellSize, WY = CellsY * CellSize, Block = CellSize - Street;
	Box(Ground, FVector(0, 0, -50), FVector(WX + 6000, WY + 6000, 100));
	Box(Ground, FVector(0, 0, -400), FVector(WX * 3, WY * 3, 100)); // dahinter: das dunkle Meer
	FRandomStream R(1912);
	const TArray<FColor> NeonColors = {FColor(40, 120, 255), FColor(255, 30, 70), FColor(255, 150, 40), FColor(170, 70, 255), FColor(40, 230, 190)};
	// Jeder Bezirk hat sein eigenes Gesicht: Grundhoehe, Zuschlag fuer Tuerme (Meter), Fassade, Anteil Laeden und Leuchtschilder.
	struct FStyle { const char* Id; float Low, Tall; int32 Front; float Shops, Signs; };
	static const FStyle Styles[] = {{"altstadt", 11, 9, 0, .7f, .25f}, {"theater", 16, 22, 0, .8f, .55f}, {"hafen", 8, 8, 1, .15f, .1f}, {"bahnhof", 14, 26, 1, .6f, .3f}, {"galerie", 15, 16, 2, .8f, .25f}, {"casino", 18, 45, 2, .9f, .8f},
		{"kanal", 9, 10, 0, .4f, .2f}, {"speicher", 13, 7, 0, .3f, .15f}, {"oper", 20, 24, 2, .7f, .3f}, {"kessel", 10, 20, 1, .1f, .1f}, {"villen", 7, 3, 2, 0.f, 0.f}, {"turm", 38, 120, 1, .8f, .35f}};

	for (int32 X = 0; X < CellsX; ++X) for (int32 Y = 0; Y < CellsY; ++Y)
	{
		const FVector C = CellCenter(X, Y);
		Box(Walk, C + FVector(0, 0, 8), FVector(Block, Block, 16));
		const std::string& Bezirk = calloway::Districts()[static_cast<size_t>(calloway::DistrictAt(X, Y))].Id; FStyle Face = Styles[0];
		for (const FStyle& S : Styles) if (Bezirk == S.Id) Face = S;
		int32 Loc = -1;
		for (int32 I = 0; I < calloway::kLocations; ++I) { const calloway::FLocation& L = calloway::Locations()[static_cast<size_t>(I)]; if (L.CellX == X && L.CellY == Y) Loc = I; }
		int32 Own = -1; // Laden auf einem eigenen Feld
		for (size_t I = 0; I < calloway::Shops().size(); ++I) { const calloway::FShop& L = calloway::Shops()[I]; if (L.Location < 0 && L.CellX == X && L.CellY == Y) Own = static_cast<int32>(I); }
		int32 Estate = -1; for (size_t I = 0; I < calloway::Estates().size(); ++I) if (calloway::Estates()[I].CellX == X && calloway::Estates()[I].CellY == Y) Estate = static_cast<int32>(I);
		// Laden: vorgesetzte Front mit Auslage, Markise und Leuchtschild. Wall ist die Hauswand dahinter.
		const auto ShopFront = [&](int32 I, double Wall, float Wide)
		{
			const calloway::FShop& L = calloway::Shops()[static_cast<size_t>(I)]; const FVector D = ShopPoint(I);
			Box(Frame, FVector(D.X, Wall - 18, 178), FVector(Wide + 60, 36, 324)); Storefront(FVector(D.X, Wall - 36, 0), -1.f, Wide, DisplayOf(L.Kind), Frame, Glass, Brass);
			Box(Trim, FVector(D.X, Wall - 100, 352), FVector(Wide + 80, 130, 14)); Neon(L.Sign, FVector(D.X, Wall - 62, Wide > 900.f ? 445 : 420), -1.f, Wide > 900.f ? 150.f : 105.f, Wide, NeonColors[(I + 2) % NeonColors.Num()]);
		};
		if (Loc >= 0)
		{
			// Besonderer Ort: eigenes Gebaeude mit grosser Leuchtschrift zur Suedstrasse
			const calloway::FLocation& Place = calloway::Locations()[static_cast<size_t>(Loc)];
			const float H = Place.Id == "penthouse" ? 19000.f : Place.Id == "leuchtturm" ? 4200.f : 1300.f + Face.Low * 45.f + (Loc * 37 % 9) * 90.f, W = Block - 700.f, D = Block - 1500.f, Front = C.Y - D * .5f + 300.f;
			Box(House[(Face.Front + Loc) % 3], C + FVector(0, 300, H * .5f + 16), FVector(W, D, H));
			Box(Trim, C + FVector(0, 300, H + 40), FVector(W + 90, D + 90, 80));
			Storefront(FVector(C.X, Front, 0), -1.f, W * .62f, DisplayOf(Place.Id), Frame, Glass, Brass);
			Box(Trim, FVector(C.X, Front - 90, 370), FVector(W * .7f, 200, 36));
			for (const float Post : {-.335f, .335f}) Box(Trim, FVector(C.X + Post * W, Front - 150, 184), FVector(46, 46, 336));
			Neon(Place.Name, FVector(C.X, Front - 40, 560), -1.f, 270.f, W * .8f, NeonColors[Loc % NeonColors.Num()]);
			Box(Stripe, FVector(C.X, Front - 14, 720), FVector(W * .8f, 10, 9));
			for (size_t I = 0; I < calloway::Shops().size(); ++I) if (calloway::Shops()[I].Location == Loc) ShopFront(static_cast<int32>(I), Front, 640.f);
			for (size_t I = 0; I < calloway::Hideouts().size(); ++I) if (calloway::Hideouts()[I].Location == Loc)
			{
				const FVector H0 = HideoutPoint(static_cast<int32>(I)); // schlichte Seitentuer mit einer warmen Lampe
				Box(Trim, FVector(H0.X, Front - 6, 130), FVector(190, 14, 250)); Box(Glass, FVector(H0.X, Front - 14, 125), FVector(120, 8, 215)); Box(Bulb, FVector(H0.X, Front - 26, 275), FVector(40, 30, 14));
				Lamp(FVector(H0.X, Front - 90, 260), FLinearColor(1.f, .6f, .28f), 220.f, 900.f);
			}
			Limousine(FVector(C.X + 1500, C.Y - Block * .5f - 230, 0), Paint, Glass, Bulb);
			continue;
		}
		// Normaler Block: vier Haeuser, dazwischen Gassen, in denen die Buchseiten versteckt sind
		for (int32 I = 0; I < 4; ++I)
		{
			const float Q = 1450.f, Side = I / 2 ? 1.f : -1.f; const FVector At = C + FVector(I % 2 ? Q : -Q, Side * Q, 0); const bool bVilla = Face.Shops <= 0.f;
			const float H = 100.f * (Face.Low * R.FRandRange(.8f, 1.35f) + Face.Tall * FMath::Pow(R.FRand(), 2.2f)), W = (bVilla ? 1700.f : 2600.f) - R.FRandRange(0.f, 260.f), D = (bVilla ? 1500.f : 2600.f) - R.FRandRange(0.f, 260.f);
			UInstancedStaticMeshComponent* Wall = House[R.FRand() < .65f ? Face.Front : R.RandRange(0, 2)];
			Box(Wall, At + FVector(0, 0, H * .5f + 16), FVector(W, D, H));
			Box(Trim, At + FVector(0, 0, H + 30), FVector(W + 60, D + 60, 60));
			if (H > 3200.f) Box(Wall, At + FVector(0, 0, H + 420), FVector(W * .6f, D * .6f, 840));
			if (bVilla) for (int32 K = 0; K < 3; ++K)
			{
				const FVector Tree = At + FVector((K - 1) * 900.f, Side * (D * .5f + 330.f), 0); const float S = R.FRandRange(2.4f, 3.8f);
				Pole->AddInstance(FTransform(FRotator::ZeroRotator, Tree + FVector(0, 0, 150), FVector(.25f, .25f, 3.f))); Leaves->AddInstance(FTransform(FRotator(0, R.FRandRange(0.f, 360.f), 0), Tree + FVector(0, 0, 420), FVector(S, S * .9f, S * 1.15f)));
			}
			const bool bShop = R.FRand() < Face.Shops; int32 Show = (X * 7 + Y * 13 + I * 5) % Tor; // Auslage passend zum Schild, sonst bunt gemischt
			if (Own >= 0 && I == 0) ShopFront(Own, At.Y - D * .5f, 1300.f);
			if (Estate >= 0 && I == 0)
			{
				// Club: Leuchtschrift, Lichtkante und roter Teppich. Wohnung: ruhiger Eingang mit Vordach und warmem Licht.
				const calloway::FEstate& E = calloway::Estates()[static_cast<size_t>(Estate)]; const FVector E0 = EstatePoint(Estate); const double Face0 = At.Y - D * .5f;
				Box(Trim, FVector(E0.X, Face0 - 6, 150), FVector(260, 14, 290)); Box(Glass, FVector(E0.X, Face0 - 14, 140), FVector(190, 8, 250)); Box(Trim, FVector(E0.X, Face0 - 90, 320), FVector(E.Club ? 900 : 380, 190, 20));
				Lamp(FVector(E0.X, Face0 - 110, 290), E.Club ? FLinearColor(1.f, .18f, .3f) : FLinearColor(1.f, .62f, .3f), E.Club ? 520.f : 300.f, 1300.f);
				if (E.Club) { Neon(E.Name, FVector(E0.X, Face0 - 60, 430), -1.f, 180.f, 1500.f, NeonColors[(Estate + 1) % NeonColors.Num()]); Box(Stripe, FVector(E0.X, Face0 - 188, 332), FVector(900, 8, 8)); }
			}
			if (R.FRand() < Face.Signs)
			{
				struct FName0 { const char* Text; EDisplay Show; }; // Umlaute als UTF-8-Bytes, wie im Schilderblatt
				static const FName0 Names[] = {{"HOTEL", Halle}, {"KINO", Halle}, {"JAZZ", Bar}, {"CAF\303\211", Baeckerei}, {"PFANDHAUS", Pfand}, {"NACHTCLUB", Bar}, {"BILLARD", Bar}, {"APOTHEKE", Apotheke}, {"BLUMEN", Blumen}, {"TANZ", Bar}, {"B\303\204CKEREI", Baeckerei}, {"RADIO", Radio}};
				const int32 Pick = R.RandRange(0, 11); const FColor Tone = NeonColors[R.RandRange(0, NeonColors.Num() - 1)]; Show = Names[Pick].Show;
				if ((Own < 0 && Estate < 0) || I != 0) Neon(Names[Pick].Text, At + FVector(0, Side * (D * .5f + 30), 470), Side, 175.f, W * .8f, Tone);
			}
			if (bShop && ((Own < 0 && Estate < 0) || I != 0)) Storefront(At + FVector(0, Side * D * .5f, 0), Side, W * .7f, Show, Frame, Glass, Brass);
		}
	}
	// Strassen: Mittelstreifen und Laternen, erst alle in X-Richtung, dann alle in Y-Richtung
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
				for (float T = -2400.f; T <= 2400.f; T += 800.f) Box(Lines, Turn(Mid + T, S, 1), Size(320, 16, 2));
				for (const float Off : {-1700.f, 1700.f})
				{
					const FVector Foot = Turn(Mid + Off, S + Street * .5f + 60.f, 0);
					Pole->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 300), FVector(.12f, .12f, 6.f)));
					Box(Bulb, Foot + Turn(0, -110, 596), Size(34, 120, 12)); Box(Trim, Foot + Turn(0, -80, 606), Size(12, 170, 8));
					Lamp(Foot + Turn(0, -130, 560), FLinearColor(1.f, .66f, .36f), 300.f, 2200.f);
				}
			}
		}
	}
	// Unsichtbarer Rand, damit niemand aus der Stadt faellt
	UInstancedStaticMeshComponent* Wall = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Wall->SetVisibility(false);
	const float EX = WX * .5f + Street * .5f + 100.f, EY = WY * .5f + Street * .5f + 100.f;
	for (const float S : {-1.f, 1.f}) { Box(Wall, FVector(S * EX, 0, 1000), FVector(100, EY * 2, 2000)); Box(Wall, FVector(0, S * EY, 1000), FVector(EX * 2, 100, 2000)); }
	// Regen: drei unsichtbare Zylinder um die Kamera, die Faeden zeichnet das Material M_Regen
	Rain = Batch(TEXT("Cylinder"), TEXT("M_Regen"), false, false);
	for (const float Radius : {2.2f, 6.f, 14.f}) Rain->AddInstance(FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(Radius * 2, Radius * 2, Radius * 4.2f)));
	Finish(Windows, TEXT("M_Auslage")); Finish(Signs, TEXT("M_Schild"));
	Sky->RecaptureSky();
}

void ACallowayCity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const float T = GetWorld()->GetTimeSeconds();
	if (T > NextLights) { NextLights = T + .12f; UpdateLights(Cam->GetCameraLocation() + Cam->GetCameraRotation().Vector() * 2500.f); }
	if (Rain) Rain->SetWorldLocation(Cam->GetCameraLocation());
}
