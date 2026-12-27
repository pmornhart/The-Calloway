// Eigene Haeuser der Orte, Laeden und Clubs: Aussehen, Einrichtung, Leute, Tueren, Klang und die kleinen Dinge, die man dort tun kann.
#include "CallowayHaeuser.h"
#include "CallowayTakt.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayMode.h"
#include "CallowayUi.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Sound/SoundBase.h"
#include "CallowayBuehne.h"
#include "Core/CallowayStueck.h"

namespace Oh = calloway::orte;

namespace
{
	constexpr float NearIn = 5000.f, NearOut = 6500.f, GuestsIn = 4600.f;
	FLinearColor LampTone(int32 I)
	{
		static const FLinearColor T[] = {{1.f, .72f, .44f}, {1.f, .60f, .26f}, {1.f, .92f, .80f}, {.74f, .86f, 1.f}, {1.f, .10f, .07f}, {.12f, .30f, 1.f}, {.18f, 1.f, .42f}, {1.f, .16f, .55f}, {.52f, .20f, 1.f}, {.10f, .85f, .85f}, {1.f, .38f, .08f}}; return T[FMath::Clamp(I, 0, 10)];
	}
	/** Raumgeraeusch aus den vorhandenen Klaengen und wie laut. */
	struct FHum { const TCHAR* Sound; float Volume; };
	FHum HumOf(const FString& K)
	{
		if (K == TEXT("Club")) return {TEXT("Amb_Club"), .8f};
		if (K == TEXT("Jazz") || K == TEXT("Bar") || K == TEXT("Hotel") || K == TEXT("Cafe")) return {TEXT("Radio_Samt"), .30f};
		if (K == TEXT("Kneipe") || K == TEXT("Casino") || K == TEXT("Laden")) return {TEXT("Radio_Tango"), .16f};
		if (K == TEXT("Spielhalle") || K == TEXT("Studio")) return {TEXT("Radio_Neon"), .30f};
		if (K == TEXT("Bahnhof")) return {TEXT("Amb_Bahnhof"), .7f};
		if (K == TEXT("Hafen")) return {TEXT("Amb_Hafen"), .5f};
		if (K == TEXT("Industrie") || K == TEXT("Werkstatt") || K == TEXT("Lager") || K == TEXT("Halle") || K == TEXT("Hof")) return {TEXT("Amb_Industrie"), .4f};
		if (K == TEXT("Bad")) return {TEXT("Amb_Traufe"), .5f};
		if (K == TEXT("Markt") || K == TEXT("Zirkus") || K == TEXT("Rennbahn") || K == TEXT("Boxhalle") || K == TEXT("Boerse") || K == TEXT("Theater") || K == TEXT("Kino")) return {TEXT("Amb_Menge"), .4f};
		return {nullptr, 0.f};
	}
	Oh::FOrt HomeSpot(const FVector& P) { return {static_cast<float>(P.X), static_cast<float>(P.Y)}; }
	bool LevelWith(const FVector& P, const Oh::FHaus& H) { return P.Z > -70. && P.Z < FMath::Max(330.f, H.Hoch); }
}

ACallowayHaeuser::ACallowayHaeuser()
{
	PrimaryActorTick.bCanEverTick = false; SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")));
}
bool ACallowayHaeuser::Has(const Oh::FHaus* H)
{
	const FString Id = H ? FString(UTF8_TO_TCHAR(H->Id)) : FString(); return H && UCallowayInstance::Model(TEXT("SM_Haus_") + Id) && (!H->bBegehbar || UCallowayInstance::Model(TEXT("SM_Innen_") + Id)) && (H->Tueren.N == 0 || UCallowayInstance::Model(TEXT("SM_Tuer_") + Id));
}
UStaticMeshComponent* ACallowayHaeuser::Part(UStaticMesh* What, const FTransform& Where, float Cull, bool bShadow)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(GetRootComponent()); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(bShadow); C->SetCullDistance(Cull);
	C->RegisterComponent(); C->SetWorldTransform(Where); return C;
}
UInstancedStaticMeshComponent* ACallowayHaeuser::Many(AActor* On, UStaticMesh* What, float Cull)
{
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(On); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(On->GetRootComponent()); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(false);
	if (Cull > 0.f) C->SetCullDistances(static_cast<int32>(Cull * .8f), static_cast<int32>(Cull));
	C->RegisterComponent(); return C;
}

