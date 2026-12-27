// Westbruecke, das andere Ufer, der feste Boden bis zur Kaimauer und die Wagen auf der Bruecke. Gerechnet wird in Core/CallowayBruecke.h, CallowayBecken.h und CallowayStadtbild.h.
#include "CallowayCity.h"
#include "CallowayCar.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayMode.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayBruecke.h"
#include "Core/CallowayGlas.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/AudioComponent.h"

namespace
{
	namespace Br = calloway::bruecke;
	FVector Meters(const calloway::FPoint& P, float High) { return FVector(P.X * 100.0, P.Y * 100.0, High * 100.0); }
	/** Wagen im Rundkurs: dieselben Formen wie am Strassenrand. */
	struct FDriver { const TCHAR* Body; const TCHAR* Door; const TCHAR* Door2; const char* Name; double HalfX; FLinearColor Color; };
	const FDriver Drivers[] = {{TEXT("SM_Limousine"), TEXT("SM_Limousine_Tuer"), TEXT("SM_Limousine_Tuer2"), "SM_Limousine", 255, FLinearColor(.012f, .014f, .018f)}, {TEXT("SM_Coupe"), TEXT("SM_Coupe_Tuer"), TEXT("SM_Coupe_Tuer2"), "SM_Coupe", 241, FLinearColor(.13f, .012f, .012f)},
		{TEXT("SM_Lieferwagen"), TEXT("SM_Lieferwagen_Tuer"), TEXT("SM_Lieferwagen_Tuer2"), "SM_Lieferwagen", 204, FLinearColor(.46f, .44f, .38f)}, {TEXT("SM_Staatskarosse"), TEXT("SM_Staatskarosse_Tuer"), TEXT("SM_Staatskarosse_Tuer2"), "SM_Staatskarosse", 216, FLinearColor(.012f, .040f, .085f)}};
	constexpr int32 DriverForms = 4, ConvoySize = 12, PartWheels = DriverForms * 3, PartHull = PartWheels + 1, PartFront = PartWheels + 2, PartBack = PartWheels + 3;
}

