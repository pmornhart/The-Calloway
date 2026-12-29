// Filmszenen: spielt die Bilder aus Core/CallowayFilm.h (Story/filme.txt) mit den Figuren, Zimmern und Wagen des Spiels. Dazu selbst jemanden anrufen, Besuch bekommen und Saetze, die nebenbei laufen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayHaeuser.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float ReelHigh = 60000.f, ReelGround = 22.f; // Filmzimmer hoch ueber allem anderen. Draussen zaehlt die Hoehe ab dem Rasen.
	/** Gedreht wird in einer Kulisse hoch ueber der Stadt. Der Friedhof hat beides: eine Kulisse mit echter Grube und einen Ort, an dem es danach weitergeht. */
	bool OnStage(const calloway::film::FFilm& F) { return !F.Raum.empty(); }
	bool HasSky(const std::string& Raum) { return Raum == "Kai" || Raum == "Deck" || Raum == "Friedhof"; }
	constexpr float CarHalf = 75.f;                       // Rumpfmitte eines Wagens ueber der Strasse, wie in CallowayCar.cpp
}

// ---------------------------------------------------------------- Raum
/** Punkt der Szene in der Welt, dazu die Drehung. */
FVector ACallowayMode::ReelPoint(const calloway::film::FPunkt& P) const
{
	const FVector In(P.X * 100.f, P.Y * 100.f, P.Z * 100.f); if (OnStage(*Reel)) return ReelAt + In;
	const FVector Flat = ACallowayCity::ToWorld(ReelAt + FVector(In.X, In.Y, 0)); return FVector(Flat.X, Flat.Y, ReelGround + In.Z);
}
float ACallowayMode::ReelYaw(const calloway::film::FPunkt& /*P*/, float Grad) const { return OnStage(*Reel) ? Grad : Grad + ACallowayCity::Twist(ReelAt); /* das Grundstueck liegt starr an seiner Strasse */ }
int32 ACallowayMode::ReelIndex(const std::string& Short) const
{
	int32 I = 0; for (const calloway::film::FRolle& R : Reel->Rollen) { if (R.Kurz == Short) return I; ++I; }
	for (const calloway::film::FDing& D : Reel->Dinge) { if (D.Kurz == Short) return I; ++I; }
	for (const calloway::film::FLicht& L : Reel->Lichter) { if (!L.Kurz.empty() && L.Kurz == Short) return I; ++I; }
	return -1;
}
/** Setzt Figur, Ding oder Licht dorthin, wo es laut ReelPoses steht. */
void ACallowayMode::ReelPlace(int32 I, float DeltaSeconds)
{
	FCallowayPose& P = ReelPoses[I]; const FVector At = ReelPoint(P.Ort); const float Yaw = ReelYaw(P.Ort, P.Grad); const int32 Many = ReelCast.Num(), Things = ReelThings.Num();
	if (I < Many)
	{
		ACallowayFighter* F = ReelCast[I]; if (!F) return;
		const FRotator Turn(0, Yaw, 0); const FVector Foot = At + FVector(0, 0, 92) - Turn.Vector() * P.Back; UCharacterMovementComponent* Move = F->GetCharacterMovement();
		// Das Bewegungsskelett laeuft nur, wenn die Figur Tempo und Schwung hat. Beides kommt aus dem Weg, den sie in diesem Bild macht.
		const FVector Way = DeltaSeconds > 0.f && P.bWalks ? (Foot - P.Last) / DeltaSeconds : FVector::ZeroVector; const double Pace = Way.Size2D(); P.Last = Foot;
		F->SetActorLocationAndRotation(Foot, Turn); if (Pace > 8. && Pace < 700.) { Move->MaxFlySpeed = static_cast<float>(Pace); Move->Velocity = FVector(Way.X, Way.Y, 0); F->AddMovementInput(Way.GetSafeNormal2D()); } else Move->Velocity = FVector::ZeroVector;
	}
	else if (I < Many + Things) { if (AActor* A = ReelThings[I - Many]) { const FRotator Turn(P.Kipp, Yaw, 0); const FVector Down(0, 0, OnStage(*Reel) ? 0.f : ReelGround); /* Dinge zaehlen ab der Strasse, alles andere ab dem Rasen */ A->SetActorLocationAndRotation(At - Down + (Cast<ACallowayCar>(A) ? Turn.RotateVector(FVector(0, 0, CarHalf)) : FVector::ZeroVector), Turn); } }
	else if (UPointLightComponent* L = ReelLamps[I - Many - Things]) L->SetWorldLocation(At);
}