// ---------------------------------------------------------------- Aussen: steht immer
void ACallowayHaeuser::Place(const Oh::FHaus& H, const FTransform& At)
{
	const FString Id = UTF8_TO_TCHAR(H.Id); FHome Home; Home.House = &H; Home.At = At; Home.Leaf = Leaves.Num();
	Part(UCallowayInstance::Model(TEXT("SM_Haus_") + Id), At, 90000.f, true);
	if (H.bBegehbar) Part(UCallowayInstance::Model(TEXT("SM_Innen_") + Id), At, 10000.f, false); // durch die Fenster sieht man bis hierher hinein, dahinter reicht der Schein
	UStaticMesh* Door = H.Tueren.N > 0 ? UCallowayInstance::Model(TEXT("SM_Tuer_") + Id) : nullptr; for (int32 I = 0; I < H.Tueren.N; ++I) { Leaves.Add(Part(Door, At, 12000.f, false)); }
	Homes.Add(Home); for (int32 I = 0; I < H.Tueren.N; ++I) Leaf(Homes.Last(), I, 0.);
	// Aus der Ferne ersetzt ein warmer Schein hinter dem Glas das Innere
	if (H.bBegehbar) for (const Oh::FFlur& F : H.Flur) if (F.bDach && F.X1 - F.X0 > 200.f && F.Y1 - F.Y0 > 200.f)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(GetRootComponent()); C->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cube"))); C->SetMaterial(0, UCallowayInstance::Material(TEXT("M_Ladenschein"))); C->SetCollisionProfileName(TEXT("NoCollision"));
		C->SetCastShadow(false); C->MinDrawDistance = 9800.f; C->SetCullDistance(60000.f); C->RegisterComponent(); C->SetWorldTransform(FTransform(FRotator::ZeroRotator, FVector(F.X0 + F.X1, F.Y0 + F.Y1, F.H) * .5, FVector(F.X1 - F.X0 - 70.f, F.Y1 - F.Y0 - 70.f, F.H - 60.f) / 100.) * At);
	}
	// Alles, wogegen man laeuft. Ueber niedrige Moebel schaut die Kamera hinweg.
	for (int32 I = 0; I < 2; ++I) if (TObjectPtr<UInstancedStaticMeshComponent>& To = I ? Lows : Walls; !To) { To = Many(this, UCallowayInstance::Shape(TEXT("Cube")), 0.f); To->SetVisibility(false); To->SetCollisionProfileName(TEXT("BlockAll")); if (I) To->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
	const auto Solid = [&](const Oh::FKasten& K) { (K.Z1 < 150.f ? Lows : Walls)->AddInstance(FTransform(FRotator::ZeroRotator, FVector(K.X0 + K.X1, K.Y0 + K.Y1, K.Z0 + K.Z1) * .5, FVector(K.X1 - K.X0, K.Y1 - K.Y0, K.Z1 - K.Z0) / 100.) * At, true); };
	for (const Oh::FKasten& K : H.Huelle) Solid(K); 
	for (const Oh::FKasten& K : H.Hind) Solid(K);
	for (const Oh::FMoebel& M : H.Moebel) if (M.bAussen) if (UStaticMesh* What = UCallowayInstance::Model(UTF8_TO_TCHAR(Oh::Modell(M.Modell))))
	{
		TObjectPtr<UInstancedStaticMeshComponent>& To = Outside.FindOrAdd(M.Modell); if (!To) { To = Many(this, What, 14000.f); To->SetCastShadow(true); }
		To->AddInstance(FTransform(FRotator(0, M.Dreh, 0), FVector(M.X, M.Y, M.Z), FVector(M.Gross)) * At, true);
	}
}
void ACallowayHaeuser::Leaf(const FHome& H, int32 I, double Open)
{
	if (!Leaves.IsValidIndex(H.Leaf + I) || !Leaves[H.Leaf + I]) return;
	const Oh::FTuer& T = H.House->Tueren[I]; const float Soft = T.bSchiebt ? FMath::SmoothStep(0.f, 1.f, static_cast<float>(Open)) : 0.f; const double Turn = T.bSchiebt ? 0. : (T.Spiegel ? 1. : -1.) * FMath::RadiansToDegrees(Open); const FVector Along = FRotator(0, T.Dreh, 0).Vector();
	Leaves[H.Leaf + I]->SetWorldTransform(FTransform(FRotator(0, T.Dreh + Turn, 0), FVector(T.X, T.Y, 0) + Along * (T.bSchiebt ? T.Breit * .92f * Soft : 0.f)) * H.At);
}
double ACallowayHaeuser::Far(int32 I, const FVector& Eye) const
{
	const FHome& H = Homes[I]; const FVector P = H.At.InverseTransformPosition(Eye); const double X = FMath::Max(0., FMath::Abs(P.X) - H.House->Breit * .5), Y = FMath::Max(FMath::Max(-P.Y, P.Y - H.House->Tief), 0.); return FMath::Sqrt(X * X + Y * Y) + FMath::Max(0., FMath::Abs(P.Z) - 3000.);
}
int32 ACallowayHaeuser::Inside(const FVector& World) const
{
	for (const FRoom& R : Rooms) if (R.Home >= 0) { const FHome& H = Homes[R.Home]; const FVector P = H.At.InverseTransformPosition(World); if (H.House->bBegehbar && LevelWith(P, *H.House) && Oh::Drin(*H.House, HomeSpot(P))) return R.Home; }
	return -1;
}
bool ACallowayHaeuser::Roofed(const FVector& World) const { const int32 I = Inside(World); return I >= 0 && Oh::UnterDach(*Homes[I].House, HomeSpot(Homes[I].At.InverseTransformPosition(World))); }
FVector ACallowayHaeuser::Way(const FVector& From, const FVector& To)
{
	if (FMath::Abs(From.Z - To.Z) > 400.) return To;
	for (FRoom& R : Rooms) if (R.Home >= 0 && Homes[R.Home].House->bBegehbar)
	{
		const FHome& H = Homes[R.Home]; const Oh::FOrt A = HomeSpot(H.At.InverseTransformPosition(From)), B = HomeSpot(H.At.InverseTransformPosition(To)); const bool bA = Oh::Drin(*H.House, A, -30.f), bB = Oh::Drin(*H.House, B, -30.f); if (!bA && !bB) continue;
		if (!R.Ways) R.Ways = std::make_shared<Oh::FWege>(*H.House);
		// Liegt das andere Ende weit draussen, geht es erst einmal vor die Haustuer
		const Oh::FOrt Front{0.f, -FMath::Min(200.f, H.House->Vor + 100.f)}; Oh::FOrt W = R.Ways->Schritt(bA || R.Ways->Zelle(A) >= 0 ? A : Front, bB || R.Ways->Zelle(B) >= 0 ? B : Front); if (!bA && R.Ways->Zelle(A) < 0) W = Front;
		FVector Out = H.At.TransformPosition(FVector(W.X, W.Y, 0)); Out.Z = To.Z; return Out;
	}
	return To;
}

