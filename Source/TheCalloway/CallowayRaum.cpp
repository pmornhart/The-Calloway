// Zimmer zum Herumlaufen: hineingehen, sich umsehen, zu den Leuten gehen, sich setzen, die Treppe hoch, wieder hinaus. Moebel, Plaetze, Wege und Kamera rechnet Core/CallowayRaum.h.
#include "CallowayMode.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Engine/HitResult.h"
#include "CallowayHaeuser.h"
#include "Core/CallowayHausraum.h"

namespace Rm = calloway::hausraum; // echte Haeuser und gebaute Zimmer ueber dieselben Fragen
namespace
{
	constexpr float kEtage = 8000.f, kStehen = 92.f; // Schlafzimmer ein Stockwerk ueber dem Zimmer der Geschichte, Buero zwei, Mitte einer stehenden Figur ueber dem Boden
	bool SetztSich(ECallowayRoomAct What) { return What == ECallowayRoomAct::Setzen || What == ECallowayRoomAct::Bett; }
}

// ---------------------------------------------------------------- Wo bin ich
FVector ACallowayMode::RoomBase() const { return RoomAt + FVector(0, 0, bUp ? kEtage : bOffice ? kEtage * 2.f : 0.f); }
Rm::FOrt ACallowayMode::RoomSpot(const AActor& Who) const { const FVector P = Who.GetActorLocation() - RoomBase(); return {static_cast<float>(P.X), static_cast<float>(P.Y)}; }
FVector ACallowayMode::RoomPoint(const Rm::FOrt& At, float Up) const { return RoomBase() + FVector(At.X, At.Y, Up); }
std::string ACallowayMode::RoomName() const { return bUp ? "Zimmer" : bOffice ? "Buero" : Room ? Room->Name : "Bar"; }
int32 ACallowayMode::RoomArt() const { return Away() || !Room ? 2 : Room->Art; }
/** Spielt der laufende Schritt hier drinnen? */
bool ACallowayMode::InStory() const { return Game().Inside() && Game().Step().Kind != calloway::EStep::Enter; }
bool ACallowayMode::RoomStory() const { return InStory() && (!bVisit || (Game().Step().Kind == calloway::EStep::Sit && Game().Step().Gang == 1) || (bRestHere && Game().Step().Kind == calloway::EStep::Film)); }
bool ACallowayMode::IsGuest(const ACallowayFighter* Who) const { for (const FRoomGuest& X : RoomGuests) if (Who && X.Who.Get() == Who) return true; return false; }
std::vector<Rm::FKasten> ACallowayMode::RoomBlocks() const
{
	std::vector<Rm::FKasten> K = Rm::Hindernisse(RoomName(), RoomArt()); if (Away()) return K;
	for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid()) K.push_back(Rm::Mensch(X.At.Ort));
	if (Partner && !bVisit) K.push_back(Rm::Mensch(HostAt.Ort));
	return K;
}

// ---------------------------------------------------------------- Auf- und Abbau
AStaticMeshActor* ACallowayMode::RoomProp(UStaticMesh* What, const FVector& At, float Yaw)
{
	AStaticMeshActor* A = What ? GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), At, FRotator(0, Yaw, 0)) : nullptr; if (!A) return nullptr;
	UStaticMeshComponent* C = A->GetStaticMeshComponent(); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); RoomProps.Add(A); return A;
}
const calloway::szene::FRaum& ACallowayMode::RealRoom(const calloway::szene::FRaum& In, int32 Location)
{
	const std::string Name = In.Name; const auto Plain = [this, &In]() -> const calloway::szene::FRaum& { if (In.Art != 3) return In; RoomCode = In.Name; RoomReal = {In.Mission, In.Wer, RoomCode.c_str(), 1}; return RoomReal; }; // ohne das Haus stehen sie im gebauten Zimmer am Tisch
	if (Rm::ImHaus(Name)) return In;
	if (Location < 0 || Location >= calloway::kLocations || Name == "Buero" || Name == "Kontor" || Name == "Zimmer" || !City || !City->Homes) return Plain();
	const std::string& Id = calloway::Locations()[static_cast<size_t>(Location)].Id; if (!ACallowayHaeuser::Has(calloway::orte::Finde(Id))) return Plain();
	const std::string Code = Rm::Fuer(Id, Partner ? TCHAR_TO_UTF8(*Partner->DisplayName) : Game().RoomPerson(), In.Art); if (Code.empty()) return Plain();
	RoomCode = Code; RoomReal = {In.Mission, In.Wer, RoomCode.c_str(), In.Art}; return RoomReal;
}
/** Das Zimmer selbst mit Tisch und Licht. At: Mitte des Bodens. */
void ACallowayMode::RaiseRoom(const std::string& Name, int32 Art, const FVector& At)
{
	const bool bTable = Art < 2; const Rm::FPlan* Real = Rm::Zu(Name, Art);
	if (!Real) RoomProp(UCallowayInstance::Model(*(FString(TEXT("SM_Raum_")) + UStr(Name))), At, 0.f);
	else if (AStaticMeshActor* Host = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), At, FRotator::ZeroRotator)) { Host->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); RoomProps.Add(Host); City->Homes->Raise(*Real, At, *Host);
		const calloway::laden::FOrt Door = Real->Rein(calloway::laden::FOrt{0.f, 0.f}); City->Indoors(true, City->Backdrop(*Real->Haus, FTransform(FRotator(0, 90.f * Real->Dreh, 0), At + FVector(Door.X, Door.Y, 0)), *Host)); } // vor den Scheiben liegt die eigene Strasse
	if (bTable) { RoomProp(UCallowayInstance::Model(TEXT("SM_Tisch")), At, 0.f); RoomProp(UCallowayInstance::Model(TEXT("SM_Glaeser")), At + FVector(0, 0, static_cast<float>(calloway::szene::tisch::Hoch) + .1f), 0.f); }
	const auto Lamp = [this, &At](const FVector& Where, const FLinearColor& Color, float Candela, bool bShadow)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Film); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Film->GetCameraComponent()); L->SetUsingAbsoluteLocation(true);
		L->IntensityUnits = ELightUnits::Candelas; L->Intensity = Candela; L->LightColor = Color.ToFColor(true); L->AttenuationRadius = 700.f; L->SourceRadius = 5.f; L->CastShadows = bShadow; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(At + Where); RoomLights.Add(L);
	};
	const FLinearColor Warm(1.f, .77f, .54f), Cold(.34f, .52f, 1.f); const bool bCold = Name == "Turm" || Name == "Halle";
	if (Real)
	{	// Das Haus bringt seine Lampen mit. Dazu nur ein ruhiges Licht ueber der Szene, damit niemand im Dunkeln steht
		const float Up = FMath::Min(Real->Hoch - 40.f, 235.f); Lamp(FVector(0, 0, Up), FLinearColor(1.f, .74f, .46f), bTable ? 7.f : 6.f, true); Lamp(FVector(120, 170, Up), Warm, 3.f, false); Lamp(FVector(-120, -170, Up), Warm, 3.f, false); return;
	}
	if (Name == "Zimmer")
	{	// Deckenlampe, Nachttisch, Schreibtisch, Stehlampe am Sessel und der Schein der Leuchtschrift vor dem Fenster
		Lamp(FVector(20, 0, 262), Warm, 4.5f, true); Lamp(FVector(-352, 158, 92), Warm, 2.2f, false); Lamp(FVector(-342, -140, 112), Warm, 2.4f, false); Lamp(FVector(320, 276, 146), FLinearColor(1.f, .72f, .42f), 4.5f, false); Lamp(FVector(15, 425, 100), FLinearColor(.95f, .22f, .30f), 7.f, false); return;
	}
	if (Name == "Buero" || Name == "Kontor")
	{	// Leuchter, Bankierlampe, Stehlampe, Licht ueber dem Stadtplan, drei Wandlampen, dazu die Nacht vor beiden Fenstern
		const FLinearColor Soft(1.f, .72f, .42f); Lamp(FVector(0, -10, 252), Soft, 8.f, true); Lamp(FVector(66, 142, 106), Soft, 1.8f, false); Lamp(FVector(334, 286, 150), Soft, 4.2f, false); Lamp(FVector(0, 292, 238), Soft, 2.8f, false);
		Lamp(FVector(-162, -306, 212), Warm, 2.8f, false); Lamp(FVector(198, -306, 212), Warm, 2.8f, false); Lamp(FVector(356, -75, 212), Warm, 2.8f, false); Lamp(FVector(-230, 385, 190), Cold, 5.f, false); Lamp(FVector(230, 385, 190), Cold, 5.f, false); return;
	}
	// Haengelampe ueber dem Tisch, Wandlampen, Schein von der schoenen Wand oder vom Fenster
	Lamp(FVector(0, 0, 191), FLinearColor(1.f, .82f, .62f), 3.2f, true); Lamp(FVector(0, 0, 272), Warm, 2.6f, false); Lamp(FVector(-240, 215, 215), bCold ? Cold : Warm, 5.f, false); Lamp(FVector(240, 215, 215), bCold ? Cold : Warm, 5.f, false); Lamp(FVector(330, -20, 205), Warm, 2.2f, false); Lamp(FVector(-330, 60, 205), Warm, 2.2f, false);
	if (Name == "Salon") Lamp(FVector(0, 245, 45), FLinearColor(1.f, .30f, .07f), 7.f, false);
}
/** Unsichtbare Koerper zum Dagegenlaufen. Ueber niedrige Moebel schaut die Kamera hinweg. */
void ACallowayMode::RaiseWalls(const std::string& Name, int32 Art, const FVector& At)
{
	AStaticMeshActor* Host = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), At, FRotator::ZeroRotator); if (!Host) return;
	Host->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); RoomProps.Add(Host);
	std::vector<Rm::FKasten> All = Rm::Huelle(Name); for (const Rm::FKasten& K : Rm::Hindernisse(Name, Art, LastDoor == Rm::Reiher())) All.push_back(K); // hinauf geht es nur zu Hause
	for (const Rm::FKasten& K : All)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Host); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(Host->GetRootComponent()); C->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cube"))); C->SetVisibility(false); C->SetCollisionProfileName(TEXT("BlockAll"));
		if (K.Z1 < 150.f && K.Z1 > 0.f) C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		C->RegisterComponent(); C->SetWorldTransform(FTransform(FRotator::ZeroRotator, At + FVector(K.X0 + K.X1, K.Y0 + K.Y1, K.Z0 + K.Z1) * .5, FVector(K.X1 - K.X0, K.Y1 - K.Y0, K.Z1 - K.Z0) / 100.));
	}
}
/** Stellt oder setzt jemanden an seinen Platz. bSits: sitzt schon auf seinem Stuhl. */
void ACallowayMode::SeatGuest(ACallowayFighter& Who, const Rm::FPlatz& At, bool bSits)
{
	const bool bFigure = Who.HasFigure(), bStool = bFigure && At.Halt == Rm::EHalt::Hocker; Who.bWalks = false; Who.Phone = ECallowayPhone::Away; Who.GetCharacterMovement()->StopMovementImmediately(); Who.GetCharacterMovement()->DisableMovement();
	Who.GetCapsuleComponent()->SetCapsuleSize(24.f, kStehen); Who.GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // schmal genug, um an ihm vorbeizukommen
	Who.SetActorLocationAndRotation(RoomPoint(At.Ort, kStehen + (bStool ? Rm::kHocker : 0.f)), FRotator(0, At.Blick, 0)); Who.FollowTarget = Who.GetActorLocation(); Who.Stage(true);
	if (At.Halt == Rm::EHalt::Stuhl) Who.TakeSeat(bSits); else if (At.Halt != Rm::EHalt::Steht && bSits) Who.SitNow();
}
/** Steht wieder ganz normal da, zum Beispiel ein Leibwaechter vor der Tuer. */
void ACallowayMode::ReleaseGuest(ACallowayFighter& Who)
{
	Who.CutScene(); Who.Stage(false); Who.GetCapsuleComponent()->SetCapsuleSize(38.f, kStehen); Who.GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Block); Who.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