// ---------------------------------------------------------------- Aufbau und Abbau
/** Muss die Geschichte erst schwarz werden, bevor der Film anfaengt? Dann true. */
bool ACallowayMode::ReelWaits()
{
	if (Reel || bPhotos || Game().Step().Kind != calloway::EStep::Film) return false;
	if (Boss->bDown || bFadeOut) return true;
	if (FadeAlpha >= 1.f) return false;
	FadeRide = FadeReel; bFadeOut = true; return true;
}
void ACallowayMode::StartReel()
{
	namespace Fi = calloway::film; calloway::FGame& G = Game(); if (bPhotos) return;
	const Fi::FFilm* F = Fi::Film(G.Step().Who); const bool bRoom0 = F && OnStage(*F), bEmpty = F && F->Raum == "Leer"; const calloway::orte::FHaus* Home = F && bRoom0 ? calloway::orte::Finde(Fi::Haus(*F)) : nullptr; UStaticMesh* Walls = bRoom0 && !bEmpty && !Home ? UCallowayInstance::Model(*(FString(TEXT("SM_Raum_")) + UStr(F->Raum))) : nullptr;
	if (!F || (bRoom0 && !bEmpty && !Walls && !(Home && Home->bBegehbar && ACallowayHaeuser::Has(Home))) || !Boss->HasFigure()) { G.OnFilm(); ReelCard(); LastKey.Reset(); return; } // ohne Modelle geht die Geschichte einfach weiter
	bReelView = City->Views(); Reel = F; ReelPic = -1; ReelHours = Hours; ReelSky = FixedSky; ReelFrom = GetWorld()->GetTimeSeconds(); bCall = bLoose = bChoosing = false; Lines.clear(); bFadeOut = false; FadeAlpha = 1.f;
	if (bDriving) Car->Drive(0, 0, true); else Boss->GetCharacterMovement()->StopMovementImmediately();
	Boss->Act("wacht"); // im Film schlaeft sein Darsteller, danach ist er selbst wieder wach
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; } if (VoicePlayer) { VoicePlayer->Stop(); VoicePlayer = nullptr; }
	SetUi(ECallowayUi::Talk);
	if (bRoom0) { ReelAt = FVector(Boss->GetActorLocation().X, Boss->GetActorLocation().Y, ReelHigh); City->Indoors(!HasSky(F->Raum) && F->Raum != "haus:penthouse"); } // am Kai und an Deck bleibt der Himmel, ganz oben sieht man ihn durch die Scheiben
	else
	{
		const calloway::FLocation& L = calloway::Locations()[static_cast<size_t>(F->Ort)]; ReelAt = ACallowayCity::ToPlan(ACallowayCity::CellCenter(L.CellX, L.CellY)); ReelAt.Z = 0; City->Indoors(false);
		ReelHide(true); // der echte Lucian und seine Leute stehen vielleicht gerade genau dort
	}
	if (F->Uhr >= 0 || F->Wetter >= 0) Force(F->Uhr >= 0 ? FMath::FloorToDouble(Hours / 24.0) * 24.0 + F->Uhr / 60.0 : Hours, F->Wetter >= 0 ? static_cast<calloway::EWetter>(F->Wetter) : ReelSky >= 0 ? static_cast<calloway::EWetter>(ReelSky) : calloway::Wetter(Hours));
	const auto Thing = [this](UStaticMesh* What, float Big) -> AActor*
	{
		AStaticMeshActor* A = What ? GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), ReelAt, FRotator::ZeroRotator) : nullptr; if (!A) return nullptr;
		UStaticMeshComponent* C = A->GetStaticMeshComponent(); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); if (What->GetName().StartsWith(TEXT("SM_Fahrt")) || What->GetName() == TEXT("SM_Bahnhofsnacht") || What->GetName() == TEXT("SM_Nachthimmel")) C->SetCastShadow(false); A->SetActorScale3D(FVector(Big)); return A;
	};
	ReelPoses.Reset(); ReelLook.Reset(); ReelHears.Reset(); ReelTalker = -1; if (Walls) ReelWalls = Thing(Walls, 1.f); ReelBeyond = F->Raum == "Bahnsteig" ? Thing(UCallowayInstance::Model(TEXT("SM_Bahnhofsnacht")), 1.f) : nullptr; // Gleisfeld, Stadt und Himmel rund um die Buehne
	for (const Fi::FRolle& R : F->Rollen)
	{
		const FString Name = UStr(R.Name); const bool bLucian = Name == TEXT("Lucian"); ACallowayFighter* X = SpawnLike(R.Look.empty() ? Name : UStr(R.Look), ReelAt); X->DisplayName = Name; X->SetActorEnableCollision(false);
		UCharacterMovementComponent* Move = X->GetCharacterMovement(); Move->SetMovementMode(MOVE_Flying); Move->bOrientRotationToMovement = false; // im Film gibt es keinen Boden unter den Fuessen, die Hoehe kommt aus der Szene
		if (bLucian) { WearOutfit(*X); X->Shave(R.Jung); } if (Name == TEXT("Der Archivar")) X->WearHat(4, FLinearColor(.42f, .36f, .27f)); else X->Headwear(R.Hut); X->Stage(true); X->bBrolly = R.Haltung == 3; X->Mourn(R.Trauer); if (R.Haltung == 1) X->TakeSeat(true); else if (R.Haltung == 2) X->Perch(); if (R.Rund) X->AtTable(calloway::szene::kRundtisch);
		ReelCast.Add(X); ReelLook.Add(-1); ReelHears.Add(-1); FCallowayPose P; P.Ort = R.Ort; P.Grad = P.Turn = R.Grad; P.Back = R.Haltung == 2 ? -22.f : 0.f; ReelPoses.Add(P); // wer hockt, sitzt genau auf dem angegebenen Punkt
	}
	for (const Fi::FDing& D : F->Dinge)
	{
		AActor* A = nullptr;
		if (D.Modell == "SM_Limousine") { if (ACallowayCar* C = ACallowayCar::Make(GetWorld())) { C->Paint(FLinearColor(.006f, .007f, .010f), false, 0); C->SetActorTickEnabled(false); C->SetActorEnableCollision(false); A = C; } }
		else A = Thing(UCallowayInstance::Model(*UStr(D.Modell)), D.Gross);
		ReelThings.Add(A); FCallowayPose P; P.Ort = D.Ort; P.Grad = P.Turn = D.Grad; ReelPoses.Add(P);
	}
	int32 Shades = 0;
	for (const Fi::FLicht& L : F->Lichter)
	{
		UPointLightComponent* C = NewObject<UPointLightComponent>(Film); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Film->GetCameraComponent()); C->SetUsingAbsoluteLocation(true); C->IntensityUnits = ELightUnits::Candelas; C->Intensity = L.Candela;
		C->LightColor = FColor(static_cast<uint8>(L.Farbe >> 16 & 255), static_cast<uint8>(L.Farbe >> 8 & 255), static_cast<uint8>(L.Farbe & 255)); C->AttenuationRadius = L.Radius * 100.f; C->SourceRadius = L.Kurz.empty() ? 10.f : 4.f; C->SoftSourceRadius = 30.f; C->SpecularScale = L.Kurz.empty() ? .45f : .08f; C->CastShadows = Shades++ < 3 || !L.Kurz.empty(); C->VolumetricScatteringIntensity = 0.f; C->RegisterComponent();
		ReelLamps.Add(C); FCallowayPose P; P.Ort = L.Ort; ReelPoses.Add(P);
	}
	if (Home) ReelWalls = RaiseHome(*Home, FTransform(FRotator::ZeroRotator, ReelAt), ReelLamps); // seine Lampen haengen hinter denen des Films, deshalb erst jetzt
	if (Home && ReelWalls && F->Raum != "haus:penthouse") City->Indoors(true, City->Backdrop(*Home, FTransform(FRotator::ZeroRotator, ReelAt), *ReelWalls)); // vor den Scheiben die eigene Strasse, ganz oben die echte Stadt
	for (int32 I = 0; I < ReelPoses.Num(); ++I) ReelPlace(I, 0.f);
	NextPicture();
}
/** Blendet alle aus, die zum laufenden Spiel gehoeren, solange draussen gedreht wird. */
void ACallowayMode::ReelHide(bool bHide)
{
	TArray<ACallowayFighter*> All; All.Add(Boss); All.Add(Partner); All.Add(Rider); for (ACallowayFighter* X : Guards) All.Add(X); if (Beam && bHide) Beam->SetActorHiddenInGame(true);
	for (ACallowayFighter* X : All) if (X && !X->IsRiding()) X->SetActorHiddenInGame(bHide);
}
/** Lucian und seine Leute stehen nach dem Film dort, wo sie zuletzt zu sehen waren. Der Wagen bleibt, wo er geparkt ist. */
void ACallowayMode::StayThere(const TArray<FReelSpot>& Spots)
{
	const FReelSpot* Me = nullptr; for (const FReelSpot& X : Spots) if (!Me && X.Name == TEXT("Lucian")) Me = &X;
	if (!Me || Boss->bDown) return;
	OutOfCar(); const auto Stands = [this](ACallowayFighter& Who, const FVector& At, float Yaw)
	{	// steht dort schon etwas, dann einen halben Schritt daneben
		Who.GetCharacterMovement()->StopMovementImmediately(); if (Who.TeleportTo(ACallowayCity::Stand(GetWorld(), At), FRotator(0, Yaw, 0))) return true;
		for (int32 I = 0; I < 16; ++I) if (Who.TeleportTo(ACallowayCity::Stand(GetWorld(), At + FRotator(0, 45.f * I, 0).Vector() * (60.f + 50.f * (I / 8))), FRotator(0, Yaw, 0))) return true;
		return false;
	};
	if (!Stands(*Boss, Me->At, Me->Yaw)) return;
	PlaceTeam(Boss->GetActorLocation(), Me->Yaw); LastGood.Reset(); const FVector Side = FRotator(0, Me->Yaw + 90.f, 0).Vector();
	if (Rider)
	{
		const FReelSpot* His = nullptr; for (const FReelSpot& X : Spots) if (X.Name == Rider->DisplayName) His = &X;
		if (Rider->IsRiding()) Rider->Ride(nullptr); Rider->SetActorHiddenInGame(false); if (His) Stands(*Rider, His->At, His->Yaw); else Stands(*Rider, Me->At + Side * 130.f, Me->Yaw);
	}
	if (Car && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) > 9000.) CallCar();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-7, Me->Yaw, 0));
}
void ACallowayMode::EndReel(bool bDone)
{
	namespace Fi = calloway::film;
	if (!Reel) return;
	const Fi::FFilm& Was = *Reel; const bool bOutside = Was.Ort >= 0;
	// Wo jeder zuletzt stand. Nach einer Szene draussen geht es genau dort weiter.
	FVector Block = FVector::ZeroVector; if (bOutside) { const calloway::FLocation& Where = calloway::Locations()[static_cast<size_t>(Was.Ort)]; Block = ACallowayCity::ToPlan(ACallowayCity::CellCenter(Where.CellX, Where.CellY)); }
	const auto Real = [&Block](const Fi::FPunkt& P) { const FVector Flat = ACallowayCity::ToWorld(FVector(Block.X + P.X * 100.f, Block.Y + P.Y * 100.f, 0)); return FVector(Flat.X, Flat.Y, ReelGround + P.Z * 100.f); };
	TArray<FReelSpot> Spots; if (bOutside && bDone) for (int32 I = 0; I < static_cast<int32>(Was.Rollen.size()); ++I) { Fi::FPunkt P; float Grad = 0.f; if (Fi::Zuletzt(Was, I, P, Grad)) Spots.Add({UStr(Was.Rollen[static_cast<size_t>(I)].Name), Real(P), Grad + ACallowayCity::Twist(Block)}); }
	Reel = nullptr; Lines.clear(); if (VoicePlayer) { VoicePlayer->Stop(); VoicePlayer = nullptr; }
	for (ACallowayFighter* X : ReelCast) if (X) X->Destroy();
	for (AActor* A : ReelThings) if (A) A->Destroy();
	for (UPointLightComponent* L : ReelLamps) if (L) L->DestroyComponent();
	for (UAudioComponent* A : ReelSounds) if (IsValid(A)) A->FadeOut(.8f, 0.f);
	if (ReelWalls) ReelWalls->Destroy(); ReelWalls = nullptr; if (ReelBeyond) ReelBeyond->Destroy(); ReelBeyond = nullptr; ReelCast.Reset(); ReelThings.Reset(); ReelLamps.Reset(); ReelSounds.Reset(); ReelPoses.Reset(); ReelWays.Reset(); ReelTalk.clear();
	if (bOutside) ReelHide(false); City->Indoors(bInRoom, bReelView); Hours = ReelHours; FixedSky = ReelSky; UpdateWorld(0.f, true); FilmLight(false); KeyLight->SetIntensity(9.f); RimLight->SetIntensity(11.f); Meter(nullptr); RimLight->SetLightColor(FLinearColor(.36f, .56f, 1.f));
	FadeAlpha = 1.f; bFadeOut = false; SetUi(ECallowayUi::Play); if (!bDone) return;
	for (ACallowayFighter* X : {Partner.Get(), Rider.Get()}) if (X && X->Carried() == calloway::vorgang::EDing::Paket) X->Carry(calloway::vorgang::EDing::Nichts); // die Schachtel ist ausgepackt
	StayThere(Spots);
	Game().OnFilm(); ReelCard(); LastKey.Reset(); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(View());
}
/** Titel der Mission nach dem Vorspann, sofern nicht gleich der naechste Film kommt. */
void ACallowayMode::ReelCard()
{
	const calloway::FGame& G = Game(); if (!bCardLater || G.Step().Kind == calloway::EStep::Film) return;
	bCardLater = false; ShowCard(UStr(G.Mission().Title), UStr(G.Mission().Brief));
}