// ---------------------------------------------------------------- Einrichten, wenn Lucian in die Naehe kommt
void ACallowayHaeuser::Open(FRoom& R, int32 I)
{
	FCallowayTakt::Neu(TEXT("Zimmer")); Close(R); AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Homes[I].At.GetLocation(), FRotator::ZeroRotator); if (!A) return;
	A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); R.Host = A; R.Home = I; R.Stage = 0; const Oh::FHaus& H = *Homes[I].House; R.Swing.Init({}, H.Tueren.N); R.Locked.Init(false, H.Tueren.N); for (const Oh::FMoebel& M : H.Moebel) if (!M.bAussen) R.Kinds.AddUnique(M.Modell);
}
void ACallowayHaeuser::Close(FRoom& R)
{
	// Aus dem Blick sofort, aus dem Speicher nacheinander (siehe Step)
	for (const TWeakObjectPtr<ACallowayFighter>& G : R.Guests) if (G.IsValid()) { G->SetActorHiddenInGame(true); G->SetActorEnableCollision(false); G->SetActorTickEnabled(false); Leaving.Add(G); }
	if (R.Show.IsValid()) R.Show->Destroy();
	if (R.Host.IsValid()) R.Host->Destroy();
	if (R.Home >= 0) for (int32 I = 0; I < Homes[R.Home].House->Tueren.N; ++I) Leaf(Homes[R.Home], I, 0.);
	R = FRoom();
}
void ACallowayHaeuser::Clear() { for (FRoom& R : Rooms) Close(R); }
void ACallowayHaeuser::Furnish(FRoom& R)
{
	const FHome& Home = Homes[R.Home]; const Oh::FHaus& H = *Home.House; AStaticMeshActor* Host = R.Host.Get(); if (!Host) return;
	const int32 Kinds = R.Kinds.Num(), I = R.Stage++; if (I > Kinds + H.Lampen.N) { R.Stage = I; return; }
	if (I < Kinds) // je Bild eine Art Moebel, alle auf einmal
	{
		UStaticMesh* What = UCallowayInstance::Model(UTF8_TO_TCHAR(Oh::Modell(R.Kinds[I]))); if (!What) return;
		UInstancedStaticMeshComponent* C = Many(Host, What, 9000.f); for (const Oh::FMoebel& M : H.Moebel) if (!M.bAussen && M.Modell == R.Kinds[I]) C->AddInstance(FTransform(FRotator(0, M.Dreh, 0), FVector(M.X, M.Y, M.Z), FVector(M.Gross)) * Home.At, true);
		return;
	}
	if (I < Kinds + H.Lampen.N) // warmes Licht ohne Schatten, geht mit der Entfernung an
	{
		const Oh::FLampe& L0 = H.Lampen[I - Kinds]; if (L0.bAussen || R.Lights.Num() >= 14) return;
		UPointLightComponent* L = NewObject<UPointLightComponent>(Host); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Host->GetRootComponent()); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 0.f; L->LightColor = LampTone(L0.Farbe).ToFColor(true); L->AttenuationRadius = L0.Weit;
		L->SourceRadius = 14.f; L->CastShadows = false; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(Home.At.TransformPosition(FVector(L0.X, L0.Y, L0.Z))); R.Lights.Add(L); return;
	}
	// Riegel fuer verschlossene Tueren und das Geraeusch im Raum
	for (const Oh::FTuer& T : H.Tueren)
	{
		const FVector Along = FRotator(0, T.Dreh, 0).Vector(); UStaticMeshComponent* B = NewObject<UStaticMeshComponent>(Host); B->SetMobility(EComponentMobility::Movable); B->SetupAttachment(Host->GetRootComponent()); B->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cube"))); B->SetVisibility(false); B->SetCollisionProfileName(TEXT("NoCollision"));
		B->RegisterComponent(); B->SetWorldTransform(FTransform(FRotator(0, T.Dreh, 0), FVector(T.X, T.Y, 110) - Along * T.Breit * .5f, FVector(T.Breit, 12, 220) / 100.) * Home.At); R.Bolts.Add(B);
	}
	if (const FHum Hum = HumOf(UTF8_TO_TCHAR(H.Klang)); Hum.Sound) if (USoundBase* S = UCallowayInstance::Sound(Hum.Sound))
	{
		UAudioComponent* C = NewObject<UAudioComponent>(Host); C->bAutoActivate = false; C->SetSound(S); C->bOverrideAttenuation = true; C->AttenuationOverrides.bAttenuate = true; C->AttenuationOverrides.bSpatialize = true; C->AttenuationOverrides.FalloffDistance = H.Tief * .6f + 700.f;
		C->RegisterComponent(); C->SetWorldLocation(Home.At.TransformPosition(FVector(0, H.Tief * .45f, 220))); C->SetVolumeMultiplier(FMath::Max(.001f, Hum.Volume * UCallowayInstance::Options().WorldLevel())); C->Play();
	}
}

