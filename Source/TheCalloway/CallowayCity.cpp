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

ACallowayCity::ACallowayCity()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Mond"));
	Moon->SetupAttachment(RootComponent); Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetRelativeRotation(FRotator(-38.f, 55.f, 0.f));
	Moon->Intensity = .35f; Moon->LightColor = FColor(140, 170, 255);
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
	P.bOverride_BloomIntensity = true; P.BloomIntensity = 1.1f;
	P.bOverride_VignetteIntensity = true; P.VignetteIntensity = .55f;
	P.bOverride_FilmGrainIntensity = true; P.FilmGrainIntensity = .18f;
	P.bOverride_SceneFringeIntensity = true; P.SceneFringeIntensity = .25f;
	P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1.08f, 1.08f, 1.08f, 1.f);
	P.bOverride_ColorGainShadows = true; P.ColorGainShadows = FVector4(.92f, .98f, 1.12f, 1.f);
	P.bOverride_ColorGainHighlights = true; P.ColorGainHighlights = FVector4(1.06f, 1.f, .93f, 1.f);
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
void ACallowayCity::Neon(const FString& Text, const FVector& At, const FRotator& Rotation, float Size, const FColor& Color)
{
	UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
	T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(RootComponent); T->SetRelativeLocationAndRotation(At, Rotation);
	if (UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"))) T->SetFont(Font);
	T->SetTextMaterial(UCallowayInstance::Material(TEXT("M_NeonSchrift")));
	T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetWorldSize(Size); T->SetTextRenderColor(Color); T->SetText(FText::FromString(Text)); T->SetCullDistance(26000.f);
	T->RegisterComponent();
	Lamp(At + Rotation.Vector() * 160.f, FLinearColor(Color), 260.f, 2600.f);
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
	Fog->SetFogDensity(.035f); Fog->SetFogHeightFalloff(.06f); Fog->SetFogMaxOpacity(.96f);
	Fog->SetVolumetricFog(true); Fog->SetVolumetricFogScatteringDistribution(.45f); Fog->SetVolumetricFogExtinctionScale(1.4f);
	Fog->SetFogInscatteringColor(FLinearColor(.012f, .022f, .055f));

	UInstancedStaticMeshComponent* Ground = Batch(TEXT("Cube"), TEXT("M_NasserAsphalt"), true, false);
	UInstancedStaticMeshComponent* Walk = Batch(TEXT("Cube"), TEXT("M_Gehweg"), true, true);
	UInstancedStaticMeshComponent* Lines = Batch(TEXT("Cube"), TEXT("M_Markierung"), false, false);
	UInstancedStaticMeshComponent* House[3] = {Batch(TEXT("Cube"), TEXT("M_FassadeA"), true, true), Batch(TEXT("Cube"), TEXT("M_FassadeB"), true, true), Batch(TEXT("Cube"), TEXT("M_FassadeC"), true, true)};
	UInstancedStaticMeshComponent* Trim = Batch(TEXT("Cube"), TEXT("M_Stein"), false, true);
	UInstancedStaticMeshComponent* Shop = Batch(TEXT("Cube"), TEXT("M_Schaufenster"), false, false);
	UInstancedStaticMeshComponent* Pole = Batch(TEXT("Cylinder"), TEXT("M_Metall"), true, true);
	UInstancedStaticMeshComponent* Bulb = Batch(TEXT("Cube"), TEXT("M_LampeWarm"), false, false);
	UInstancedStaticMeshComponent* Paint = Batch(TEXT("Cube"), TEXT("M_Autolack"), true, true);
	UInstancedStaticMeshComponent* Glass = Batch(TEXT("Cube"), TEXT("M_DunklesGlas"), false, true);
	UInstancedStaticMeshComponent* Stripe = Batch(TEXT("Cube"), TEXT("M_NeonRot"), false, false);

	UInstancedStaticMeshComponent* Leaves = Batch(TEXT("Sphere"), TEXT("M_Laub"), false, true);
	Navi = Batch(TEXT("Cube"), TEXT("M_Navi"), false, false);
	for (int32 I = 0; I < NaviSize; ++I) Navi->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0, 0, -5000), FVector(.01f)));
	for (int32 I = 0; I < PoolSize; ++I)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 0.f;
		L->CastShadows = false; L->VolumetricScatteringIntensity = 2.f; L->SourceRadius = 12.f; L->SetVisibility(false); L->RegisterComponent();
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
		// Ladenfront: helles Schaufenster, Vordach und Leuchtschild. Wall ist die Hauswand dahinter.
		const auto ShopFront = [&](int32 I, double Wall, float Wide)
		{
			const FVector D = ShopPoint(I); Box(Shop, FVector(D.X, Wall - 8, 170), FVector(Wide, 16, 260)); Box(Trim, FVector(D.X, Wall - 70, 320), FVector(Wide + 80, 150, 18));
			Neon(UStr(calloway::Shops()[static_cast<size_t>(I)].Sign), FVector(D.X, Wall - 50, 400), FRotator(0, -90, 0), Wide > 900.f ? 120.f : 80.f, NeonColors[(I + 2) % NeonColors.Num()]);
		};
		if (Loc >= 0)
		{
			// Besonderer Ort: eigenes Gebaeude mit grosser Leuchtschrift zur Suedstrasse
			const calloway::FLocation& Place = calloway::Locations()[static_cast<size_t>(Loc)];
			const float H = Place.Id == "penthouse" ? 19000.f : Place.Id == "leuchtturm" ? 4200.f : 1300.f + Face.Low * 45.f + (Loc * 37 % 9) * 90.f, W = Block - 700.f, D = Block - 1500.f, Front = C.Y - D * .5f + 300.f;
			Box(House[(Face.Front + Loc) % 3], C + FVector(0, 300, H * .5f + 16), FVector(W, D, H));
			Box(Trim, C + FVector(0, 300, H + 40), FVector(W + 90, D + 90, 80));
			Box(Shop, FVector(C.X, Front - 6, 190), FVector(W * .62f, 12, 300));
			Box(Trim, FVector(C.X, Front - 90, 370), FVector(W * .7f, 200, 36));
			for (int32 I = -3; I <= 3; ++I) Box(Trim, FVector(C.X + I * W * .1f, Front - 24, 190), FVector(40, 50, 340));
			Neon(UStr(Place.Name).ToUpper(), FVector(C.X, Front - 40, 560), FRotator(0, -90, 0), 230.f, NeonColors[Loc % NeonColors.Num()]);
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
			if (R.FRand() < Face.Shops) Box(Shop, At + FVector(0, Side * (D * .5f + 5), 180), FVector(W * .7f, 10, 250));
			if (Own >= 0 && I == 0) ShopFront(Own, At.Y - D * .5f, 1300.f);
			if (Estate >= 0 && I == 0)
			{
				// Club: Leuchtschrift, Lichtkante und roter Teppich. Wohnung: ruhiger Eingang mit Vordach und warmem Licht.
				const calloway::FEstate& E = calloway::Estates()[static_cast<size_t>(Estate)]; const FVector E0 = EstatePoint(Estate); const double Face0 = At.Y - D * .5f;
				Box(Trim, FVector(E0.X, Face0 - 6, 150), FVector(260, 14, 290)); Box(Glass, FVector(E0.X, Face0 - 14, 140), FVector(190, 8, 250)); Box(Trim, FVector(E0.X, Face0 - 90, 320), FVector(E.Club ? 900 : 380, 190, 20));
				Lamp(FVector(E0.X, Face0 - 110, 290), E.Club ? FLinearColor(1.f, .18f, .3f) : FLinearColor(1.f, .62f, .3f), E.Club ? 520.f : 300.f, 1300.f);
				if (E.Club) { Neon(UStr(E.Name).ToUpper(), FVector(E0.X, Face0 - 60, 430), FRotator(0, -90, 0), 150.f, NeonColors[(Estate + 1) % NeonColors.Num()]); Box(Stripe, FVector(E0.X, Face0 - 188, 332), FVector(900, 8, 8)); }
			}
			if (R.FRand() < Face.Signs)
			{
				static const TCHAR* Names[] = {TEXT("HOTEL"), TEXT("KINO"), TEXT("JAZZ"), TEXT("CAFÉ"), TEXT("PFANDHAUS"), TEXT("NACHTCLUB"), TEXT("BILLARD"), TEXT("APOTHEKE"), TEXT("BLUMEN"), TEXT("TANZ"), TEXT("BÄCKEREI"), TEXT("RADIO")};
				const int32 Pick = R.RandRange(0, 11); const FColor Tone = NeonColors[R.RandRange(0, NeonColors.Num() - 1)];
				if ((Own < 0 && Estate < 0) || I != 0) Neon(Names[Pick], At + FVector(0, Side * (D * .5f + 30), 470), FRotator(0, 90.f * Side, 0), 150.f, Tone);
			}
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
					Lamp(Foot + Turn(0, -130, 560), FLinearColor(1.f, .62f, .3f), 420.f, 2300.f);
				}
			}
		}
	}
	// Unsichtbarer Rand, damit niemand aus der Stadt faellt
	UInstancedStaticMeshComponent* Wall = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Wall->SetVisibility(false);
	const float EX = WX * .5f + Street * .5f + 100.f, EY = WY * .5f + Street * .5f + 100.f;
	for (const float S : {-1.f, 1.f}) { Box(Wall, FVector(S * EX, 0, 1000), FVector(100, EY * 2, 2000)); Box(Wall, FVector(0, S * EY, 1000), FVector(EX * 2, 100, 2000)); }
	// Regen: zwei Schichten, die der Kamera folgen und endlos fallen
	for (int32 L = 0; L < 2; ++L)
	{
		UInstancedStaticMeshComponent* D = Batch(TEXT("Cube"), TEXT("M_Regen"), false, false);
		for (int32 I = 0; I < 520; ++I)
		{
			const FVector At(R.FRandRange(-1400.f, 1400.f), R.FRandRange(-1400.f, 1400.f), R.FRandRange(-700.f, 700.f)); const FVector S(.006f, .006f, R.FRandRange(.25f, .6f));
			for (const float Z : {0.f, 1400.f}) D->AddInstance(FTransform(FRotator(3.f, 0, 0), At + FVector(0, 0, Z), S));
		}
		Rain.Add(D);
	}
	Sky->RecaptureSky();
}

void ACallowayCity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const float T = GetWorld()->GetTimeSeconds();
	if (T > NextLights) { NextLights = T + .12f; UpdateLights(Cam->GetCameraLocation() + Cam->GetCameraRotation().Vector() * 2500.f); }
	for (int32 I = 0; I < Rain.Num(); ++I) Rain[I]->SetWorldLocation(Cam->GetCameraLocation() - FVector(0, 0, FMath::Fmod(T * (1500.f + 350.f * I), 1400.f)));
}