ACallowayFighter* ACallowayMode::AddGuest(const FString& Name, const Rm::FPlatz& At)
{
	// Wer ihm draussen folgt, kommt selbst mit herein
	ACallowayFighter* Who = nullptr; for (ACallowayFighter* G : Guards) if (G && G != Partner && G->DisplayName == Name) Who = G;
	if (!Who && Rider && Rider->DisplayName == Name) { Who = Rider; Rider = nullptr; }
	if (Who) Who->Ride(nullptr); else Who = SpawnNamed(Name, BossBack.GetLocation());
	if (!Who) return nullptr;
	SeatGuest(*Who, At, true); FRoomGuest X; X.Who = Who; X.At = At; X.Next = GetWorld()->GetTimeSeconds() + FMath::FRandRange(1.f, 6.f); RoomGuests.Add(X); return Who;
}
/** Baut das Zimmer auf und stellt Lucian an die Tuer. false: Modelle fehlen, dann spielt die Szene auf der Strasse. */
bool ACallowayMode::OpenRoom(const calloway::szene::FRaum& Asked)
{
	const calloway::szene::FRaum& In = bVisit ? Asked : RealRoom(Asked, LastDoor); if ((!Rm::ImHaus(In.Name) && !UCallowayInstance::Model(*(FString(TEXT("SM_Raum_")) + UStr(In.Name)))) || !Boss->HasFigure() || (Partner && !Partner->HasFigure())) return false;
	if (Ducks()) LeaveCover();
	Room = &In; bInRoom = true; bUp = bAbove = bOffice = bOfficeUp = bOwnRoom = bSeated = false; RoomGo = 0; RoomWith = nullptr; HeldKey.Reset(); RoomGuests.Reset(); BossBack = Boss->GetActorTransform(); PartnerBack = Partner ? Partner->GetActorTransform() : BossBack;
	// Hoch ueber dem Haus und ein Stueck hinter der Tuer, damit nichts von der Strasse in Reichweite scheint
	RoomAt = ACallowayCity::Off(ACallowayCity::LocationPoint(FMath::Max(0, LastDoor)), FVector(0, 1500, 0)); RoomAt.Z = 40000.f; City->Indoors(true);
	const std::string Name = In.Name; const int32 Art = In.Art; RaiseRoom(Name, Art, RoomAt); RaiseWalls(Name, Art, RoomAt); RoomTall = Rm::Hohes(Name); RoomLow = Rm::Hindernisse(Name, Art);
	const std::vector<Rm::FPlatz> Spots = Rm::Gaeste(Name, Art); size_t Taken = 0;
	if (bVisit)
	{
		if (MaraFree()) AddGuest(TEXT("Mara Voss"), Rm::Gastgeber(Name, Art));
		Taken = 2; for (; Taken < 4 && Taken < Spots.size(); ++Taken) if (ACallowayFighter* X = SpawnFighter(BossBack.GetLocation())) // zwei Fremde am Ecktisch
		{
			X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(FMath::RandRange(0, 255)), 70, static_cast<uint8>(FMath::RandRange(25, 90))), false, Taken == 3, FString::Printf(TEXT("Passant %d"), FMath::RandRange(1, 8)));
			SeatGuest(*X, Spots[Taken], true); FRoomGuest Y; Y.Who = X; Y.At = Spots[Taken]; RoomGuests.Add(Y);
		}
	}
	else for (const std::string& X : Rm::Anwesende(Game())) if (Taken < Spots.size() && !(Partner && Partner->DisplayName == UStr(X))) AddGuest(UStr(X), Spots[Taken++]);
	// Im echten Haus ist auch sonst jemand da
	for (const Rm::FPlatz& P : Rm::Hausleute(Name, Art, 6)) { bool bFree = true; for (const FRoomGuest& X : RoomGuests) bFree = bFree && Rm::Weite(X.At.Ort, P.Ort) > 90.f; if (ACallowayFighter* X = bFree ? SpawnFighter(BossBack.GetLocation()) : nullptr) { const int32 Nr = RoomGuests.Num() * 5 + LastDoor; X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(Nr * 47 % 256), 70, static_cast<uint8>(30 + Nr * 13 % 60)), false, Nr % 2 == 0, FString::Printf(TEXT("Passant %d"), 1 + Nr % 8)); SeatGuest(*X, P, true); FRoomGuest Y; Y.Who = X; Y.At = P; RoomGuests.Add(Y); } }
	if (Partner && !bVisit) { HostAt = Rm::Gastgeber(Name, Art); SeatGuest(*Partner, HostAt, Art == 0 || Art == 3); if (Art == 3) Partner->NextTo(-1.); if (Art == 1 && Game().Step().Kind == calloway::EStep::Sit) Partner->Act("setzen"); }
	// Stuehle, auf denen gerade keiner sitzt. Der eine ist fuer Lucian.
	UStaticMesh* Seat = UCallowayInstance::Model(TEXT("SM_Stuhl")); if (Name == "Bar") RoomProp(UCallowayInstance::Model(TEXT("SM_Tisch")), RoomPoint(Rm::kEcktisch, 0.f), 0.f);
	const auto Put = [this, Seat](const Rm::FPlatz& P) { return P.Halt == Rm::EHalt::Stuhl ? RoomProp(Seat, RoomPoint(Rm::Stuhl(P), 0.f), P.Blick) : nullptr; };
	for (size_t I = 0; I < Spots.size(); ++I) { bool bFree = true; for (const FRoomGuest& X : RoomGuests) bFree = bFree && Rm::Weite(X.At.Ort, Spots[I].Ort) > 5.f; if (bFree) Put(Spots[I]); }
	if (Art < 2 && (!Partner || bVisit)) Put(Rm::Gastgeber(Name, Art));
	RoomChair = Put(Rm::Sitzplatz(Name, Art)); const Rm::FPlatz In0 = Rm::Eingang(Name); StandAt(In0.Ort, In0.Blick); bStay = true; FadeAlpha = 1.f; bFadeOut = false; return true;
}
/** Durch eine der beiden Tueren im begehbaren Reiher in sein Schlafzimmer oder sein Buero, ohne das Zimmer der Geschichte dazwischen. */
bool ACallowayMode::OpenHome(bool bBed)
{
	static const calloway::szene::FRaum Home = {"", "", "Buero", 2}; if (!UCallowayInstance::Model(TEXT("SM_Raum_Buero")) || !UCallowayInstance::Model(TEXT("SM_Raum_Zimmer")) || !Boss->HasFigure()) return false;
	if (Ducks()) LeaveCover();
	HouseRise(); HomeLast = LastDoor; LastDoor = Rm::Reiher(); Room = &Home; bInRoom = bVisit = bOwnRoom = true; bUp = bAbove = bOffice = bOfficeUp = bSeated = false; RoomGo = 0; RoomWith = nullptr; HeldKey.Reset(); RoomGuests.Reset(); RoomChair = nullptr;
	BossBack = Boss->GetActorTransform(); PartnerBack = Partner ? Partner->GetActorTransform() : BossBack; RoomAt = ACallowayCity::Off(ACallowayCity::LocationPoint(LastDoor), FVector(0, 1500, 0)); RoomAt.Z = 40000.f; City->Indoors(true);
	bStay = true; EnterFloor(bBed, false); FadeAlpha = 1.f; bFadeOut = false; return true;
}
void ACallowayMode::EnterFloor(bool bBed, bool bBySide)
{
	bUp = bBed; bOffice = !bBed && !(Room && !bOwnRoom && std::string(Room->Name) == "Buero"); const std::string Name = RoomName(); // spielt die Geschichte schon im Buero, ist es dasselbe
	if (bool& bThere = bBed ? bAbove : bOfficeUp; Away() && !bThere) { bThere = true; RaiseRoom(Name, 2, RoomBase()); RaiseWalls(Name, 2, RoomBase()); }
	RoomTall = Rm::Hohes(Name); RoomLow = Rm::Hindernisse(Name, 2); if (bBySide) { const Rm::FPlatz P = Rm::Hinter(Name); StandAt(P.Ort, P.Blick); } else StandAt(Rm::kDavor, 180.f);
}
/** Lucian steht frei im Zimmer, der Blick geht nach Yaw. */
void ACallowayMode::StandAt(const Rm::FOrt& At, float Yaw)
{
	Boss->CutScene(); Boss->Stage(false); Boss->GetCharacterMovement()->StopMovementImmediately(); Boss->SetActorLocationAndRotation(RoomPoint(At, kStehen + 2.f), FRotator(0, Yaw, 0)); FreeBoss();
	Boss->Arm->bEnableCameraLag = false; Boss->Arm->TargetArmLength = 205.f; if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-9, Yaw, 0)); PC->SetViewTarget(View()); }
}
void ACallowayMode::FreeBoss()
{
	RoomGo = 0; bSeated = false; RoomWith = nullptr; Boss->HideSeat(); if (RoomChair) RoomChair->SetActorHiddenInGame(false);
	const FVector P = Boss->GetActorLocation(); if (const double Low = RoomBase().Z + kStehen; P.Z < Low || P.Z > Low + 10.0) if (!(Rm::Hinauf(RoomSpot(*Boss)) && RoomName() == "Bar")) Boss->SetActorLocation(FVector(P.X, P.Y, Low + 1.0));
	Boss->SetActorEnableCollision(true); Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void ACallowayMode::CloseRoom()
{
	if (!bStay) return;
	for (FRoomGuest& X : RoomGuests) if (ACallowayFighter* W = X.Who.Get()) { if (Guards.Contains(W)) { ReleaseGuest(*W); W->TeleportTo(BossBack.GetLocation(), BossBack.GetRotation().Rotator()); } else W->Destroy(); }
	RoomGuests.Reset(); if (Partner && !bVisit) { ReleaseGuest(*Partner); PartnerBack = FTransform(BossBack.GetRotation(), BossBack.GetLocation() + FVector(0, 0, 4) - BossBack.GetRotation().Rotator().Vector() * 110.f); }
	if (bVisit) LastDoor = bOwnRoom ? HomeLast : -1;
	FreeBoss(); bRestHere = false; bStay = bUp = bAbove = bOffice = bOfficeUp = bOwnRoom = bVisit = false; RoomChair = nullptr; RoomPath.clear(); RoomTall.clear(); HeldKey.Reset(); RoomLeft = GetWorld()->GetTimeSeconds(); LeaveRoom(); Boss->Stage(false); FilmLight(false); if (Partner) Partner->Stage(false);
}

// ---------------------------------------------------------------- Die Geschichte im Zimmer
/** Der naechste Schritt spielt draussen: Das Zimmer bleibt, bis Lucian hinausgeht. true: Die Geschichte wartet auf ihn. */
bool ACallowayMode::RoomWaits(const FString& Key)
{
	if (!bStay || RoomStory() || Game().Step().Kind == calloway::EStep::Call) return false;
	if (HeldKey == Key) return true;
	HeldKey = Key; Save(); if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; } if (Widget.IsValid()) Widget->Refresh();
	if ((!bVisit || bRestHere) && Rm::Eilig(Game().Step().Kind)) { GoHouse(ECallowayHouse::Raus); return true; }
	if (Game().Step().Kind == calloway::EStep::Enter && Game().Step().Location == LastDoor) return true; // dasselbe Haus: UpdateMission blendet gleich zur naechsten Szene
	if (RoomGo == 0) { if (!bSeated) FreeBoss(); else if (!bVisit) RiseUp(); }
	return true;
}
/** Nach jedem neuen Schritt: sitzen bleiben, gleich weiterreden oder aufstehen. */
void ACallowayMode::RoomNext()
{
	if (!bStay || RoomGo > 0) return;
	const calloway::FStep& S = Game().Step(); using EK = calloway::EStep;
	const bool bAcross = bSeated && !Away() && RoomArt() < 2 && Partner && Rm::Weite(HostAt.Ort, Rm::kGegenueber.Ort) < 5.f; // beide sitzen schon am selben Tisch
	if (RoomStory() && S.Kind == EK::Talk && Partner && (RoomWith.Get() == Partner || bAcross) && !Away() && Ui == ECallowayUi::Play) { RoomWith = Partner.Get(); BeginTalk(false); return; } // dieselbe Person redet weiter
	if (!bSeated) { FreeBoss(); return; }
	const bool bSit = S.Kind == EK::Sit && (S.Gang == 1) == bUp;
	if (!bSit && S.Kind != EK::Call && S.Kind != EK::Film) { RiseUp(); return; }
	if (bSit) { RoomYaw = RoomLook = 0.f; Boss->Act("setzen"); if (Partner && HostAt.Halt == Rm::EHalt::Stuhl) Partner->Act("setzen"); }
}
/** Jetzt redet jemand anderes: Wer schon hier ist, bleibt, wo er ist. */
void ACallowayMode::TakeHost(const FString& Name)
{
	if (Partner) return;
	for (int32 I = 0; I < RoomGuests.Num(); ++I) if (ACallowayFighter* X = RoomGuests[I].Who.Get(); X && X->DisplayName == Name) { Partner = X; HostAt = RoomGuests[I].At; bPartnerIsGuard = Guards.Contains(X); RoomGuests.RemoveAt(I); return; }
	// Neu dazugekommen: der Platz des Gastgebers, sonst der erste freie
	std::vector<Rm::FPlatz> Spots = Rm::Gaeste(Room ? Room->Name : "Bar", Room ? Room->Art : 0); Spots.insert(Spots.begin(), Rm::Gastgeber(Room ? Room->Name : "Bar", Room ? Room->Art : 0));
	for (const Rm::FPlatz& P : Spots) { bool bFree = true; for (const FRoomGuest& X : RoomGuests) bFree = bFree && Rm::Weite(X.At.Ort, P.Ort) > 5.f; if (bFree) { HostAt = P; break; } }
	const bool bWasUp = bUp, bWasBack = bOffice; bUp = bOffice = false; Invite(Name, BossBack.GetLocation()); if (Partner) SeatGuest(*Partner, HostAt, true); bUp = bWasUp; bOffice = bWasBack;
}
/** Ausgeredet: Er bleibt als Gast im Zimmer, statt sich in Luft aufzuloesen. */
void ACallowayMode::HostStays() { if (!Partner) return; FRoomGuest X; X.Who = Partner.Get(); X.At = HostAt; X.Next = GetWorld()->GetTimeSeconds() + 3.f; RoomGuests.Add(X); }
/** Gespraech drinnen: Alle bleiben, wo sie sind. */
void ACallowayMode::StageRoom(bool bOn)
{
	if (bOn) { Boss->Stage(true); if (Partner && !bCall && !bLoose) Partner->Stage(true); return; }
	if (!bSeated) Boss->Stage(false);
	if (!bCallFree) if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-8, Boss->GetActorRotation().Yaw, 0));
}