/** Tief unten liegt der Hafengrund, damit nichts endlos faellt. Den Boden der Stadt und das Land baut CallowayBoden.cpp. */
void ACallowayCity::BuildGround()
{
	UInstancedStaticMeshComponent* Floor = Batch(TEXT("Cube"), TEXT("M_NasserAsphalt"), true, false); Floor->SetVisibility(false); Floor->AddInstance(FTransform(FRotator::ZeroRotator, FVector(-60000, 0, -950), FVector(6000, 5000, 1)));
}
void ACallowayCity::BuildRim()
{
	UInstancedStaticMeshComponent* Rim = Batch(TEXT("Cube"), TEXT("M_Stein"), true, true);
	for (const calloway::wasser::FStueck& S : calloway::wasser::Bruestung())
	{
		const FVector A = Meters(S.Von, 0.f), B = Meters(S.Bis, 0.f); FLoose L; L.Kit = -3; L.Part = L.Wall = Rim; L.Where = L.WallAt = FTransform((B - A).Rotation(), (A + B) * .5f + FVector(0, 0, 28), FVector((B - A).Size2D() + 6., 55, 56) / 100.f);
		L.Index = L.WallIndex = Rim->AddInstance(L.Where); Looses.Add(L);
	}
	// Leitern: zwei Holme mit Buegel oben und Sprossen bis unter den Wasserspiegel
	UInstancedStaticMeshComponent* Rungs = Batch(TEXT("Cylinder"), TEXT("M_Leiter"), false, false); Rungs->SetCullDistances(9000, 11000);
	for (const calloway::wasser::FLeiter& L : calloway::wasser::Leitern())
	{
		if (L.Hoch < -1.f) continue; // Strand: hier geht man einfach hinaus
		const FVector To = FRotator(0, L.Blick, 0).Vector(), Side(-To.Y, To.X, 0), Edge = Meters(L.Wasser, L.Hoch) + To * 66.f; const float Deep = L.Hoch * 100.f + 430.f;
		for (const float K : {-1.f, 1.f})
		{
			const FVector Rail = Edge + Side * (K * 27.f); Rungs->AddInstance(FTransform(FRotator::ZeroRotator, Rail + FVector(0, 0, (90.f - Deep) * .5f), FVector(.06f, .06f, (Deep + 90.f) / 100.f)));
			Rungs->AddInstance(FTransform(FRotator(90, L.Blick, 0), Rail + To * 30.f + FVector(0, 0, 90), FVector(.06f, .06f, .62f))); Rungs->AddInstance(FTransform(FRotator::ZeroRotator, Rail + To * 60.f + FVector(0, 0, 45), FVector(.06f, .06f, .9f)));
		}
		for (float Z = -20.f; Z > -Deep; Z -= 34.f) Rungs->AddInstance(FTransform(FRotator(90, L.Blick + 90.f, 0), Edge + FVector(0, 0, Z), FVector(.04f, .04f, .54f)));
	}
}
void ACallowayCity::BuildBridge(UInstancedStaticMeshComponent* Solid)
{
	for (const calloway::FTeil& T : Br::Bauteile()) Pieces.Add(T);
	for (const calloway::FTeil& T : Br::Gelaender()) Pieces.Add(T);
	// Fahrbahn: Menschen stehen auf ihr, Wagen folgen der gerechneten Hoehe (GroundAt) und duerfen mit der Stossstange nicht an der Steigung haengen
	struct FNet { Br::ENetz Kind; const TCHAR* Material; bool bSolid; }; for (const FNet& N : {FNet{Br::ENetz::Fahrbahn, TEXT("M_Fahrbahn"), true}, FNet{Br::ENetz::Stahl, TEXT("M_Brueckenstahl"), false}, FNet{Br::ENetz::Beton, TEXT("M_Beton"), true}})
	{
		FPanels Net; for (const calloway::FFlaeche& F : Br::Netz(N.Kind)) Area(Net, F);
		Finish(Net, N.Material, N.bSolid, true); Mood(PanelMeshes.Last()); if (N.Kind == Br::ENetz::Fahrbahn) PanelMeshes.Last()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	}
	UInstancedStaticMeshComponent* Guard = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Guard->SetVisibility(false);
	for (const calloway::FTeil& T : Br::Sperren()) Guard->AddInstance(FTransform(FRotator(T.Neigung, T.Dreh, 0), FVector(T.X, T.Y, T.Z + T.H * .5f), FVector(T.W, T.D, T.H) / 100.f));
	// Laternen wie an den neuen Strassen, der Arm zeigt zur Fahrbahn. Von der Stadt aus sieht man die ganze Kette.
	TArray<FTransform> Row; TArray<int32> Posts; const int32 FirstSpot = Spots.Num();
	for (const Br::FLaterne& L : Br::Laternen())
	{
		const FVector Foot = Meters(Br::Punkt(L.S, L.Seite * (Br::kHalb - .55f)), Br::Hoehe(L.S) + Br::kBord), In = FVector(Br::Achse().Rechts.X, Br::Achse().Rechts.Y, 0) * (L.Seite > 0 ? -1.f : 1.f);
		Row.Add(FTransform(In.Rotation(), Foot)); Posts.Add(Solid->AddInstance(FTransform(FRotator::ZeroRotator, Foot + FVector(0, 0, 150), FVector(.3f, .3f, 3.f)))); Spots.Add({Foot + In * 135.f + FVector(0, 0, 530), FLinearColor(1.f, .70f, .42f), 320.f, 2600.f});
	}
	UInstancedStaticMeshComponent* M = Swarm(TEXT("SM_Leuchte"), Row, 160000.f, true); if (M) Mood(M, M->GetMaterialIndex(TEXT("Laternenlicht")));
	for (int32 I = 0; I < Row.Num(); ++I) { FLoose L; L.Kit = -2; L.Part = M; L.Index = I; L.Wall = Solid; L.WallIndex = Posts[I]; L.Where = Row[I]; L.WallAt = FTransform(FRotator::ZeroRotator, Row[I].GetLocation() + FVector(0, 0, 150), FVector(.3f, .3f, 3.f)); L.Spot = FirstSpot + I; L.Candela = Spots[L.Spot].Candela; Looses.Add(L); }
	Spots.Add({Meters(Br::Punkt(Br::kInselS, 0.f), Br::kKopfHoch + 16.f), FLinearColor(1.f, .74f, .48f), 1500.f, 5200.f});
	BuildConvoy();
}
void ACallowayCity::BuildFarShore()
{
	FPanels Net; for (const calloway::FFlaeche& F : calloway::Fernnetz()) Area(Net, F);
	Finish(Net, TEXT("M_Skyline")); Mood(PanelMeshes.Last());
	static const FColor Tones[] = {FColor(255, 40, 60), FColor(60, 150, 255), FColor(255, 160, 50), FColor(60, 240, 190), FColor(200, 90, 255), FColor(255, 240, 210)};
	for (const calloway::FFernschild& S : calloway::Fernschilder())
	{
		FBox2D Uv(FVector2D(0, 0), FVector2D(1, 1)); float Aspect = 1.f; if (!SignBox(S.Text, Uv, Aspect)) continue;
		const FVector Front = FRotator(0, S.Dreh, 0).Vector(), Right = FVector(Front.Y, -Front.X, 0) * (S.Hoch * Aspect * .5f), Up(0, 0, S.Hoch * .5f), Mid(S.X, S.Y, S.Z); // Right: rechts fuer den, der davor steht
		Quad(Signs, Mid - Right + Up, Mid + Right + Up, Mid + Right - Up, Mid - Right - Up, Front); const int32 K = Signs.Points.Num() - 4; const FVector2D Corners[] = {FVector2D(Uv.Min.X, Uv.Min.Y), FVector2D(Uv.Max.X, Uv.Min.Y), FVector2D(Uv.Max.X, Uv.Max.Y), FVector2D(Uv.Min.X, Uv.Max.Y)};
		for (int32 I = 0; I < 4; ++I) { Signs.Uv[K + I] = Corners[I]; Signs.Info[K + I] = FVector2D(0, 1); Signs.Size[K + I] = FVector2D(S.Hoch * Aspect * .01f, S.Hoch * .01f); Signs.Tint[K + I] = Tones[S.Farbe % 6]; }
	}
}