// ---------------------------------------------------------------- Ablauf
void ACallowayMode::NextPicture()
{
	namespace Fi = calloway::film; if (!Reel) return;
	// Uebersprungen oder fertig: Alle sind dort, wo sie am Ende des Bildes hingehoeren
	const Fi::FBild* Then = ReelPic + 1 < static_cast<int32>(Reel->Bilder.size()) ? &Reel->Bilder[static_cast<size_t>(ReelPic) + 1] : nullptr; TArray<FCallowayWay> Kept;
	for (const FCallowayWay& W : ReelWays)
	{
		FCallowayPose& P = ReelPoses[W.Who];
		// Wer hinausgeht, geht nach dem Schnitt einfach weiter, bis er dort ist
		if (W.Art & 4 && W.bRuns && ReelSec < W.Begin + W.Long) { bool bNew = false; if (Then) for (const Fi::FWeg& N : Then->Wege) bNew |= ReelIndex(N.Wer) == W.Who; if (Then && !bNew) { FCallowayWay X = W; X.Begin -= ReelSec; Kept.Add(X); } continue; }
		P.Ort = W.To.Ort; P.Turn = W.To.Grad; if (W.bSnap || W.Who >= ReelCast.Num()) P.Grad = W.To.Grad; P.Kipp = W.To.Kipp; P.bWalks = false; ReelPlace(W.Who, 0.f);
	}
	if (VoicePlayer) { VoicePlayer->Stop(); VoicePlayer = nullptr; } for (ACallowayFighter* X : ReelCast) if (X) X->Hush();
	ReelWays = MoveTemp(Kept); Lines.clear(); ReelTalk.clear(); if (++ReelPic >= static_cast<int32>(Reel->Bilder.size())) { EndReel(true); return; }
	const Fi::FBild& B = Reel->Bilder[static_cast<size_t>(ReelPic)]; ReelSec = 0.f; ReelDone = 0; ReelLine = -1;
	for (const Fi::FWeg& W : B.Wege) { FCallowayWay X; X.Who = ReelIndex(W.Wer); if (X.Who < 0) continue; X.From = X.To = ReelPoses[X.Who]; X.To.Ort = W.Ziel; X.To.Grad = W.Grad; X.To.Kipp = W.Kipp; X.Begin = W.Ab; X.Long = FMath::Max(.01f, W.Dauer); X.bSnap = W.Dauer < .06f; X.Art = W.Art; ReelWays.Add(X); }
	std::vector<calloway::FLine> Own(Reel->Zeilen.begin() + B.Satz, Reel->Zeilen.begin() + B.Satz + B.Saetze); float At = B.SatzAb;
	for (const calloway::FLine& L : Game().VisibleLines(Own))
	{
		USoundBase* V = UCallowayInstance::Voice(L.Voice); FCallowaySay X; X.Line = L; X.At = At; X.Long = V ? V->GetDuration() + .15f : 1.4f + .055f * UStr(L.Text).Len(); At += X.Long + .55f; ReelTalk.push_back(X);
	}
	if (ReelPic + 1 < static_cast<int32>(Reel->Bilder.size())) { const Fi::FBild& Next = Reel->Bilder[static_cast<size_t>(ReelPic) + 1]; for (int32 I = 0; I < Next.Saetze; ++I) UCallowayInstance::Fetch(Reel->Zeilen[static_cast<size_t>(Next.Satz + I)].Voice); }
	ReelLong = FMath::Max(B.Dauer, ReelTalk.empty() ? 0.f : At + .35f); TickReel(0.f);
}
void ACallowayMode::TickReel(float DeltaSeconds)
{
	namespace Fi = calloway::film; if (!Reel) return;
	const Fi::FBild& B = Reel->Bilder[static_cast<size_t>(ReelPic)]; const float Now = GetWorld()->GetTimeSeconds();
	const bool bLoads = ReelPic == 0 && Now - ReelFrom < Patience() && (Now - ReelFrom < Fi::kVorlauf || !Prepared(false) || (!OnStage(*Reel) && !City->IsBuilt())); // schwarz, bis alle ruhig dastehen und draussen die Strasse da ist
	if (bLoads) DeltaSeconds = 0.f; else bOpened = true; ReelSec += DeltaSeconds;
	for (size_t I = 0; I < B.Tun.size() && I < 64; ++I)
	{
		const Fi::FTun& T = B.Tun[I]; if (T.Ab > ReelSec || ReelDone & 1ull << I) continue;
		ReelDone |= 1ull << I;
		if (T.Wer.empty()) { const bool bBed = T.Was.rfind("Amb_", 0) == 0 || T.Was.rfind("Radio_", 0) == 0; TObjectPtr<UAudioComponent> S; Loop(S, *UStr(T.Was), bBed ? .55f : .85f); if (S) { ReelSounds.Add(S); if (T.Was == "Klingeln") ReelBell = S; } continue; }
		const int32 Who = ReelIndex(T.Wer); ACallowayFighter* X = ReelCast.IsValidIndex(Who) ? ReelCast[Who].Get() : nullptr; if (!X) continue;
		if (T.Was.rfind("blick", 0) == 0) { ReelLook[Who] = T.Was.size() > 6 ? ReelIndex(T.Was.substr(6)) : -1; continue; }
		if (T.Was == "handy" || T.Was == "ohr") X->Phone = T.Was == "ohr" ? ECallowayPhone::Ear : ECallowayPhone::Look; else
		{	// Ein Hut wechselt den Besitzer: beim einen verschwindet er im selben Augenblick, in dem er beim anderen genau dort liegt
			if (T.Was == "hut_nimmt" || T.Was == "hut_schachtel") X->Headwear(true);
			if (T.Was == "hut_schachtel") X->Settle(); // der Schnitt springt vom Deckel zum Hut
			X->Act(T.Was); if (T.Was == "hut_weg") X->Headwear(false);
		}
	}
	// Wege. Wer geht, schaut dorthin, wohin er geht, und dreht sich erst am Ende.
	for (FCallowayWay& W : ReelWays)
	{
		if (ReelSec < W.Begin) continue;
		FCallowayPose& P = ReelPoses[W.Who]; const bool bCast = W.Who < ReelCast.Num();
		if (!W.bRuns)
		{	// Wer erst kehrtmachen muss, dreht sich, bevor er losgeht. Sonst gleitet er rueckwaerts.
			W.bRuns = true; W.From = P; const float WX = W.To.Ort.X - P.Ort.X, WY = W.To.Ort.Y - P.Ort.Y, Way0 = FMath::RadiansToDegrees(FMath::Atan2(WY, WX));
			if (bCast && !W.bSnap && WX * WX + WY * WY > .1f) { if (W.Art & 9) P.Grad = P.Turn = Way0; else W.Wait = FMath::Min(W.Long * .25f, FMath::Max(0.f, FMath::Abs(FMath::FindDeltaAngleDegrees(P.Grad, Way0)) - 40.f) / 260.f); }
			if (bCast && W.bSnap) ReelCast[W.Who]->Settle();
		}
		const float T = (ReelSec - W.Begin) / W.Long, E = W.bSnap ? 1.f : (bCast || W.Art) && !(W.Art & 8) ? Fi::Gang(ReelSec - W.Begin - W.Wait, W.Long - W.Wait, W.Art) : Fi::Weich(T); P.Ort = Fi::Misch(W.From.Ort, W.To.Ort, E); P.Kipp = FMath::Lerp(W.From.Kipp, W.To.Kipp, E);
		const float DX = W.To.Ort.X - W.From.Ort.X, DY = W.To.Ort.Y - W.From.Ort.Y; const bool bFar = DX * DX + DY * DY > .1f; P.bWalks = bCast && bFar && !W.bSnap && T < 1.f;
		if (W.bSnap) P.Grad = P.Turn = W.To.Grad;
		else if (!bCast) P.Grad = P.Turn = W.From.Grad + FMath::FindDeltaAngleDegrees(W.From.Grad, W.To.Grad) * E;
		else { P.Turn = bFar && (W.Art & 2 || (W.Long * (1.f - T) > .55f)) ? FMath::RadiansToDegrees(FMath::Atan2(DY, DX)) : W.To.Grad; P.Pace = bFar ? 260.f : FMath::Max(30.f, 1.4f * FMath::Abs(FMath::FindDeltaAngleDegrees(W.From.Grad, W.To.Grad)) / W.Long); }
	}
	for (int32 I = 0; I < ReelThings.Num(); ++I) if (const Fi::FDing& D = Reel->Dinge[static_cast<size_t>(I)]; D.Modell == "SM_Fahrt") ReelPoses[ReelCast.Num() + I].Ort.X = D.Ort.X - FMath::Fmod((Now - ReelFrom) * 24.f, 800.f); // Landschaft vor dem Zugfenster, nach 800 m von vorn
	for (int32 I = 0; I < ReelPoses.Num(); ++I) { FCallowayPose& P = ReelPoses[I]; if (I < ReelCast.Num()) P.Grad += FMath::Clamp(FMath::FindDeltaAngleDegrees(P.Grad, P.Turn), -P.Pace * DeltaSeconds, P.Pace * DeltaSeconds); ReelPlace(I, DeltaSeconds); }
	// Blicke: Regie zuerst. Sonst wenden sich die Zuhoerer dem zu, der spricht, jeder in seinem eigenen Moment, und einer nickt vielleicht.
	for (int32 I = 0; I < ReelCast.Num(); ++I)
	{
		ACallowayFighter* X = ReelCast[I]; if (!X) continue; int32 At = ReelLook[I];
		if (At < 0 && ReelTalker >= 0 && ReelTalker != I && !ReelPoses[I].bWalks) { const float Late = .35f + .37f * static_cast<float>((I * 5 + ReelLine * 3) % 4), Since = Now - ReelTalkAt; if (Since > Late && Now < ReelTalkEnd + 1.2f + Late && FVector::Dist2D(ReelCast[ReelTalker]->GetActorLocation(), X->GetActorLocation()) < 750.) At = ReelTalker; if (At >= 0 && ReelHears[I] != ReelLine && Since > 1.6f + Late) { ReelHears[I] = ReelLine; if ((I * 3 + ReelLine * 2 + ReelPic) % 5 == 0) X->Act("nickt"); } }
		if (At < 0 || At == I) { X->LookTo(nullptr); continue; }
		const FVector To = At < ReelCast.Num() && ReelCast[At] ? ReelCast[At]->HeadPoint() : ReelPoint(ReelPoses[At].Ort); X->LookTo(&To);
	}
	// Saetze
	if (ReelLine >= 0 && ReelLine < static_cast<int32>(ReelTalk.size()) && ReelSec > ReelTalk[static_cast<size_t>(ReelLine)].At + ReelTalk[static_cast<size_t>(ReelLine)].Long) Lines.clear();
	if (ReelLine + 1 < static_cast<int32>(ReelTalk.size()) && ReelSec >= ReelTalk[static_cast<size_t>(ReelLine + 1)].At)
	{
		const FCallowaySay& X = ReelTalk[static_cast<size_t>(++ReelLine)]; Lines.assign(1, X.Line); LineIndex = 0; if (IsValid(ReelBell)) ReelBell->Stop(); ReelBell = nullptr; if (VoicePlayer) VoicePlayer->Stop(); VoicePlayer = nullptr;
		if (USoundBase* V = UCallowayInstance::Voice(X.Line.Voice)) VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel());
		const FString Name = UStr(X.Line.Who); ACallowayFighter* Who = nullptr; for (int32 I = 0; I < ReelCast.Num(); ++I) if (!Who && ReelCast[I] && ReelCast[I]->DisplayName == Name && ReelPoses[I].Ort.Z > -3.f) Who = ReelCast[I];
		ReelTalker = -1; for (int32 I = 0; I < ReelCast.Num(); ++I) { ReelHears[I] = -1; if (Who && ReelCast[I] == Who) ReelTalker = I; } ReelTalkAt = Now; ReelTalkEnd = Now + X.Long;
		if (Who) { Who->Talk(X.Line.Voice, X.Line.Text, X.Long); for (ACallowayFighter* O : ReelCast) if (O && O != Who) O->Listen(X.Long + 1.f); }
	}
	// Kamera, atmet ein wenig wie von Hand gefuehrt
	const Fi::FSicht V = Fi::Sicht(B, ReelSec, ReelLong); FVector On = ReelPoint(V.Auf); const float Calm = V.Winkel < 31.f ? .35f : .7f;
	const ACallowayFighter* Face = nullptr; double Best = 62.; if (V.Winkel <= 40.f) for (const ACallowayFighter* X : ReelCast) if (X) { const double D = FVector::Dist(X->HeadPoint(), On); if (D < Best) { Best = D; Face = X; } }
	// Isaak ist 2,14 m gross, andere 1,61 m: Nahe Bilder folgen dem Kopf, sonst fehlt er. Kleine Unterschiede bleiben, wie sie gedreht sind.
	const float Off = Face ? static_cast<float>(Face->HeadPoint().Z - On.Z) : 0.f, Lift = Off > 9.f ? Off - 9.f : Off < -9.f ? Off + 9.f : 0.f; ReelLift = ReelSec < .02f ? Lift : FMath::FInterpTo(ReelLift, Lift, DeltaSeconds, 1.6f); On.Z += ReelLift;
	const FVector Eye = ReelPoint(V.Auge) + FVector(0, 0, ReelLift * .8f) + FVector(FMath::Sin(Now * .71f) + .4f * FMath::Sin(Now * 1.9f), FMath::Sin(Now * .53f + 2.f), .7f * FMath::Sin(Now * .97f + 1.f) + .3f * FMath::Sin(Now * 2.3f)) * Calm;
	Film->SetActorLocationAndRotation(Eye, (On - Eye).Rotation()); Film->GetCameraComponent()->SetFieldOfView(V.Winkel); Focus(Eye, On, V.Winkel < 36.f ? 2.2f : V.Winkel < 44.f ? 4.f : 7.f); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(Film);
	// Nahe Bilder bekommen dasselbe weiche Licht aufs Gesicht wie die Gespraeche
	FilmLight(Face != nullptr);
	if (Face)
	{
		const FVector H = Face->HeadPoint() - FVector(0, 0, 14); const bool bDay = Heaven.Tag > .3f && (Reel->Ort >= 0 || HasSky(Reel->Raum));
		LightFace(*Face, H, Eye); KeyLight->SetIntensity(bDay ? 9.f : 3.2f); FillLight->SetIntensity(bDay ? 1.6f : .55f); RimLight->SetIntensity(bDay ? 11.f : 4.5f); RimLight->SetLightColor(Reel->Ort >= 0 || HasSky(Reel->Raum) ? FLinearColor(.40f, .58f, 1.f) : FLinearColor(1.f, .74f, .50f));
	}
	else if (V.Winkel <= 42.f && Reel->Ort < 0 && !HasSky(Reel->Raum) && FVector::Dist(Eye, On) < 260.)
	{	// Nahes Bild von einem Ding: weiches warmes Licht schraeg von hinten oben, dazu wenig Fuellung von vorn. Sonst saeuft der Tisch im Schwarz ab.
		const FVector To = (Eye - On).GetSafeNormal2D(), Across = FVector::CrossProduct(FVector::UpVector, To); FilmLight(true); KeyLight->SetWorldLocation(On - To * 70. + Across * 95. + FVector(0, 0, 125)); FillLight->SetWorldLocation(On + To * 130. - Across * 60. + FVector(0, 0, 90));
		KeyLight->SetIntensity(2.6f); FillLight->SetIntensity(.8f); RimLight->SetIntensity(0.f);
	}
	const ACallowayFighter* Main = Face; double Far = 700.; if (!Main) for (const ACallowayFighter* X : ReelCast) if (X) { const double D = FVector::Dist(X->HeadPoint(), On); if (D < Far) { Far = D; Main = X; } }
	const FVector Skin = Main ? Main->HeadPoint() : On; Meter(Main ? &Skin : nullptr);
	FadeAlpha = bLoads ? 1.f : 1.f - Fi::Helligkeit(B, ReelSec, ReelLong); if (ReelSec >= ReelLong) NextPicture();
}
/** Titelschrift auf schwarzem Bild: kommt weich und geht weich, darum erst nach einem Moment. */
FString ACallowayMode::ReelText(bool bTitle) const
{
	if (!Reel || ReelPic < 0) return FString();
	const calloway::film::FBild& B = Reel->Bilder[static_cast<size_t>(ReelPic)]; return ReelSec < .35f || ReelSec > ReelLong - .45f ? FString() : UStr(bTitle ? B.Schrift : B.Unterzeile);
}
/** E: naechstes Bild. bAll: den ganzen Film ueberspringen. */
void ACallowayMode::SkipReel(bool bAll)
{
	if (!Reel || GetWorld()->GetTimeSeconds() - ReelFrom < .7f) return;
	if (bAll) EndReel(true); else NextPicture();
}
FString ACallowayMode::ReelHint() const
{
	if (!Reel || bPause || GetWorld()->GetTimeSeconds() - ReelFrom > 6.f) return FString();
	return TEXT("[") + UCallowayInstance::Options().KeyName(ECallowayKey::Interact) + TEXT("] Weiter    [Enter] Überspringen");
}