// ---------------------------------------------------------------- Besuch zu Hause
bool ACallowayMode::MaraBar(FVector& At, bool bGuest) const
{
	const int32 Shop = calloway::FindShop("tresen"); if (!City || Shop < 0 || !City->WalkIn(Shop)) return false;
	const calloway::orte::FHaus* H = City->OwnHouse(Shop); if (!H || !H->bTheke) return false;
	At = bGuest ? City->ShopFrame(Shop).TransformPosition(FVector(H->Kunde.X, H->Kunde.Y, 0)) : KeeperPoint(Shop); return true;
}
bool ACallowayMode::MaraTalks() const { const calloway::FGame& G = Game(); return !bStay && !G.InPast() && G.Step().Kind == calloway::EStep::Talk && G.Step().Who == "Mara Voss" && G.MissionLocation() == Rm::Reiher(); }
/** Mara laeuft nie durch die Stadt. Ist sie fertig, geht sie in den Reiher und stellt sich hinter ihren Tresen. */
void ACallowayMode::SendMaraHome(ACallowayFighter& Who)
{
	if (MaraWalk && MaraWalk != &Who) MaraWalk->Destroy();
	MaraWalk = &Who; Who.bWalks = true; Who.WalkPace = 165.f; Who.Rush = 1.f; if (Keeper && Keeper != &Who && Keeper->DisplayName == Who.DisplayName) { Keeper->Destroy(); Keeper = nullptr; }
	DropShopman(Who.DisplayName);
}
void ACallowayMode::UpdateMara()
{
	ACallowayFighter* W = MaraWalk; if (!W) return; if (bStay || W->bDown) { if (bStay) W->Destroy(); MaraWalk = nullptr; if (!Keeper) KeeperShop = -1; return; }
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const FVector P = W->GetActorLocation(); const double Far = FVector::Dist2D(P, View()->GetActorLocation());
	const bool bSeen = Cam && FVector::DotProduct((P - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .4; FVector Bar; const bool bNear = MaraBar(Bar) && FVector::Dist2D(P, Bar) < 9000.;
	if (bNear && FVector::Dist2D(P, Bar) < 45.) { MaraWalk = nullptr; const int32 Shop = calloway::FindShop("tresen"); if (!Keeper || KeeperShop != Shop) { RestKeeper(); DropShopman(W->DisplayName); Keeper = W; KeeperShop = Shop; } else W->Destroy(); return; }
	// Schaut gerade keiner hin, ist sie schon zu Hause
	if ((!bSeen && Far > 700.) || Far > 6000.) { W->Destroy(); MaraWalk = nullptr; if (!Keeper) KeeperShop = -1; return; }
	W->bWalks = true; W->FollowTarget = bNear ? City->Homes->Way(P, Bar) : P + (P - View()->GetActorLocation()).GetSafeNormal2D() * 400.;
}
bool ACallowayMode::MaraFree() const
{
	const auto Is = [](const ACallowayFighter* X) { return X && X->DisplayName == TEXT("Mara Voss"); }; if (Is(Partner) || Is(Rider)) return false; for (const ACallowayFighter* X : Guards) if (Is(X)) return false;
	const calloway::FGame& G = Game(); const auto& S = G.Mission().Steps; for (size_t I = static_cast<size_t>(FMath::Max(0, G.StepIndex)); I < S.size() && G.Step().Kind != calloway::EStep::Free; ++I) if (S[I].Who == "Mara Voss" && S[I].Kind != calloway::EStep::Call) return false;
	return true;
}
bool ACallowayMode::CanVisit() const
{
	if (bStay || bInRoom || bDriving || bFadeOut || bPhotos || Ui != ECallowayUi::Play || !Boss || Boss->bDown || Boss->IsRiding() || ArrestStep > 0 || !Rm::Zuhause(Game()) || Game().MissionLocation() == Rm::Reiher()) return false;
	if (City && City->WalkIn(calloway::FindShop("tresen"))) return false; // es gibt nur einen Weg hinein: durch die Tuer in das begehbare Haus
	return FVector::Dist2D(ACallowayCity::HouseDoor(Rm::Reiher()), Boss->GetActorLocation()) < 240.0 && UCallowayInstance::Model(TEXT("SM_Raum_Bar"));
}
/** Dieselbe Regel wie bei den Laeden: nicht im Kampf und nicht, solange die Polizei ihn jagt. */
void ACallowayMode::VisitHouse(bool bSay, ECallowayHouse Where)
{
	const calloway::EStep K = Game().Step().Kind; const bool bHunted = Game().Wanted() >= 2, bRush = Where != ECallowayHouse::Besuch && (K == calloway::EStep::Race || K == calloway::EStep::Chase || K == calloway::EStep::Defend); if (bFadeOut || bStay) return;
	if (InCombat() || bRush || bHunted || Game().Held() > .05f) { if (bSay) Say(bHunted ? TEXT("Die Tür bleibt zu, solange die Polizei dich jagt.") : TEXT("Nicht jetzt.")); return; }
	Save(); GoHouse(Where);
}
void ACallowayMode::GoHouse(ECallowayHouse Where)
{
	if (bFadeOut) return;
	RoomTo = Where; FadeRide = FadeHouse; bFadeOut = true; if (Where != ECallowayHouse::Schlaf && Where != ECallowayHouse::Hoch) UCallowayInstance::SoundAt(this, TEXT("Ladentuer"), Boss->GetActorLocation(), .7f, 3000.f);
}
/** Das Bild ist schwarz: umsetzen. */
void ACallowayMode::HouseCut()
{
	switch (RoomTo)
	{
	case ECallowayHouse::Raus: WalkOut(); break;
	case ECallowayHouse::Besuch:
	{
		static const calloway::szene::FRaum Home = {"", "", "Bar", 2}; if (bStay || !Rm::Zuhause(Game())) break;
		LastDoor = Rm::Reiher(); bVisit = true; if (!OpenRoom(Home)) bVisit = false; break;
	}
	case ECallowayHouse::Hoch: case ECallowayHouse::Buero:
		if (bStay) EnterFloor(RoomTo == ECallowayHouse::Hoch, Rm::HatHinter(RoomName())); else if (Rm::Zuhause(Game())) OpenHome(RoomTo == ECallowayHouse::Hoch);
		break;
	case ECallowayHouse::Runter: { if (!bStay) break; const bool bBack = bOffice; bUp = bOffice = false; RoomTall = Rm::Hohes(RoomName()); RoomLow = Rm::Hindernisse(RoomName(), RoomArt()); const Rm::FPlatz P = Rm::VorTreppe(RoomName(), bBack); StandAt(P.Ort, P.Blick); break; }
	case ECallowayHouse::Schlaf:
	{
		if (!bStay) break;
		Game().EnterHideout(static_cast<int32>(calloway::FindHideout("reiher"))); Hours = calloway::UhrBis(Hours, 8.0); UpdateWorld(0.f, true); StandAt(Rm::kBett.Vor, -90.f); Save();
		const calloway::FPoliceTalk& T = calloway::PoliceTalk(); if (!T.Home.empty()) Mutter(T.Home[static_cast<size_t>(Shouts++) % T.Home.size()]); break;
	}
	}
	FadeAlpha = 1.f;
}

// ---------------------------------------------------------------- Taste E
bool ACallowayMode::RoomTalks() const { return !bVisit && !Away() && Partner && Ui == ECallowayUi::Play && RoomGo == 0 && !bFadeOut && InStory() && Game().Step().Kind == calloway::EStep::Talk && FVector::Dist2D(Partner->GetActorLocation(), Boss->GetActorLocation()) < 260.0; }
/** Was E gerade taete. Hinweis und Taste fragen beide hier. */
ECallowayRoomAct ACallowayMode::RoomPick() const
{
	using EA = ECallowayRoomAct; const calloway::EStep K = Game().Step().Kind; const bool bCallUi = Ui == ECallowayUi::Phone; if ((Ui != ECallowayUi::Play && !bCallUi) || bFadeOut || RoomGo > 0) return EA::Nichts;
	if (RoomTalks()) return EA::Reden;
	if (Ringing()) return EA::Anruf;
	if (bCallUi) return EA::Nichts;
	if (bSeated) return EA::Aufstehen;
	const Rm::FOrt Me = RoomSpot(*Boss); const Rm::FPlatz Sit = Rm::Sitzplatz(RoomName(), RoomArt()); const bool bWait = !RoomStory(), bRest = K == calloway::EStep::Sit && (Game().Step().Gang == 1) == bUp && !bWait;
	const float ToSeat = FMath::Min(Rm::Weite(Me, Sit.Vor), Rm::Weite(Me, Sit.Ort)); const bool bTable = !Away() && RoomArt() < 2; // am Tisch einer Szene sitzt er nur, wenn es dazugehoert
	if (!Away() && bVisit && Rm::Weite(Me, Rm::Lucian("Bar", 2).Ort) < 125.f && Rm::Weite(Me, Rm::Lucian("Bar", 2).Ort) < ToSeat) for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && X.Who->DisplayName == TEXT("Mara Voss")) return EA::Mara;
	const ACallowayFighter* Near = nullptr; float NearBy = 135.f; if (!Away()) for (const FRoomGuest& X : RoomGuests) if (const float D = Rm::Weite(Me, X.At.Ort); X.Who.IsValid() && D < NearBy) { NearBy = D; Near = X.Who.Get(); }
	if (bRest && !Away() && (Near || (Partner && Rm::Weite(Me, HostAt.Ort) < 150.f))) return EA::Setzen; // wer zu den Leuten am Tisch geht, setzt sich dazu
	if ((bRest || Away() || (bWait && !bTable)) && ToSeat < (bRest ? 140.f : 95.f)) return EA::Setzen;
	const bool bHere = LastDoor == Rm::Reiher(); if (bHere && Rm::AnHinter(RoomName(), Me) && (Away() || bWait)) return bUp ? EA::Buero : EA::Treppe;
	if (bUp) return bWait && Rm::Zuhause(Game()) && FMath::Min(Rm::Weite(Me, Rm::kBett.Vor), Rm::Weite(Me, {-150.f, 200.f})) < 105.f ? EA::Bett : Rm::AnTuer(RoomName(), Me) ? (bOwnRoom ? EA::Raus : EA::Runter) : EA::Nichts;
	if (bOffice) return Rm::AnTuer(RoomName(), Me) ? (bOwnRoom ? EA::Raus : EA::Runter) : EA::Nichts;
	if (LastDoor == Rm::Reiher() && Rm::AnTreppe(RoomName(), Me)) return EA::Treppe;
	if (LastDoor == Rm::Reiher() && Rm::Zuhause(Game()) && Rm::AnBuero(RoomName(), Me)) return EA::Buero;
	return bWait && Rm::AnTuer(RoomName(), Me) ? EA::Raus : Near ? EA::Gruss : EA::Nichts;
}
void ACallowayMode::RoomAct()
{
	using EA = ECallowayRoomAct; const EA Do = RoomPick();
	switch (Do)
	{
	case EA::Reden:
		if (bSeated) { RoomWith = Partner.Get(); BeginTalk(false); break; }
		if (const Rm::FPlatz Main = Rm::Gastgeber(RoomName(), RoomArt()); Rm::Weite(HostAt.Ort, Main.Ort) < 5.f) RoomWalkTo(Rm::Lucian(RoomName(), RoomArt()), Do);
		else { const Rm::FOrt P = Rm::Davor(RoomName(), RoomBlocks(), HostAt, RoomSpot(*Boss)); Rm::FPlatz To; To.Ort = To.Vor = P; To.Blick = Rm::Richtung(P, HostAt.Ort); RoomWalkTo(To, Do); }
		break;
	case EA::Anruf: if (!Game().Offered() || Game().AcceptOffer()) BeginTalk(true); break;
	case EA::Aufstehen: if (Game().Step().Kind != calloway::EStep::Sit || !RoomStory()) RiseUp(); else if (!SitAct()) Game().SkipSit(); break; // beim Schritt "hinsetzen" sagt RoomNext, wie es weitergeht
	case EA::Setzen: RoomWalkTo(Rm::Sitzplatz(RoomName(), RoomArt()), Do); break;
	case EA::Bett: RoomWalkTo(Rm::kBett, Do); break;
	case EA::Treppe: GoHouse(ECallowayHouse::Hoch); break;
	case EA::Buero: GoHouse(ECallowayHouse::Buero); break;
	case EA::Gruss:
	{
		FRoomGuest* Best = nullptr; for (FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && (!Best || Rm::Weite(RoomSpot(*Boss), X.At.Ort) < Rm::Weite(RoomSpot(*Boss), Best->At.Ort))) Best = &X;
		if (Best) { Boss->Greet(Best->Who->GetActorLocation(), 1.6f, false); Best->Who->Act("laecheln"); Best->Who->Act("hand"); Best->Who->Listen(3.f); Best->Next = GetWorld()->GetTimeSeconds() + 4.f; } break;
	}
	case EA::Runter: GoHouse(ECallowayHouse::Runter); break;
	case EA::Raus: GoHouse(ECallowayHouse::Raus); break;
	case EA::Mara: for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) if (calloway::Shops()[static_cast<size_t>(I)].Keeper == "Mara Voss") { OpenPlace(I, -1); return; } Say(TEXT("Mara Voss:\nSchön, dass du da bist.")); break;
	default: if (RoomGo == 4) bHurry = true; break;
	}
}
FString ACallowayMode::RoomHint() const
{
	using EA = ECallowayRoomAct; using EK = calloway::EStep; const FString Key = TEXT("[") + UCallowayInstance::Options().KeyName(ECallowayKey::Interact) + TEXT("] "); const calloway::FStep& S = Game().Step();
	switch (RoomPick())
	{
	case EA::Reden: return Key + (!bSeated && (RoomArt() == 3 || (RoomArt() < 2 && Rm::Weite(HostAt.Ort, Rm::kGegenueber.Ort) < 5.f)) ? TEXT("Zu ") + Partner->DisplayName + TEXT(" setzen") : TEXT("Mit ") + Partner->DisplayName + TEXT(" sprechen"));
	case EA::Anruf: return Key + TEXT("Anruf annehmen");
	case EA::Aufstehen: return S.Kind == EK::Sit && RoomStory() ? SitHint(true) : (RoomName() == "Buero" ? TEXT("[") + UCallowayInstance::Options().KeyName(ECallowayKey::Phone) + TEXT("] Aufträge und Imperium im Telefon.  ") : FString()) + Key + TEXT("Aufstehen");
	case EA::Setzen: return S.Kind == EK::Sit && RoomStory() ? SitHint(false) : Key + (RoomName() == "Buero" ? TEXT("An den Schreibtisch setzen") : TEXT("Hinsetzen"));
	case EA::Bett: return Key + TEXT("Schlafen bis zum Morgen");
	case EA::Treppe: return Key + TEXT("Hoch in dein Schlafzimmer");
	case EA::Buero: return Key + (bUp ? TEXT("Hintertreppe hinunter ins Büro") : TEXT("In dein Büro"));
	case EA::Gruss: for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && Rm::Weite(RoomSpot(*Boss), X.At.Ort) < 135.f) return Key + (X.Who->DisplayName.StartsWith(TEXT("Passant")) ? FString(TEXT("Dem Gast")) : X.Who->DisplayName) + TEXT(" zunicken"); return FString();
	case EA::Runter: return Key + TEXT("Hinunter in die Bar");
	case EA::Raus: return Key + (bOwnRoom ? TEXT("Hinaus in die Bar") : TEXT("Hinaus auf die Straße"));
	case EA::Mara: return Key + TEXT("Mit Mara sprechen");
	default: break;
	}
	if (RoomGo > 0 || bFadeOut || (bVisit && !RoomStory())) return FString();
	if (!RoomStory()) return S.Kind == EK::Call ? FString() : Away() ? FString(TEXT("Geh zurück in die Bar.")) : S.Kind == EK::Free ? TEXT("Durch die Tür geht es hinaus.") : TEXT("Zur Tür hinaus geht es weiter.");
	if (S.Kind == EK::Sit) return S.Gang == 1 && !bUp ? (Rm::HatHinter(RoomName()) ? TEXT("Geh die Hintertreppe hoch.") : TEXT("Geh die Treppe hoch.")) : S.Gang != 1 && bUp ? TEXT("Geh wieder hinunter.") : S.Gang == 1 ? TEXT("Geh zu deinem Sessel.") : TEXT("Such dir einen Platz.");
	if (S.Kind == EK::Talk && Partner) return Away() ? FString(TEXT("Geh zurück in die Bar.")) : TEXT("Geh zu ") + Partner->DisplayName + TEXT(".");
	return FString();
}
void ACallowayMode::RoomMarks(TArray<FCallowayMark>& Out) const
{
	if (Ui != ECallowayUi::Play || Ringing() || bFadeOut || Sits()) return;
	const calloway::FStep& S = Game().Step(); using EK = calloway::EStep; const FVector Door = RoomPoint(Rm::Tuer(RoomName()), 232.f), Stairs = Rm::HatHinter(RoomName()) ? RoomPoint(RoomName() == "Buero" ? Rm::kHinterBuero : Rm::kHinterZimmer, 232.f) : Rm::ImHaus(RoomName()) ? RoomPoint(Rm::VorTreppe(RoomName()).Ort, 215.f) : RoomPoint({-120.f, -285.f}, 205.f);
	if (!RoomStory()) { if (!bVisit || Away()) Out.Add({Door, ECallowayMark::Goal}); return; }
	if (S.Kind == EK::Talk && Partner) { if (Away()) Out.Add({Door, ECallowayMark::Goal}); else Out.Add({Partner->HeadPoint() + FVector(0, 0, 46), ECallowayMark::Person}); }
	if (S.Kind != EK::Sit) return;
	const bool bWantUp = S.Gang == 1; if (bWantUp != bUp) Out.Add({bUp ? Door : Stairs, ECallowayMark::Goal}); else Out.Add({RoomPoint(Rm::Sitzplatz(RoomName(), RoomArt()).Ort, 150.f), ECallowayMark::Goal});
}