void ACallowayHaeuser::Raise(const calloway::hausraum::FPlan& Plan, const FVector& At, AStaticMeshActor& Host)
{
	const Oh::FHaus& H = *Plan.Haus; const FString Id = UTF8_TO_TCHAR(H.Id); const Oh::FOrt O = Plan.Rein(Oh::FOrt{0.f, 0.f}); const FTransform T(FRotator(0, 90.f * Plan.Dreh, 0), At + FVector(O.X, O.Y, 0));
	const auto Piece = [&](UStaticMesh* What, const FTransform& Where) -> UStaticMeshComponent* { if (!What) return nullptr; UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(&Host); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Host.GetRootComponent()); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); C->RegisterComponent(); C->SetWorldTransform(Where); return C; };
	Piece(UCallowayInstance::Model(TEXT("SM_Haus_") + Id), T); Piece(UCallowayInstance::Model(TEXT("SM_Innen_") + Id), T);
	UStaticMesh* Door = H.Tueren.N > 0 ? UCallowayInstance::Model(TEXT("SM_Tuer_") + Id) : nullptr; CopyOf = &H; CopyAt = T; CopyLeaves.Reset(); CopySwing.Init({}, H.Tueren.N); for (const Oh::FTuer& D : H.Tueren) CopyLeaves.Add(Piece(Door, FTransform(FRotator(0, D.Dreh, 0), FVector(D.X, D.Y, 0)) * T));
	TMap<int32, UInstancedStaticMeshComponent*> Kinds; for (const Oh::FMoebel& M : H.Moebel) if (!M.bAussen && !Plan.Weicht({M.X, M.Y}, M.Z))
	{
		UInstancedStaticMeshComponent*& C = Kinds.FindOrAdd(M.Modell); if (!C) { UStaticMesh* What = UCallowayInstance::Model(UTF8_TO_TCHAR(Oh::Modell(M.Modell))); if (!What) continue; C = Many(&Host, What, 0.f); }
		C->AddInstance(FTransform(FRotator(0, M.Dreh, 0), FVector(M.X, M.Y, M.Z), FVector(M.Gross)) * T, true);
	}
	// Die Lampen des Hauses, die naechsten zuerst
	TArray<const Oh::FLampe*> Near; for (const Oh::FLampe& L : H.Lampen) if (!L.bAussen) Near.Add(&L);
	Near.Sort([&Plan](const Oh::FLampe& A, const Oh::FLampe& B) { return calloway::raum::Weite({A.X, A.Y}, Plan.Mitte) < calloway::raum::Weite({B.X, B.Y}, Plan.Mitte); });
	for (int32 I = 0; I < FMath::Min(14, Near.Num()); ++I)
	{
		const Oh::FLampe& L0 = *Near[I]; UPointLightComponent* L = NewObject<UPointLightComponent>(&Host); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Host.GetRootComponent()); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 30.f * L0.Kraft; L->LightColor = LampTone(L0.Farbe).ToFColor(true);
		L->AttenuationRadius = L0.Weit; L->SourceRadius = 14.f; L->CastShadows = false; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(T.TransformPosition(FVector(L0.X, L0.Y, L0.Z)));
	}
	if (calloway::buehne::Spielt(H.Id)) ACallowayBuehne::Open(Host, T, GetWorld()->GetTimeSeconds());
}

// ---------------------------------------------------------------- Leute
void ACallowayHaeuser::Invite(FRoom& R)
{
	const FHome& Home = Homes[R.Home]; const Oh::FHaus& H = *Home.House; bool bShop = false; for (const calloway::FShop& S : calloway::Shops()) bShop = bShop || Oh::HausVon(S) == &H;
	const auto Come = [&](const FVector& At, float Yaw, int32 Spot, bool bStaff)
	{
		FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn; const int32 Nr = R.Home * 5 + Spot * 3 + (bStaff ? 1 : 0);
		ACallowayFighter* X = GetWorld()->SpawnActor<ACallowayFighter>(ACallowayFighter::StaticClass(), Home.At.TransformPosition(At), FRotator::ZeroRotator, P); if (!X) return X;
		X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, bStaff ? FLinearColor(.03f, .03f, .035f) : FLinearColor::MakeFromHSV8(static_cast<uint8>(Nr * 47 % 256), 70, static_cast<uint8>(30 + Nr * 13 % 60)), false, Nr % 2 == 0, FString::Printf(TEXT("Passant %d"), 1 + Nr % 8));
		X->SetActorRotation(FRotator(0, Home.At.GetRotation().Rotator().Yaw + Yaw, 0)); R.Guests.Add(X); R.GuestSpot.Add(Spot); return X;
	};
	// Erst das Personal, dann wer sitzt, dann wer nur dasteht. Wer an der Theke eines Ladens bedient, kommt von dort (UpdateSpots).
	int32 Seq = 0; const auto Turn = [&]() { return Seq++ >= R.Next; };
	if (R.Guests.Num() < 8) for (const bool bStaff : {true, false})
	{
		if (!bStaff) for (int32 I = 0; I < H.Sitze.N; ++I) if (H.Sitze[I].bGast && Turn())
		{
			const Oh::FSitz& S = H.Sitze[I]; const FVector At = FVector(S.X, S.Y, 92.f + S.H - 47.f) + FRotator(0, S.Blick, 0).Vector() * 18.f; /* im Sitzen liegt die Huefte hinter dem Mittelpunkt der Figur */ ACallowayFighter* X = Come(At, S.Blick, 100 + I, false); R.Next = Seq; if (!X) return;
			X->GetCharacterMovement()->DisableMovement(); X->SetActorLocation(Home.At.TransformPosition(At)); X->Stage(true); X->SitNow(); return;
		}
		for (int32 I = 0; I < H.Leute.N; ++I)
		{
			const Oh::FMensch& M = H.Leute[I]; if (M.bPersonal != bStaff || (bShop && H.bTheke && FMath::Abs(M.X - H.Wirt.X) < 5.f && FMath::Abs(M.Y - H.Wirt.Y) < 5.f) || !Turn()) continue;
			ACallowayFighter* X = Come(FVector(M.X, M.Y, M.Z + 100.f), M.Blick, I, bStaff); R.Next = Seq; if (!X) return;
			X->bWalks = false; const Oh::ETut T = static_cast<Oh::ETut>(M.Tut);
			X->Act(T == Oh::ETut::Redet || T == Oh::ETut::Singt ? "beide" : T == Oh::ETut::Schaut || T == Oh::ETut::Raucht || T == Oh::ETut::Trinkt ? "kinn" : T == Oh::ETut::Arbeitet || T == Oh::ETut::Schreibt || T == Oh::ETut::Tippt || T == Oh::ETut::Spielt || T == Oh::ETut::Putzt || T == Oh::ETut::Boxt ? "vor" : T == Oh::ETut::Tanzt ? "schraeg" : "gefaltet"); return;
		}
	}
	R.bGuests = true; if (calloway::buehne::Spielt(H.Id) && !R.Show.IsValid()) if (AStaticMeshActor* Host = R.Host.Get()) R.Show = ACallowayBuehne::Open(*Host, Home.At, GetWorld()->GetTimeSeconds()); // das Stueck laeuft schon, wenn man hereinkommt
}
void ACallowayHaeuser::Guests(FRoom& R, bool bFear)
{
	const FHome& Home = Homes[R.Home]; const Oh::FHaus& H = *Home.House; const float Now = GetWorld()->GetTimeSeconds(); const bool bTalk = Now > R.NextTalk; if (bTalk) R.NextTalk = Now + 3.4f;
	if (bFear) R.Scared = Now + 20.f;
	if (R.Show.IsValid()) R.Show->bFear = Now < R.Scared;
	for (int32 I = R.Guests.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* X = R.Guests[I].Get(); if (!X) { R.Guests.RemoveAt(I); R.GuestSpot.RemoveAt(I); continue; }
		if (X->bDown || X->IsKnockedDown()) continue;
		if (bFear && !X->bPanic) { X->bPanic = true; X->FearUntil = Now + 30.f; if (X->Seated() > 0.f) { X->CutScene(); X->Stage(false); } X->GetCharacterMovement()->SetMovementMode(MOVE_Walking); X->Act("angst"); X->bWalks = true; X->EndWait(); }
		if (X->bPanic) // hinaus und die Strasse hinunter
		{
			const FVector P = Home.At.InverseTransformPosition(X->GetActorLocation()); if (Now > X->FearUntil || P.Y < -900. || FMath::Abs(P.X) > H.Breit * .5 + 2200.) { X->Destroy(); R.Guests.RemoveAt(I); R.GuestSpot.RemoveAt(I); continue; }
			X->FollowTarget = Oh::Drin(H, HomeSpot(P), -30.f) ? Way(X->GetActorLocation(), Home.At.TransformPosition(FVector(0, -FMath::Min(200.f, H.Vor + 100.f), 0))) : Home.At.TransformPosition(FVector(P.X < 0. ? -H.Breit * .5f - 2600.f : H.Breit * .5f + 2600.f, -260, 0)); continue;
		}
		// Wer redet, bewegt den Mund und die Haende, der Rest schaut herum
		const int32 Spot = R.GuestSpot[I]; if (Spot >= 100)
		{	// Wer sitzt, bleibt genau auf seinem Stuhl und schaut zum Tisch, egal was ihn anrempelt oder dreht
			const Oh::FSitz& S = H.Sitze[Spot - 100]; const FVector Want = Home.At.TransformPosition(FVector(S.X, S.Y, 92.f + S.H - 47.f) + FRotator(0, S.Blick, 0).Vector() * 18.f); const FRotator Look(0, Home.At.GetRotation().Rotator().Yaw + S.Blick, 0);
			if (FVector::DistSquared(X->GetActorLocation(), Want) > 4. || FMath::Abs(FRotator::NormalizeAxis(X->GetActorRotation().Yaw - Look.Yaw)) > 1.) X->SetActorLocationAndRotation(Want, Look); continue;
		}
		if (!bTalk) continue;
		if (const Oh::ETut T = static_cast<Oh::ETut>(H.Leute[Spot].Tut); T == Oh::ETut::Redet || T == Oh::ETut::Singt) { if ((I + static_cast<int32>(Now)) % 2 == 0) { X->Talk("", "Das habe ich dir doch gleich gesagt, oder etwa nicht?", 2.6f); X->Act("hand"); } else { X->Listen(3.f); X->Act("arme_runter"); } }
	}
}