// ---------------------------------------------------------------- Selbst anrufen
/** Lucian soll jemanden anrufen, statt angerufen zu werden. */
bool ACallowayMode::Dials() const { return (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) && !bTalksBeside && !Game().Offered() && Game().Step().Kind == calloway::EStep::Call && Game().Step().Gang == static_cast<int>(calloway::ECall::Waehlt); }
void ACallowayMode::Dial()
{
	if (!Dials() || Dialing()) return;
	if (Ui == ECallowayUi::Phone) SetUi(ECallowayUi::Play); Blip(TEXT("Tippen")); DialUntil = GetWorld()->GetTimeSeconds() + 3.4f; Loop(RingPlayer, TEXT("Freizeichen"), .5f);
}
bool ACallowayMode::Dialing() const { return DialUntil > 0.f; }
/** Der laufende Schritt laesst das Telefon klingeln: ein Anruf, oder ein Besuch, der gerade nicht zu ihm kommen kann. */
bool ACallowayMode::Rings() const
{
	const calloway::FStep& S = Game().Step(); if (S.Kind != calloway::EStep::Call || bTalksBeside) return false;
	return S.Gang == static_cast<int>(calloway::ECall::Klingelt) || (S.Gang == static_cast<int>(calloway::ECall::Kommt) && (bDriving || Sits()));
}