// ---------------------------------------------------------------- Hingehen, setzen, aufstehen
/** Lucian geht von selbst um die Moebel herum zu diesem Platz. */
void ACallowayMode::RoomWalkTo(const Rm::FPlatz& To, ECallowayRoomAct Then)
{
	RoomSeat = To; RoomThen = Then; RoomPath = Rm::Weg(RoomName(), RoomBlocks(), RoomSpot(*Boss), To.Vor); if (RoomPath.empty()) RoomPath.push_back(To.Vor);
	RoomGo = 1; RoomStep = 0; RoomGoAt = GetWorld()->GetTimeSeconds(); bHurry = false;
}
void ACallowayMode::RiseUp()
{
	if (!bSeated || RoomGo > 0) return;
	RoomGo = 4; RoomGoAt = GetWorld()->GetTimeSeconds(); bHurry = false; RoomWith = nullptr; Boss->Stage(false); FilmLight(false); RoomLook = RoomYaw = 0.f;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Boss->GetActorRotation().Yaw, 0)); PC->SetViewTargetWithBlend(View(), .9f); }
}
/** Angekommen. */
void ACallowayMode::RoomArrive()
{
	const bool bTalk = RoomThen == ECallowayRoomAct::Reden, bTable = RoomSeat.Halt == Rm::EHalt::Stuhl, bScene = bTable && RoomArt() < 2; Boss->SetActorEnableCollision(true); RoomGo = 0;
	bSeated = RoomSeat.Halt != Rm::EHalt::Steht; RoomYaw = RoomLook = 0.f; Boss->Stage(true);
	if (bTable) { if (RoomChair) RoomChair->SetActorHiddenInGame(true); Boss->TakeSeat(false); }
	if (SetztSich(RoomThen) || (bTalk && bScene && RoomArt() == 0)) { Boss->Act("setzen"); if (bScene && Partner && HostAt.Halt == Rm::EHalt::Stuhl) Partner->Act("setzen"); }
	if (bScene) Boss->Act("hut_ab");
	if (RoomArt() == 3 && RoomSeat.Halt == Rm::EHalt::Sitz) { Boss->NextTo(1.); Boss->Act("setzen"); }
	if (!bTalk) return;
	RoomWith = Partner.Get(); if (Ui == ECallowayUi::Play && Partner && Game().Step().Kind == calloway::EStep::Talk) BeginTalk(false); else RoomNext();
}
void ACallowayMode::UpdateGo(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(), T = Now - RoomGoAt; UCharacterMovementComponent* Move = Boss->GetCharacterMovement(); const Rm::FOrt Me = RoomSpot(*Boss);
	const auto Next = [this, Now](int32 To) { RoomGo = To; RoomGoAt = Now; };
	// Die letzten Schritte zwischen Stuhl und Tisch geht er durch den unsichtbaren Koerper des Stuhls
	const auto Glide = [this, Move, &Next](int32 To) { Boss->SetActorEnableCollision(false); Move->SetMovementMode(MOVE_Flying); Move->MaxFlySpeed = 125.f; Next(To); };
	const auto Toward = [this, &Me](const Rm::FOrt& To) { Boss->AddMovementInput(FVector(To.X - Me.X, To.Y - Me.Y, 0).GetSafeNormal2D()); return Rm::Weite(Me, To); };
	if (RoomGo == 1)
	{
		Move->bOrientRotationToMovement = true; Move->MaxWalkSpeed = 200.f; const bool bLast = RoomStep + 1 >= static_cast<int32>(RoomPath.size());
		if (Toward(RoomPath[static_cast<size_t>(RoomStep)]) < (bLast ? 10.f : 24.f)) ++RoomStep;
		if (RoomStep >= static_cast<int32>(RoomPath.size()) || T > 7.f) { if (Rm::Weite(RoomSpot(*Boss), RoomSeat.Ort) < 12.f) { Move->DisableMovement(); Next(3); } else Glide(2); }
	}
	else if (RoomGo == 2)
	{	// Vor dem Sessel dreht er sich schon um und tritt rueckwaerts heran. Durch das Polster laeuft er nie.
		const bool bBack = RoomSeat.Halt == Rm::EHalt::Sitz; if (bBack) { Move->bOrientRotationToMovement = false; Move->MaxFlySpeed = 80.f; Boss->SetActorRotation(FMath::RInterpConstantTo(Boss->GetActorRotation(), FRotator(0, RoomSeat.Blick, 0), DeltaSeconds, 270.f)); }
		if (Toward(Rm::Fussstelle(RoomSeat)) < 9.f || T > (bBack ? 2.4f : 1.5f)) { Move->StopMovementImmediately(); Move->DisableMovement(); Next(3); }
	}
	else if (RoomGo == 3)
	{
		const FRotator Want(0, RoomSeat.Blick, 0); Move->StopMovementImmediately(); Boss->SetActorLocationAndRotation(FMath::VInterpTo(Boss->GetActorLocation(), RoomPoint(Rm::Fussstelle(RoomSeat), kStehen), DeltaSeconds, 8.f), FMath::RInterpTo(Boss->GetActorRotation(), Want, DeltaSeconds, 6.f));
		if (T > .8f || (Rm::Weite(Me, Rm::Fussstelle(RoomSeat)) < 1.f && FMath::Abs(Rm::Drehung(static_cast<float>(Boss->GetActorRotation().Yaw), RoomSeat.Blick)) < 3.f)) { Boss->SetActorLocationAndRotation(RoomPoint(Rm::Fussstelle(RoomSeat), kStehen), Want); RoomArrive(); }
	}
	else if (RoomGo == 4)
	{
		const FCallowayOptions& O = UCallowayInstance::Options(); if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) for (const ECallowayKey K : {ECallowayKey::Forward, ECallowayKey::Back, ECallowayKey::Left, ECallowayKey::Right}) bHurry = bHurry || PC->IsInputKeyDown(O.Key(K));
		if ((Boss->Seated() > .03f || T < .25f) && T < (bHurry ? 1.6f : 5.5f)) return; // erst den Hut vom Tisch, dann hoch. Wer loslaufen will, wartet nicht darauf.
		if (Boss->Seated() > .03f) Boss->CutScene();
		Boss->HideSeat(); if (RoomChair) RoomChair->SetActorHiddenInGame(false); Move->bOrientRotationToMovement = true; Glide(5);
	}
	else if (Toward(RoomSeat.Vor) < 9.f || T > 1.5f) { Move->StopMovementImmediately(); FreeBoss(); }
}