// ---------------------------------------------------------------- Tueren und jedes Bild
void ACallowayHaeuser::Swing(FRoom& R, float DeltaSeconds, const TArray<ACallowayFighter*>& People, bool bShut)
{
	const FHome& Home = Homes[R.Home]; const Oh::FHaus& H = *Home.House;
	for (int32 I = 0; I < H.Tueren.N && I < R.Swing.Num(); ++I)
	{
		const Oh::FTuer& T = H.Tueren[I]; calloway::tuer::FBlatt& B = R.Swing[I]; const double Was = B.Winkel; bool bWant = false;
		if (T.bSchiebt)
		{	// Schiebetuer: ein Fuehler sieht, wer kommt
			const FVector Mid = FVector(T.X, T.Y, 100) - FRotator(0, T.Dreh, 0).Vector() * T.Breit * .5;
			for (const ACallowayFighter* X : People) if (X) { const FVector P = Home.At.InverseTransformPosition(X->GetActorLocation()); if (LevelWith(P, H) && FVector::Dist2D(P, Mid) < 235. && (!bShut || P.Y > T.Y + 10.)) bWant = true; }
			B.Winkel = FMath::FInterpConstantTo(static_cast<float>(B.Winkel), bWant ? 1.f : 0.f, DeltaSeconds, bWant ? 1.5f : .8f); B.bGing = Was == 0. && B.Winkel > 0.; B.bFiel = false;
		}
		else ACallowayFighter::SwingLeaf(B, Home.At, FVector(T.X, T.Y, 0), T.Spiegel ? 1. : -1., T.Breit, People, DeltaSeconds, bShut);
		const FVector Ear = Home.At.TransformPosition(FVector(T.X, T.Y, 110)); if (B.bGing && (T.bSchiebt ? !T.Spiegel : !T.Spiegel || !R.Swing.IsValidIndex(I - 1) || R.Swing[I - 1].Winkel == 0.)) UCallowayInstance::SoundAt(this, TEXT("Ladentuer"), Ear, .6f, 1600.f); if (B.bFiel) UCallowayInstance::SoundAt(this, TEXT("Tuer_zu"), Ear, .45f, 1200.f);
		if (B.Winkel != Was) Leaf(Home, I, B.Winkel); const double Now = B.Winkel;
		if (R.Bolts.IsValidIndex(I) && R.Bolts[I].IsValid()) { const bool bLock = bShut && !bWant && Now == 0.; if (R.Locked[I] != bLock) { R.Locked[I] = bLock; R.Bolts[I]->SetCollisionProfileName(bLock ? TEXT("BlockAll") : TEXT("NoCollision")); } }
	}
}
void ACallowayHaeuser::StepCopy(float DeltaSeconds, const TArray<ACallowayFighter*>& People)
{
	if (!CopyOf) return;
	for (int32 I = 0; I < CopyLeaves.Num(); ++I) if (UStaticMeshComponent* C = CopyLeaves[I].Get())
	{
		const Oh::FTuer& T = CopyOf->Tueren[I]; if (T.bSchiebt || T.Y < 60.f) continue; // nur zwischen den Zimmern
		calloway::tuer::FBlatt& B = CopySwing[I]; const double Was = B.Winkel; ACallowayFighter::SwingLeaf(B, CopyAt, FVector(T.X, T.Y, 0), T.Spiegel ? 1. : -1., T.Breit, People, DeltaSeconds, false);
		const FVector Ear = CopyAt.TransformPosition(FVector(T.X, T.Y, 110)); if (B.bGing) UCallowayInstance::SoundAt(this, TEXT("Ladentuer"), Ear, .6f, 1600.f); if (B.bFiel) UCallowayInstance::SoundAt(this, TEXT("Tuer_zu"), Ear, .45f, 1200.f);
		if (B.Winkel != Was) C->SetWorldTransform(FTransform(FRotator(0, T.Dreh + (T.Spiegel ? 1. : -1.) * FMath::RadiansToDegrees(B.Winkel), 0), FVector(T.X, T.Y, 0)) * CopyAt);
	}
}
void ACallowayHaeuser::Step(float DeltaSeconds, const FVector& Eye, const TArray<ACallowayFighter*>& People, bool bShut, bool bGuests, bool bFear)
{
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Haeuser); const float Now = GetWorld()->GetTimeSeconds();
	if (Leaving.Num() > 0) if (const TWeakObjectPtr<ACallowayFighter> Old = Leaving.Pop(); Old.IsValid()) Old->Destroy();
	if (Now > NextLook)
	{
		NextLook = Now + .3f; int32 Best[RoomCount] = {-1, -1}; double Way0[RoomCount] = {NearIn, NearIn};
		for (int32 I = 0; I < Homes.Num(); ++I) if (Homes[I].House->bBegehbar) { const double D = Far(I, Eye); if (D < Way0[0]) { Best[1] = Best[0]; Way0[1] = Way0[0]; Best[0] = I; Way0[0] = D; } else if (D < Way0[1]) { Best[1] = I; Way0[1] = D; } }
		for (FRoom& R : Rooms) if (R.Home >= 0 && R.Home != Best[0] && R.Home != Best[1] && (Far(R.Home, Eye) > NearOut || (Best[1] >= 0 && Far(R.Home, Eye) > Way0[1] * 1.3 + 200.))) Close(R);
		for (const int32 B : Best) if (B >= 0 && Rooms[0].Home != B && Rooms[1].Home != B) for (FRoom& R : Rooms) if (R.Home < 0) { Open(R, B); break; }
	}
	for (FRoom& R : Rooms) if (R.Home >= 0)
	{
		Furnish(R); const double D = Far(R.Home, Eye); const Oh::FHaus& H = *Homes[R.Home].House; const float Fade = FMath::Clamp(static_cast<float>(1.5 - D / 3600.), 0.f, 1.f); int32 L = 0;
		for (const Oh::FLampe& L0 : H.Lampen) if (!L0.bAussen && R.Lights.IsValidIndex(L)) { const float Want = 30.f * L0.Kraft * Fade; if (UPointLightComponent* C = R.Lights[L].Get(); C && FMath::Abs(C->Intensity - Want) > .3f) C->SetIntensity(Want); ++L; }
		if (bGuests && !bFear && !R.bGuests && D < GuestsIn && R.Stage > R.Kinds.Num() && (Now > NextGuest || D < 1200.)) { NextGuest = Now + .12f; Invite(R); }
		if (!bGuests && R.Next > 0) { for (const TWeakObjectPtr<ACallowayFighter>& G : R.Guests) if (G.IsValid()) G->Destroy(); R.Guests.Reset(); R.GuestSpot.Reset(); R.bGuests = false; R.Next = 0; if (R.Show.IsValid()) R.Show->Destroy(); }
		Guests(R, bFear); TArray<ACallowayFighter*> All = People; for (const TWeakObjectPtr<ACallowayFighter>& G : R.Guests) if (G.IsValid() && G->bPanic) All.Add(G.Get());
		Swing(R, DeltaSeconds, All, bShut);
	}
}