// ---------------------------------------------------------------- Besuch
/** Jemand kommt zu Fuss vorbei und redet mit Lucian. Sitzt er im Wagen, ruft der andere eben doch an. */
void ACallowayMode::UpdateVisit()
{
	const calloway::FGame& G = Game(); const float Now = GetWorld()->GetTimeSeconds();
	if (DialUntil > 0.f)
	{
		if (!Dials() || InCombat() || Boss->bDown) { DialUntil = 0.f; if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; } }
		else if (Now > DialUntil) { DialUntil = 0.f; BeginTalk(true); }
		return;
	}
	if (Dials() && FadeAlpha <= 0.f && !bFadeOut && !Boss->bDown && G.StepIndex > 0 && G.Mission().Steps[static_cast<size_t>(G.StepIndex) - 1].Kind == calloway::EStep::Film) { Dial(); return; } // eben noch im Film das Telefon gezogen: Er waehlt von selbst, niemand muss ihn noch einmal bitten
	if (G.Offered() || bTalksBeside || G.Step().Kind != calloway::EStep::Call || G.Step().Gang != static_cast<int>(calloway::ECall::Kommt) || (Ui != ECallowayUi::Play && Ui != ECallowayUi::Phone)) return;
	if (Rings()) { if (!RingPlayer) Loop(RingPlayer, TEXT("Klingeln"), .8f); return; }
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
	if (InCombat() || bFadeOut || Boss->bDown || ArrestStep > 0) return;
	const ACallowayFighter* Guest = Beside();
	if (!Guest)
	{
		// Von hinten auf dem naechsten Gehweg, ausser Sicht
		DropRider(true); const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const FVector B = Boss->GetActorLocation(), Back = PC ? -PC->GetControlRotation().Vector().GetSafeNormal2D() : -Boss->GetActorForwardVector();
		const FTransform T = ACallowayCity::Parking(B + Back * 2000.f); const FVector Dir = T.GetRotation().RotateVector(FVector(1, 0, 0)); FVector At = T.GetLocation() + FVector(-Dir.Y, Dir.X, 0) * 345.f; const double D = FVector::Dist2D(At, B); if (D < 900. || D > 5200.) At = B + Back * 1500.f;
		Rider = SpawnNamed(UStr(G.Step().Who), At); Rider->bWalks = true; Rider->WalkPace = 330.f; return;
	}
	if (Guest == Rider && !Guest->IsRiding() && FVector::Dist2D(Guest->GetActorLocation(), Boss->GetActorLocation()) > 420.0) return; // erst herkommen, dann reden
	StartBeside();
}
// ---------------------------------------------------------------- Saetze nebenbei
/** Hat dieser Schritt eigene Saetze, laufen sie, waehrend man spielt. Was vom letzten Schritt noch fehlt, wird erst zu Ende gesagt. */
void ACallowayMode::StartAside()
{
	const calloway::FStep& S = Game().Step(); const calloway::EStep K = S.Kind; bAside = false;
	if (Sneaks()) { bHushed = true; return; } // solange sie nichts ahnen, ruft auch keiner
	if (S.Lines.empty() || K == calloway::EStep::Talk || K == calloway::EStep::Call || K == calloway::EStep::Film || K == calloway::EStep::Ride) return;
	const std::vector<calloway::FLine> Own = Game().VisibleLines(S.Lines); if (Own.empty()) return;
	if (RideAt < static_cast<int32>(RideLines.size()) && RideNext >= 0.f) RideLines.insert(RideLines.end(), Own.begin(), Own.end());
	else { RideLines = Own; RideAt = 0; RideNext = FMath::Max(static_cast<float>(GetWorld()->GetTimeSeconds()) + 2.2f, ChatUntil + .8f); }
	bAside = true;
}