// ---------------------------------------------------------------- Jedes Bild
void ACallowayMode::UpdateRoom(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(); if (!bStay)
	{
		if (!Boss->Arm->bEnableCameraLag && Now > RoomLeft + .2f) Boss->Arm->bEnableCameraLag = true;
		// Zu Hause geht man einfach hinein, ohne eine Taste
		if (!InHouse() && !(City && City->WalkIn(calloway::FindShop("tresen"))) && CanVisit() && TillHere() <= 0) { const FVector Door = ACallowayCity::HouseDoor(Rm::Reiher()); if (FVector::Dist2D(Door, Boss->GetActorLocation()) < 150.0 && FVector::DotProduct(Boss->GetVelocity(), ACallowayCity::Facing(Door, 90.f).Vector()) > 90.0) VisitHouse(false); }
		if (bFadeOut && FadeRide == FadeHouse && RoomTo == ECallowayHouse::Besuch) Boss->AddMovementInput(ACallowayCity::Facing(Boss->GetActorLocation(), 90.f).Vector() * .4f);
		return;
	}
	if (RoomGo > 0) UpdateGo(DeltaSeconds);
	if (bVisit && bUp && RoomStory() && Game().Step().Kind == calloway::EStep::Sit) bRestHere = true;
	RoomCamera(DeltaSeconds); const Rm::FOrt Me = RoomSpot(*Boss);
	if (City && City->Homes && !Away()) { TArray<ACallowayFighter*> Here; Here.Add(Boss); City->Homes->StepCopy(DeltaSeconds, Here); } const bool bStool = bSeated && RoomSeat.Halt == Rm::EHalt::Hocker;
	if (bSeated && RoomSeat.Halt == Rm::EHalt::Sitz && (RoomGo == 0 || RoomGo == 4)) Boss->SetActorLocation(RoomPoint(Rm::Voran(RoomSeat.Ort, RoomSeat.Blick, Rm::kVorSitz * (1.f - Boss->Seated())), kStehen)); // die Fuesse bleiben stehen, der Koerper sinkt zurueck
	if (bStool) { FVector P = Boss->GetActorLocation(); P.Z = RoomBase().Z + kStehen + Rm::kHocker * Boss->Seated(); Boss->SetActorLocation(P); }
	if (bSeated && RoomThen == ECallowayRoomAct::Bett && RoomGo == 0 && Boss->Seated() > .97f) GoHouse(ECallowayHouse::Schlaf);
	// Spielt gleich eine Szene, in der er schlaeft, fallen ihm hier schon die Augen zu (allein oben: UpdateCompany)
	if (const calloway::FGame& G = Game(); bSeated && bUp && InStory() && G.Step().Kind == calloway::EStep::Sit && G.TimeLeft < 9.f && static_cast<size_t>(G.StepIndex) + 1 < G.Mission().Steps.size())
		if (const calloway::FStep& Next = G.Mission().Steps[static_cast<size_t>(G.StepIndex) + 1]; Next.Kind == calloway::EStep::Film) if (const calloway::film::FFilm* F = calloway::film::Film(Next.Who); F && calloway::film::Schlaeft(*F)) Boss->Act(G.TimeLeft < 4.8f ? "schlaeft" : "muede");
	if (Ui == ECallowayUi::Play && RoomGo == 0 && !bSeated && !bFadeOut)
	{
		Boss->Act("wacht"); // wer aufsteht, ist wach
		if (!Away() && LastDoor == Rm::Reiher() && RoomName() == "Bar" && Rm::Hinauf(Me)) GoHouse(ECallowayHouse::Hoch);
		else if (Rm::InTuer(RoomName(), Me) && FVector::DotProduct(Boss->GetVelocity(), FVector(Rm::Hinaus(RoomName()).X, Rm::Hinaus(RoomName()).Y, 0)) > 20.0 && (Away() || !RoomStory())) GoHouse(Away() && !bOwnRoom ? ECallowayHouse::Runter : ECallowayHouse::Raus);
	}
	if (bFadeOut && FadeRide == FadeHouse && !bSeated && RoomGo == 0 && !Rm::AnHinter(RoomName(), Me)) { const Rm::FOrt Out = Rm::Hinaus(RoomName()); if (RoomTo == ECallowayHouse::Raus) Boss->AddMovementInput(FVector(Out.X, Out.Y, 0) * .5f); else if (!Rm::ImHaus(RoomName())) Boss->AddMovementInput(FVector(RoomTo == ECallowayHouse::Hoch ? -.5 : .5, 0, 0)); } // geht im Dunkeln noch einen Schritt
	// Wer hier wartet, steht auf dem Boden, egal was ihn vorher bewegt hat
	const auto Ground = [this](ACallowayFighter& W, const Rm::FPlatz& At) { FVector P = W.GetActorLocation(); const double Want = RoomAt.Z + kStehen + (At.Halt == Rm::EHalt::Hocker && W.HasFigure() ? Rm::kHocker : 0.f); if (W.GetCharacterMovement()->MovementMode != MOVE_None) W.GetCharacterMovement()->DisableMovement(); if (FMath::Abs(P.Z - Want) > .5) { P.Z = Want; W.SetActorLocation(P); } };
	if (Partner && !bVisit) Ground(*Partner, HostAt);
	// Die anderen: zueinander schauen, zu Lucian, wenn er nah vorbeikommt, ab und zu eine Geste
	static const char* const Gesten[] = {"arme_runter", "hand", "beide", "kinn", "arme_runter", "gefaltet", "achseln", "manschette"}; static const char* const Mienen[] = {"ruhig", "laecheln", "schmunzeln", "ernst", "schraeg", "gerade"};
	for (int32 I = 0; I < RoomGuests.Num(); ++I)
	{
		FRoomGuest& X = RoomGuests[I]; ACallowayFighter* W = X.Who.Get(); if (!W || IsThird(W)) continue; Ground(*W, X.At);
		if (Now > X.Next) { X.Next = Now + FMath::FRandRange(4.f, 11.f); W->Act(Gesten[FMath::RandRange(0, X.At.Halt == Rm::EHalt::Steht ? 7 : 5)]); W->Act(Mienen[FMath::RandRange(0, 5)]); }
		if (X.At.Halt == Rm::EHalt::Stuhl) continue; // der Stuhl dreht sich nicht mit
		float Look = X.At.Blick; if (!Away() && Ui == ECallowayUi::Play && Rm::Weite(Me, X.At.Ort) < 190.f) Look = Rm::Richtung(X.At.Ort, Me);
		else { float Near = 215.f; for (const FRoomGuest& Y : RoomGuests) if (&Y != &X && Y.Who.IsValid()) if (const float D = Rm::Weite(X.At.Ort, Y.At.Ort); D < Near) { Near = D; Look = Rm::Richtung(X.At.Ort, Y.At.Ort); } }
		if (X.At.Halt == Rm::EHalt::Hocker) Look = X.At.Blick + FMath::Clamp(Rm::Drehung(X.At.Blick, Look), -75.f, 75.f);
		TurnTo(*W, Look, DeltaSeconds);
	}
	if (Partner && !bVisit && !Away() && Ui == ECallowayUi::Play && HostAt.Halt == Rm::EHalt::Steht) TurnTo(*Partner, Rm::Weite(Me, HostAt.Ort) < 330.f ? Rm::Richtung(HostAt.Ort, Me) : HostAt.Blick, DeltaSeconds);
}
void ACallowayMode::TurnTo(ACallowayFighter& Who, float Yaw, float DeltaSeconds) const { Who.SetActorRotation(FMath::RInterpTo(Who.GetActorRotation(), FRotator(0, Yaw, 0), DeltaSeconds, 2.6f)); }