// ================================================================ Lucian im Haus
bool ACallowayMode::InHouse() const { return City && City->Homes && Boss && !bDriving && !bInRoom && City->Homes->Inside(Boss->GetActorLocation()) >= 0; }
/** Kleine Sache zum Tun in Reichweite. Liefert das Haus, Which die Nummer darin. */
int32 ACallowayMode::HouseThing(int32& Which) const
{
	Which = -1; if (!InHouse() || Ui != ECallowayUi::Play || InCombat() || Boss->bDown || Game().InPast()) return -1;
	const int32 I = City->Homes->Inside(Boss->GetActorLocation()); const Oh::FHaus& H = City->Homes->House(I); const FVector P = City->Homes->Frame(I).InverseTransformPosition(Boss->GetActorLocation()); double Best = 1e9;
	const bool bOwn = calloway::raum::Zuhause(Game()) && UCallowayInstance::Model(TEXT("SM_Raum_Buero")) && UCallowayInstance::Model(TEXT("SM_Raum_Zimmer"));
	for (int32 K = 0; K < H.Tun.N; ++K) { const Oh::FTun& T = H.Tun[K]; if (Oh::EigeneTuer(T) && !bOwn) continue; const double D = FVector::Dist2D(P, FVector(T.X, T.Y, 0)); if (D < (T.bSitzt ? 150. : 110.) && D < Best) { Best = D; Which = K; } }
	return Which >= 0 ? I : -1;
}
FString ACallowayMode::HouseHint() const
{
	const FString Key = TEXT("[") + UCallowayInstance::Options().KeyName(ECallowayKey::Interact) + TEXT("] "); if (bHouseSeat) return Key + TEXT("Aufstehen");
	int32 Which = -1; const int32 I = HouseThing(Which); return I >= 0 ? Key + FString(UTF8_TO_TCHAR(City->Homes->House(I).Tun[Which].Text)) : FString();
}
/** Hingehen, umdrehen, setzen und genauso wieder hoch. Die Fuesse stehen, waehrend der Koerper sinkt. */
void ACallowayMode::HouseMove(float DeltaSeconds)
{
	UCharacterMovementComponent* Move = Boss->GetCharacterMovement(); const float Now = GetWorld()->GetTimeSeconds(), T = Now - HouseGoAt; const FVector Me = Boss->GetActorLocation(); const FRotator Want(0, HouseYaw, 0);
	const auto Toward = [this, &Me](const FVector& To) { const FVector Way(To.X - Me.X, To.Y - Me.Y, 0); Boss->ConsumeMovementInputVector(); Boss->AddMovementInput(Way.GetSafeNormal2D()); return Way.Size(); };
	if (HouseGo == 1)
	{
		const bool bLast = HouseStep + 1 >= HousePath.Num(); if (bLast) { Move->bOrientRotationToMovement = false; Move->MaxFlySpeed = 80.f; Boss->SetActorRotation(FMath::RInterpConstantTo(Boss->GetActorRotation(), Want, DeltaSeconds, 270.f)); }
		if (Toward(HousePath[HouseStep]) < (bLast ? 7.f : 16.f)) ++HouseStep;
		if (HouseStep >= HousePath.Num() || T > 9.f) { Boss->ConsumeMovementInputVector(); Move->StopMovementImmediately(); Move->DisableMovement(); HouseGo = 2; HouseGoAt = Now; }
	}
	else if (HouseGo == 2)
	{
		Boss->SetActorLocationAndRotation(FMath::VInterpTo(Me, HouseFoot, DeltaSeconds, 8.f), FMath::RInterpConstantTo(Boss->GetActorRotation(), Want, DeltaSeconds, 270.f));
		if (T > .8f || (FVector::Dist2D(Me, HouseFoot) < 1. && FMath::Abs(FRotator::NormalizeAxis(Boss->GetActorRotation().Yaw - HouseYaw)) < 2.)) { Boss->SetActorLocationAndRotation(HouseFoot, Want); Boss->SetActorEnableCollision(true); Boss->Stage(true); Boss->Act("setzen"); HouseGo = 3; }
	}
	else if (HouseGo == 3 || HouseGo == 4)
	{
		Boss->SetActorLocation(FMath::Lerp(HouseFoot, HouseBack, static_cast<double>(Boss->Seated()))); if (HouseGo == 3 || (Boss->Seated() > .02f && T < 3.f) || T < .2f) return;
		if (HousePath.Num() < 2) { FadeAlpha = 1.f; bFadeOut = false; HouseRise(); return; }
		Boss->CutScene(); Boss->SetActorLocation(HouseFoot); Boss->SetActorEnableCollision(false); Move->SetMovementMode(MOVE_Flying); Move->MaxFlySpeed = 130.f; Move->bOrientRotationToMovement = true; HouseGo = 5; HouseGoAt = Now;
	}
	else if (HouseGo == 5 && (Toward(HousePath[HousePath.Num() - 2]) < 9.f || T > 2.5f)) { Boss->ConsumeMovementInputVector(); HouseFrom = HousePath[HousePath.Num() - 2]; HouseRise(); }
}
/** Taste E: sich setzen, etwas trinken, ansehen oder anhoeren. Bringt nichts ausser einem Satz. */
bool ACallowayMode::HouseAct()
{
	if (bHouseSeat) { if (HouseGo == 3) { HouseGo = 4; HouseGoAt = GetWorld()->GetTimeSeconds(); Boss->Stage(false); } return true; }
	int32 Which = -1; const int32 I = HouseThing(Which); if (I < 0) return false;
	if (const Oh::FTun& Door = City->Homes->House(I).Tun[Which]; Oh::EigeneTuer(Door)) { VisitHouse(true, static_cast<Oh::EArt>(Door.Art) == Oh::EArt::Buero ? ECallowayHouse::Buero : ECallowayHouse::Hoch); return true; }
	const Oh::FHaus& H = City->Homes->House(I); const Oh::FTun& T = H.Tun[Which]; const FTransform& At = City->Homes->Frame(I); const float Yaw = At.GetRotation().Rotator().Yaw + T.Blick; Boss->GetCharacterMovement()->StopMovementImmediately();
	if (T.bSitzt)
	{
		// Er geht zu Fuss vor den Sitz, dreht sich um und laesst sich nieder. Findet sich kein Weg, gibt es einen Schnitt statt eines Sprungs durchs Sofa.
		const FVector In = At.InverseTransformPosition(Boss->GetActorLocation()), Look = FRotator(0, T.Blick, 0).Vector(); const float Floor = static_cast<float>(Boss->GetActorLocation().Z);
		bHouseSeat = true; HouseFrom = Boss->GetActorLocation(); HouseYaw = Yaw; HouseBack = At.TransformPosition(FVector(T.X, T.Y, 92.f + T.H - 47.f) + Look * Oh::kImSitz); HouseFoot = At.TransformPosition(FVector(T.X, T.Y, 0) + Look * Oh::kVorSitz); HouseFoot.Z = Floor;
		HousePath.Reset(); for (const calloway::laden::FOrt& P : Oh::ZumSitz(H, T, {static_cast<float>(In.X), static_cast<float>(In.Y)})) { FVector W = At.TransformPosition(FVector(P.X, P.Y, 0)); W.Z = Floor; HousePath.Add(W); }
		UCharacterMovementComponent* Move = Boss->GetCharacterMovement(); HouseStep = 0; HouseGoAt = GetWorld()->GetTimeSeconds();
		if (HousePath.Num() < 2) { FadeAlpha = 1.f; bFadeOut = false; Move->DisableMovement(); Boss->SetActorLocationAndRotation(HouseFoot, FRotator(0, Yaw, 0)); HouseGo = 3; Boss->Stage(true); Boss->Act("setzen"); }
		else { Boss->SetActorEnableCollision(false); Move->SetMovementMode(MOVE_Flying); Move->MaxFlySpeed = 170.f; Move->bOrientRotationToMovement = true; HouseGo = 1; }
	}
	else { Boss->SetActorRotation(FRotator(0, Yaw, 0)); Boss->Greet(Boss->GetActorLocation() + FRotator(0, Yaw, 0).Vector() * 200., 2.4f, false); }
	if (static_cast<Oh::EArt>(T.Art) == Oh::EArt::Trinken) Blip(TEXT("Tippen"));
	if (*T.Sagt) Say(FString(UTF8_TO_TCHAR(T.Sagt)), 4.5f);
	if (ShopNow >= 0 && City->OwnHouse(ShopNow) == &City->Homes->House(I)) PlanDone(ShopNow);
	return true;
}
bool ACallowayMode::HomeDoor(bool bBed, FTransform& Out) const
{
	if (!City || !City->Homes) return false;
	const Oh::EArt Want = bBed ? Oh::EArt::Schlafzimmer : Oh::EArt::Buero;
	for (int32 I = 0; I < City->Homes->Count(); ++I) for (int32 K = 0; K < City->Homes->House(I).Tun.N; ++K) if (const Oh::FTun& T = City->Homes->House(I).Tun[K]; static_cast<Oh::EArt>(T.Art) == Want)
	{
		const FTransform& At = City->Homes->Frame(I); Out = FTransform(FRotator(0, At.GetRotation().Rotator().Yaw + T.Blick + 180.f, 0), At.TransformPosition(FVector(T.X, T.Y, 94.f + T.H - 47.f))); return true;
	}
	return false;
}
void ACallowayMode::HouseRise()
{
	if (!bHouseSeat) return;
	bHouseSeat = false; HouseGo = 0; Boss->Stage(false); Boss->CutScene(); Boss->SetActorLocation(HouseFrom); Boss->SetActorEnableCollision(true); Boss->GetCharacterMovement()->bOrientRotationToMovement = true; Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void ACallowayMode::UpdateHouse(float DeltaSeconds)
{
	if (!City || !City->Homes || !Boss) return;
	if (bHouseSeat && (Boss->bDown || InCombat() || bDriving || bInRoom || Ui == ECallowayUi::Menu)) HouseRise();
	if (bHouseSeat && HouseGo == 3 && Boss->Seated() > .6f && !Boss->GetPendingMovementInputVector().IsNearlyZero()) HouseAct(); // wer loslaeuft, steht auf
	if (bHouseSeat) HouseMove(DeltaSeconds);
	if (bInRoom) return; // im Filmzimmer steht die Stadt still
	TArray<ACallowayFighter*> People; if (!bDriving) People.Add(Boss); for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Officers, &Guards, &Enemies, &Suspects}) for (ACallowayFighter* X : *List) if (X && !X->IsRiding() && !X->bDown) People.Add(X);
	if (Rider && !Rider->IsRiding()) People.Add(Rider);
	if (Subject) People.Add(Subject);
	const bool bPast = Game().InPast(), bIn = InHouse(); City->Homes->Step(DeltaSeconds, View()->GetActorLocation(), People, !bIn && (bPast || (Game().Wanted() >= 2 && !MaraTalks())), !bPast, InCombat() || GetWorld()->GetTimeSeconds() < PanicUntil);
	bHouseIn = bIn;
}