// ---------------------------------------------------------------- Verkehr auf der Bruecke
void ACallowayCity::BuildConvoy()
{
	int32 Count[DriverForms] = {}; const FTransform Gone(FRotator::ZeroRotator, FVector(0, 0, -90000), FVector(.01f)); const float Round = Br::Runde(); FRandomStream R(77);
	for (int32 I = 0; I < ConvoySize; ++I) { FConvoy C; C.Way = Round * (I + R.FRandRange(-.28f, .28f)) / ConvoySize; C.Car = I * 7 % 5 % DriverForms; C.Slot = Count[C.Car]++; Convoy.Add(C); }
	// Batch gibt jedem Netz einen Stoff vor, ohne ihn gelten die eigenen des Modells
	const auto Stack = [&](const TCHAR* Model, int32 Many) -> UInstancedStaticMeshComponent*
	{
		UStaticMesh* Form = UCallowayInstance::Model(Model); if (!Form) return nullptr;
		UInstancedStaticMeshComponent* C = Batch(TEXT("Cube"), TEXT("M_Metall"), false, true); C->SetStaticMesh(Form); C->SetMaterial(0, nullptr); C->SetCullDistances(90000, 100000); for (int32 I = 0; I < Many; ++I) C->AddInstance(Gone);
		return C;
	};
	for (int32 F = 0; F < DriverForms; ++F) for (const TCHAR* Model : {Drivers[F].Body, Drivers[F].Door, Drivers[F].Door2})
	{
		UInstancedStaticMeshComponent* C = Stack(Model, Count[F]); ConvoyParts.Add(C); if (!C) continue;
		if (const int32 Slot = C->GetMaterialIndex(TEXT("Lack")); Slot >= 0) if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Lack")), this)) { M->SetVectorParameterValue(TEXT("Color"), Drivers[F].Color); C->SetMaterial(Slot, M); }
	}
	ConvoyParts.Add(Stack(TEXT("SM_Rad"), ConvoySize * 4));
	UInstancedStaticMeshComponent* Hulls = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Hulls->SetVisibility(false); UInstancedStaticMeshComponent* Front = Batch(TEXT("Cube"), TEXT("M_LampeWarm"), false, false); Mood(Front); UInstancedStaticMeshComponent* Back = Batch(TEXT("Cube"), TEXT("M_NeonRot"), false, false);
	for (int32 I = 0; I < ConvoySize; ++I) { Hulls->AddInstance(Gone); for (int32 K = 0; K < 2; ++K) { Front->AddInstance(Gone); Back->AddInstance(Gone); } }
	ConvoyParts.Append({Hulls, Front, Back});
}
void ACallowayCity::UpdateConvoy(float DT, const FVector& Eye)
{
	if (Convoy.Num() == 0 || ConvoyParts.Num() <= PartBack || !ConvoyParts[PartWheels]) return;
	const FVector Middle = Meters(Br::Punkt(500.f, 0.f), 0.f); if (FVector::Dist2D(Middle, Eye) > 190000.0) return; // von dort aus sieht sie niemand
	DT = FMath::Min(DT, .05f); const float Round = Br::Runde();
	// Wem sie ausweichen muessen: Lucian zu Fuss und sein Wagen
	TArray<FVector> Block; const ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>(); if (Mode && Mode->GetBoss()) Block.Add(Mode->GetBoss()->GetActorLocation()); if (Mode && Mode->GetCar()) Block.Add(Mode->GetCar()->GetActorLocation());
	for (int32 I = 0; I < Convoy.Num(); ++I)
	{
		FConvoy& C = Convoy[I]; const Br::FFahrt Now = Br::Fahrt(C.Way); float Room = 60.f;
		for (int32 K = 0; K < Convoy.Num(); ++K) if (K != I) { const float Ahead = FMath::Fmod(Convoy[K].Way - C.Way + Round, Round); Room = FMath::Min(Room, Ahead - 6.5f); }
		for (const FVector& B : Block)
		{
			if (FVector::Dist2D(B, Meters(Now.Ort, 0.f)) > 4500.0 || FMath::Abs(B.Z - Now.Hoch * 100.f) > 400.0) continue;
			for (float D = 3.f; D < 34.f && D < Room + 5.f; D += 1.5f) { const Br::FFahrt There = Br::Fahrt(C.Way + D); if (FVector::Dist2D(B, Meters(There.Ort, 0.f)) < 270.0) { Room = FMath::Min(Room, D - 5.5f); break; } }
		}
		const float Want = FMath::Min(Now.Tempo * (.86f + .05f * (I % 4)), FMath::Sqrt(FMath::Max(0.f, Room) * 7.f)); C.Pace = FMath::FInterpConstantTo(C.Pace, Want, DT, Want < C.Pace ? 9.f : 2.4f); C.Way = FMath::Fmod(C.Way + C.Pace * DT, Round);
		if (C.Pace < .3f && Room < 3.f) { C.Wait += DT; if (C.Wait > 5.f && FVector::Dist2D(Eye, Meters(Now.Ort, 0.f)) < 5000.0) { C.Wait = -9.f; UCallowayInstance::SoundAt(this, TEXT("Hupe"), Meters(Now.Ort, Now.Hoch + 1.f), .6f, 7000.f, .9f + .05f * (I % 5)); } } else C.Wait = 0.f;
		const Br::FFahrt P = Br::Fahrt(C.Way); const FRotator Turn(FMath::RadiansToDegrees(FMath::Atan2(P.Steil, 1.f)), P.Dreh, 0); const FVector At = Meters(P.Ort, P.Hoch); const FDriver& D = Drivers[C.Car]; const bool bLast = I + 1 == Convoy.Num();
		const auto Put = [&](int32 Part, int32 Index, const FVector& Offset, const FVector& Size, float Yaw = 0.f, float Spin = 0.f) { if (UInstancedStaticMeshComponent* M = ConvoyParts[Part]) M->UpdateInstanceTransform(Index, FTransform(Turn.Quaternion() * FRotator(Spin, Yaw, 0).Quaternion(), At + Turn.RotateVector(Offset), Size), true, bLast || Part < PartWheels, true); };
		const calloway::glas::FWagenmass* Size = calloway::glas::Finde(D.Name); Put(C.Car * 3, C.Slot, FVector(0, 0, 0), FVector(1.)); if (Size) for (int32 K = 0; K < 2; ++K) Put(C.Car * 3 + 1 + K, C.Slot, FVector(Size->AngelX, K ? -Size->AngelY : Size->AngelY, Size->AngelZ), FVector(1.));
		const float Spin = FMath::Fmod(C.Way / .375f * 57.29578f, 360.f); int32 Wheel = I * 4; for (const double X : {Size ? Size->Vorn : 155., Size ? Size->Hinten : -148.}) for (const float Y : {-74.f, 74.f}) Put(PartWheels, Wheel++, FVector(X, Y, 37.5), FVector(1.), Y < 0.f ? 0.f : 180.f, Y < 0.f ? -Spin : Spin);
		Put(PartHull, I, FVector(0, 0, 80), FVector(D.HalfX * 2., 184, 130) / 100.f); for (int32 K = 0; K < 2; ++K) { const float Y = K ? 66.f : -66.f; Put(PartFront, I * 2 + K, FVector(D.HalfX + 1., Y, 68), FVector(.03f, .22f, .13f)); Put(PartBack, I * 2 + K, FVector(-D.HalfX - 1., Y, 74), FVector(.03f, .20f, .10f)); }
	}
}