// ---------------------------------------------------------------- Kamera
/** Naeher dran als draussen. Der Arm wird so weit gekuerzt, dass die Kamera immer vor der Wand bleibt. */
void ACallowayMode::RoomCamera(float DeltaSeconds)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || Ui == ECallowayUi::Phone) return;
	const FVector P = Boss->GetActorLocation() - RoomBase(); const FRotator Look = PC->GetControlRotation(); USpringArmComponent* Pole = Boss->Arm;
	const Rm::FArm A = Rm::Arm(RoomTall, RoomName(), {static_cast<float>(P.X), static_cast<float>(P.Y), static_cast<float>(P.Z)}, static_cast<float>(Look.Yaw), FMath::ClampAngle(Look.Pitch, -89.f, 89.f), 205.f, 48.f, 46.f);
	// Heran schnell, zurueck in Ruhe, nie mit einem Sprung
	const auto Glide = [DeltaSeconds](double Is, float Want, float Back) { return FMath::FInterpTo(static_cast<float>(Is), Want, DeltaSeconds, Want < Is ? 22.f : Back); };
	Pole->bEnableCameraLag = false; Pole->TargetArmLength = Glide(Pole->TargetArmLength, A.Lang, 5.f);
	Pole->SocketOffset = FVector(0, Glide(Pole->SocketOffset.Y, A.Seite, 6.f), Glide(Pole->SocketOffset.Z, A.Hoch, 6.f)); Boss->Camera->SetFieldOfView(80.f);
}
/** Haelt die Filmkamera im Zimmer. */
FVector ACallowayMode::KeepInside(const FVector& Eye) const
{
	const FVector P = Eye - RoomBase(); const Rm::FPunkt Q = Rm::Halte(RoomTall, RoomName(), {static_cast<float>(P.X), static_cast<float>(P.Y), static_cast<float>(P.Z)}); return RoomBase() + FVector(Q.X, Q.Y, Q.Z);
}
FVector ACallowayMode::OverCounter(const FVector& Eye, const FVector& Target) const
{
	const FVector P = Eye - RoomBase(), T = Target - RoomBase(); const auto Spot = [](const FVector& V) { return Rm::FPunkt{static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z)}; };
	return FVector(Eye.X, Eye.Y, RoomBase().Z + Rm::Blickhoehe(RoomLow, Spot(P), Spot(T)));
}
/** Lucian sitzt und schaut vor sich hin: am Tisch das ganze Zimmer, sonst nah und ruhig von schraeg vorn. */
void ACallowayMode::FrameSeat(float DeltaSeconds)
{
	if (FrameTalker()) return;
	ShotKey = 5; if (!Away() && RoomArt() < 2) { FrameRoom(DeltaSeconds); return; }
	RoomYaw = FMath::FInterpTo(RoomYaw, RoomLook, DeltaSeconds, 4.f); const float Now = GetWorld()->GetTimeSeconds(); const FVector Head = Boss->HeadPoint(), Way = FRotator(0, RoomSeat.Blick + 30.f + RoomYaw * 1.4f + 4.f * FMath::Sin(Now * .1f), 0).Vector();
	Shot(Head + Way * 235.f + FVector(0, 0, 14), Head - FVector(0, 0, 24), 50.f, Boss);
}
/** Spricht einer der anderen im Zimmer, schaut die Kamera zu ihm hinueber. */
bool ACallowayMode::FrameGuest()
{
	const ACallowayFighter* Who = SpeakerHere(); if (bChoosing || !Who || Who == Boss || Who == Partner) return false;
	const FVector Head = Who->HeadPoint(), Way = (Boss->GetActorLocation() - Who->GetActorLocation()).GetSafeNormal2D(), Side(-Way.Y, Way.X, 0); Shot(Head + Way * 165.f + Side * 40.f + FVector(0, 0, 3), Head - FVector(0, 0, 9), 35.f, Who); return true;
}
/** Kein harter Schnitt: Die Filmkamera faehrt aus dem letzten Bild heraus an ihren Platz, drinnen auch von Satz zu Satz. */
void ACallowayMode::EaseShot(FVector& Eye, FVector& On, float& Fov)
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bFresh = Now - ShotAt > .12f, bTurn = bStay && ShotKey != EaseKey; ShotAt = Now; EaseKey = ShotKey;
	if (bFresh || bTurn)
	{
		const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); EaseFrom = Now; EaseLong = !Cam || bPhotos || Ui == ECallowayUi::Menu || FadeAlpha > .5f ? 0.f : bFresh ? .95f : .8f;
		if (Cam) { EaseEye = Cam->GetCameraLocation(); EaseOn = EaseEye + Cam->GetCameraRotation().Vector() * FVector::Dist(Eye, On); EaseFov = Cam->GetFOVAngle(); }
	}
	if (EaseLong <= 0.f || Now >= EaseFrom + EaseLong || FVector::Dist(EaseEye, Eye) > 1500.0) return;
	const float T = (Now - EaseFrom) / EaseLong, K = T * T * (3.f - 2.f * T); Eye = FMath::Lerp(EaseEye, Eye, K); On = FMath::Lerp(EaseOn, On, K); Fov = FMath::Lerp(EaseFov, Fov, K);
}