// ---------------------------------------------------------------- Dasselbe Haus noch einmal, als Kulisse fuer eine Filmszene
AActor* ACallowayMode::RaiseHome(const Oh::FHaus& House, const FTransform& At, TArray<TObjectPtr<UPointLightComponent>>& Lamps)
{
	AStaticMeshActor* Host = ACallowayHaeuser::Has(&House) && House.bBegehbar ? GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), At.GetLocation(), FRotator::ZeroRotator) : nullptr; if (!Host) return nullptr;
	Host->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); const FString Id = UTF8_TO_TCHAR(House.Id);
	const auto Put = [Host, &At](UStaticMesh* What, const FTransform& Where)
	{
		if (!What) return;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Host); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Host->GetRootComponent()); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); C->RegisterComponent(); C->SetWorldTransform(Where * At);
	};
	Put(UCallowayInstance::Model(TEXT("SM_Haus_") + Id), FTransform(FRotator::ZeroRotator, FVector::ZeroVector)); Put(UCallowayInstance::Model(TEXT("SM_Innen_") + Id), FTransform(FRotator::ZeroRotator, FVector::ZeroVector));
	for (const Oh::FTuer& T : House.Tueren) Put(UCallowayInstance::Model(TEXT("SM_Tuer_") + Id), FTransform(FRotator(0, T.Dreh, 0), FVector(T.X, T.Y, 0)));
	for (const Oh::FMoebel& M : House.Moebel) if (!M.bAussen) Put(UCallowayInstance::Model(UTF8_TO_TCHAR(Oh::Modell(M.Modell))), FTransform(FRotator(0, M.Dreh, 0), FVector(M.X, M.Y, M.Z), FVector(M.Gross)));
	int32 Lit = 0; for (const Oh::FLampe& L0 : House.Lampen) if (!L0.bAussen && Lit < 14)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Host); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Host->GetRootComponent()); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 30.f * L0.Kraft; L->LightColor = LampTone(L0.Farbe).ToFColor(true); L->AttenuationRadius = L0.Weit;
		L->SourceRadius = 14.f; L->CastShadows = false; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(At.TransformPosition(FVector(L0.X, L0.Y, L0.Z))); Lamps.Add(L); ++Lit;
	}
	return Host;
}