// ---------------------------------------------------------------- Steuerung
void ACallowayPlayer::Roam(ACallowayMode& Mode, ACallowayFighter& Boss, float DeltaTime)
{
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Down = [this, &O](ECallowayKey A) { return IsInputKeyDown(O.Key(A)) ? 1.f : 0.f; }; const auto Pad = [this](const FKey& K) { const float V = GetInputAnalogKeyState(K); return FMath::Abs(V) < .2f ? 0.f : V; };
	float DX = 0.f, DY = 0.f; MouseMove(DX, DY); FRotator Look = GetControlRotation(); Look.Yaw += DX * 1.3f + Pad(EKeys::Gamepad_RightX) * 150.f * DeltaTime; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * 1.3f + Pad(EKeys::Gamepad_RightY) * 100.f * DeltaTime, -55.f, 45.f); SetControlRotation(Look);
	if (Mode.Fade() > .5f) return;
	const FVector Wish = FRotator(0, Look.Yaw, 0).RotateVector(FVector(Down(ECallowayKey::Forward) - Down(ECallowayKey::Back) + Pad(EKeys::Gamepad_LeftY), Down(ECallowayKey::Right) - Down(ECallowayKey::Left) + Pad(EKeys::Gamepad_LeftX), 0)).GetClampedToMaxSize(1.f);
	UCharacterMovementComponent* Move = Boss.GetCharacterMovement(); Move->bOrientRotationToMovement = true; Move->MaxWalkSpeed = IsInputKeyDown(O.Key(ECallowayKey::Run)) || IsInputKeyDown(EKeys::Gamepad_LeftThumbstick) ? 340.f : 215.f; Boss.AddMovementInput(Wish); Zoom = Haste = 0.f;
}
