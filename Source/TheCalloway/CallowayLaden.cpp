// Laeden von innen: baut die Einrichtung, sobald Lucian in die Naehe kommt, macht die Tuer auf, laesst den Inhaber gruessen und verkauft vom Regal.
// Raum, Glasfront und Tuer stehen immer in der Stadt (CallowayCity.cpp), alle Masse und Plaetze stehen in Core/CallowayLaden.h.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayHaeuser.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Core/CallowayLage.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Engine/StaticMesh.h"

namespace
{
	namespace La = calloway::laden; namespace Oh = calloway::orte;
	const FLinearColor TagText(.80f, .72f, .55f), TagGold(1.f, .62f, .16f), TagDim(.30f, .28f, .24f);
	FString MarkText(int32 M) { FString T = FString::FromInt(M); for (int32 I = T.Len() - 3; I > 0; I -= 3) T.InsertAt(I, TEXT(".")); return T + TEXT(" Mark"); }
	const calloway::FShop& ShopAt(int32 I) { return calloway::Shops()[static_cast<size_t>(I)]; }
	const calloway::FGood& GoodAt(int32 I) { return calloway::Goods()[static_cast<size_t>(I)]; }
}

// ---------------------------------------------------------------- Orte
/** Punkt der Stadt im Laden: Ursprung in der Tuer, Y zeigt hinein. */
calloway::laden::FOrt ACallowayMode::InFrame(const FVector& World) const { const FVector P = City->ShopFrame(ShopNow).InverseTransformPosition(World); return {static_cast<float>(P.X), static_cast<float>(P.Y)}; }
FVector ACallowayMode::FromFrame(const calloway::laden::FOrt& At, float Up) const { return City->ShopFrame(ShopNow).TransformPosition(FVector(At.X, At.Y, Up)); }
bool ACallowayMode::InShop() const
{
	if (ShopNow < 0 || !City || !Boss || bDriving || bInRoom) return false;
	const FVector P = City->ShopFrame(ShopNow).InverseTransformPosition(Boss->GetActorLocation()); if (const Oh::FHaus* H = City->OwnHouse(ShopNow)) return P.Z > -60. && P.Z < 700. && Oh::Drin(*H, {static_cast<float>(P.X), static_cast<float>(P.Y)}); return P.Z > -60. && P.Z < 320. && La::Drin({static_cast<float>(P.X), static_cast<float>(P.Y)});
}
FVector ACallowayMode::KeeperPoint(int32 Shop) const { if (const Oh::FHaus* H = City->OwnHouse(Shop); H && H->bTheke) return City->ShopFrame(Shop).TransformPosition(FVector(H->Wirt.X, H->Wirt.Y, 0)); return City->WalkIn(Shop) ? City->ShopFrame(Shop).TransformPosition(FVector(La::kInhaber.X, La::kInhaber.Y, 0)) : ACallowayCity::Off(ACallowayCity::ShopPoint(Shop), FVector(170, 30, 0)); }
/** Naechstes Stueck Weg, wenn eine Glasfront dazwischen liegt: erst zur Tuer, dann hindurch. Sonst das Ziel selbst. */
FVector ACallowayMode::ShopWay(const FVector& From, const FVector& To) const
{
	for (const calloway::FLocation& L : calloway::Locations()) if (calloway::Friedhof(L.CellX, L.CellY) && FMath::Abs(From.Z - To.Z) < 400.)
	{	// Am Friedhof geht es durch das Tor, nicht gegen den Zaun
		const FVector C = ACallowayCity::ToPlan(ACallowayCity::CellCenter(L.CellX, L.CellY)); if (FVector::Dist2D(ACallowayCity::ToPlan(From), C) > 6500.) break;
		const auto In = [&C](const FVector& W) { const FVector P = ACallowayCity::ToPlan(W) - C; return calloway::FPoint{static_cast<float>(P.X / 100.), static_cast<float>(P.Y / 100.)}; };
		const calloway::FPoint B = In(To), N = calloway::FriedhofWeg(In(From), B); if (N.X != B.X || N.Y != B.Y) { const FVector W = ACallowayCity::ToWorld(FVector(C.X + N.X * 100.f, C.Y + N.Y * 100.f, 0)); return FVector(W.X, W.Y, To.Z); } break;
	}
	if (City && City->Homes) if (const FVector W = City->Homes->Way(From, To); !W.Equals(To, 1.)) return W;
	if (ShopNow < 0 || !City || City->OwnHouse(ShopNow) || FMath::Abs(From.Z - To.Z) > 400.) return To;
	const La::FOrt A = InFrame(From), B = InFrame(To); if (!La::Drin(A, -La::kFrontTief) && !La::Drin(B)) return To;
	const La::FOrt W = La::Weg(A, B); FVector Out = FromFrame(W, 0.f); Out.Z = To.Z; return Out;
}
/** Hier wartet Leibwaechter I, solange Lucian im Laden ist. */
FVector ACallowayMode::GuardPost(int32 I) const { if (City->OwnHouse(ShopNow)) return FromFrame({(I % 2 ? 1.f : -1.f) * (190.f + 90.f * static_cast<float>(I / 2)), -170.f}, 0.f); return FromFrame(La::Posten(I), 0.f); }

// ---------------------------------------------------------------- Auf- und Abbau
UStaticMeshComponent* ACallowayMode::ShopThing(UStaticMesh* What, const FTransform& Local)
{
	if (!What || !ShopHost) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(ShopHost); C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(ShopHost->GetRootComponent()); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCullDistance(11500.f);
	C->RegisterComponent(); C->SetWorldTransform(Local * City->ShopFrame(ShopNow)); return C;
}
void ACallowayMode::OpenUpShop(int32 Shop)
{
	CloseUpShop(); ShopNow = Shop; ShopStep = 0; ShopHost = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), City->ShopFrame(Shop).GetLocation(), FRotator::ZeroRotator); if (!ShopHost) { ShopNow = -1; return; }
	ShopHost->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); const Oh::FHaus* Home = City->OwnHouse(Shop); ShopSpots = Home ? Oh::Plaetze(*Home, ShopAt(Shop)) : La::Plaetze(ShopAt(Shop)); ShopWares.Init(nullptr, static_cast<int32>(ShopSpots.size())); ShopTags.Init(nullptr, static_cast<int32>(ShopSpots.size()));
	if (Home) return; // Raum, Licht und Hindernisse stellt das Haus selbst
	// Unsichtbare Koerper zum Dagegenlaufen. Ueber niedrige Moebel schaut die Kamera hinweg.
	for (const La::FKasten& K : La::Hindernisse(ShopAt(Shop).Kind))
	{
		UStaticMeshComponent* C = ShopThing(UCallowayInstance::Shape(TEXT("Cube")), FTransform(FRotator::ZeroRotator, FVector(K.X0 + K.X1, K.Y0 + K.Y1, K.Z0 + K.Z1) * .5, FVector(K.X1 - K.X0, K.Y1 - K.Y0, K.Z1 - K.Z0) / 100.)); if (!C) continue;
		C->SetVisibility(false); C->SetCollisionProfileName(TEXT("BlockAll")); if (K.Z1 < 150.f) C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	// Warmes Licht ohne Schatten, geht mit der Entfernung an
	for (const FVector& At : {FVector(-230, 230, 278), FVector(150, 260, 278), FVector(-240, 560, 278), FVector(110, 640, 272)})
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(ShopHost); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(ShopHost->GetRootComponent()); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 0.f; L->LightColor = FLinearColor(1.f, .76f, .52f).ToFColor(true);
		L->AttenuationRadius = 560.f; L->SourceRadius = 14.f; L->CastShadows = false; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(City->ShopFrame(Shop).TransformPosition(At)); ShopLights.Add(L);
	}
}
void ACallowayMode::CloseUpShop()
{
	if (ShopNow >= 0 && City) City->SwingDoor(ShopNow, 0., 0., false);
	for (ACallowayFighter* X : ShopGuests) if (X) X->Destroy();
	if (ShopHost) ShopHost->Destroy();
	ShopHost = nullptr; ShopWares.Reset(); ShopTags.Reset(); ShopLights.Reset(); ShopGuests.Reset(); GuestAtB.Reset(); ShopSpots.clear(); ShopLines.clear(); ShopNow = ShopPick = -1; ShopLine = ShopStep = 0; ShopLeaf[0] = ShopLeaf[1] = {}; bShopIn = bShopShut = false;
}
/** Vier Stuecke je Bild, damit beim Vorbeifahren nichts ruckelt. false: alles steht. */
bool ACallowayMode::FillShop()
{
	const calloway::FShop& S = ShopAt(ShopNow); const bool bHome = City->OwnHouse(ShopNow) != nullptr; const std::vector<La::FMoebel> Things = bHome ? std::vector<La::FMoebel>() : La::Moebel(S.Kind); const int32 A = static_cast<int32>(Things.size()), N = static_cast<int32>(ShopSpots.size()), All = A + N + (bHome ? 0 : 4); if (ShopStep > All) return false;
	for (int32 K = 0; K < 4 && ShopStep <= All; ++K)
	{
		const int32 I = ShopStep++;
		if (I < A) { const La::FMoebel& M = Things[static_cast<size_t>(I)]; if (UStaticMeshComponent* C = ShopThing(UCallowayInstance::Model(TEXT("SM_Laden_") + FString(UTF8_TO_TCHAR(M.Modell))), FTransform(FRotator(0, M.Dreh, 0), FVector(M.X, M.Y, 0)))) C->SetCastShadow(false); }
		else if (I < A + N) StockUp(I - A);
		else if (I < All) // Schaufenster: vier Stuecke auf den Podesten hinter dem Glas
		{
			const int32 J = I - A - N; int32 Seen = 0; for (const La::FPlatz& P : ShopSpots) { const La::FWare W = La::Ware(GoodAt(P.Gut)); if (W.Modell.empty() || W.Neig != 0.f || GoodAt(P.Gut).Kind == calloway::EGood::Anzug || Seen++ != J) continue; Ware(P.Gut, FTransform(FRotator(0, -90 + (J % 2 ? 18 : -18), 0), FVector(J < 2 ? 148 + J * 105 : -148 - (J - 2) * 105, 46, 47))); break; }
		}
		else { if (!bHome) InviteGuests(); PriceTags(); }
	}
	return true;
}
UStaticMeshComponent* ACallowayMode::Ware(int32 Good, const FTransform& Local)
{
	const calloway::FGood& G = GoodAt(Good); const La::FWare W = La::Ware(G); if (W.Modell.empty()) return nullptr;
	UStaticMeshComponent* C = ShopThing(UCallowayInstance::Model(TEXT("SM_") + UStr(W.Modell)), Local); if (!C) return nullptr;
	C->SetCastShadow(false); if (*W.Fach) if (const int32 Slot = C->GetMaterialIndex(FName(UTF8_TO_TCHAR(W.Fach))); Slot >= 0) if (UMaterialInstanceDynamic* D = C->CreateDynamicMaterialInstance(Slot)) D->SetVectorParameterValue(TEXT("Color"), CallowayRgb(G.Color));
	return C;
}
/** Eine Ware ins Regal, davor ihr Schild mit Name und Preis. */
void ACallowayMode::StockUp(int32 I)
{
	const La::FPlatz& P = ShopSpots[static_cast<size_t>(I)]; const La::FWare W = La::Ware(GoodAt(P.Gut)); const bool bHome = City->OwnHouse(ShopNow) != nullptr; const FVector Out = FRotator(0, P.Blick, 0).Vector(); // Out: zum Kaeufer hin
	const bool bGun = bHome && GoodAt(P.Gut).Kind == calloway::EGood::Waffe; // auf der Theke liegen Waffen auf der Seite, im alten Laden haengen sie an der Wand
	ShopWares[I] = Ware(P.Gut, FTransform(bGun ? FRotator(0, P.Blick + 90.f, 90.f) : FRotator(W.Neig, P.Blick + W.Dreh, 0), FVector(P.X, P.Y, P.Z + (bGun ? 3.f : -W.Tiefer))));
	if (UStaticMeshComponent* Plate = ShopThing(UCallowayInstance::Shape(TEXT("Cube")), FTransform(FRotator(0, P.Blick, 0), FVector(P.SchildX, P.SchildY, P.SchildZ) + Out * .6, FVector(.008, .27, .085)))) { Plate->SetMaterial(0, UCallowayInstance::Material(TEXT("M_Dunkel"))); Plate->SetCastShadow(false); }
	UTextRenderComponent* T = NewObject<UTextRenderComponent>(ShopHost); T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(ShopHost->GetRootComponent()); if (UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"))) T->SetFont(Font);
	T->SetTextMaterial(UCallowayInstance::Material(TEXT("M_NeonSchrift"))); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter); T->SetWorldSize(2.7f); T->SetCullDistance(1600.f); T->RegisterComponent();
	T->SetWorldTransform(FTransform(FRotator(0, P.Blick, 0), FVector(P.SchildX, P.SchildY, P.SchildZ) + Out * 1.3) * City->ShopFrame(ShopNow)); ShopTags[I] = T;
}
/** Preise und Farben der Schilder. Was dir schon gehoert, steht auch so da. */
void ACallowayMode::PriceTags()
{
	const calloway::FGame& G = Game();
	for (int32 I = 0; I < ShopTags.Num(); ++I) if (UTextRenderComponent* T = ShopTags[I])
	{
		const int32 Good = ShopSpots[static_cast<size_t>(I)].Gut; const bool bMine = Mine(Good);
		T->SetText(FText::FromString(UStr(GoodAt(Good).Name) + TEXT("<br>") + (bMine ? FString(TEXT("gehört dir")) : MarkText(G.Price(ShopNow, Good))))); T->SetTextRenderColor((I == ShopPick ? TagGold : bMine ? TagDim : TagText).ToFColor(true));
	}
}
bool ACallowayMode::Mine(int32 Good) const { const calloway::FGood& X = GoodAt(Good); return X.Kind != calloway::EGood::Essen && X.Kind != calloway::EGood::Munition && Game().Owns(X.Id); }

// ---------------------------------------------------------------- Kunden
void ACallowayMode::InviteGuests()
{
	if (Game().InPast() || !Game().ShopOpen(ShopNow) || InCombat()) return;
	const std::vector<La::FGast> All = La::Gaeste(ShopAt(ShopNow).Kind); const int32 Many = FMath::Min(static_cast<int32>(All.size()), Crowd < .6f ? 1 : 2);
	for (int32 I = 0; I < Many; ++I)
	{
		const La::FGast& S = All[static_cast<size_t>(I)]; ACallowayFighter* X = SpawnFighter(FromFrame(S.A, 0.f)); if (!X) continue;
		X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(FMath::RandRange(0, 255)), 70, static_cast<uint8>(FMath::RandRange(25, 90))), false, (ShopNow + I) % 2 == 0, FString::Printf(TEXT("Passant %d"), FMath::RandRange(1, 8)));
		X->SetActorRotation((FromFrame(S.SiehA, 0.f) - FromFrame(S.A, 0.f)).GetSafeNormal2D().Rotation()); X->WalkPace = 115.f; ShopGuests.Add(X); GuestAtB.Add(false);
		if (S.bSitzt) { X->GetCharacterMovement()->DisableMovement(); const FVector At = FromFrame(S.A, 92.f); X->SetActorLocationAndRotation(At, X->GetActorRotation()); X->Stage(true); X->TakeSeat(true); }
		else { X->bWalks = true; X->FollowTarget = FromFrame(S.A, 0.f); }
	}
}
void ACallowayMode::UpdateGuests()
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bFear = InCombat() || Now < PanicUntil; const std::vector<La::FGast> All = La::Gaeste(ShopAt(ShopNow).Kind);
	for (int32 I = ShopGuests.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* X = ShopGuests[I]; const auto Gone = [&] { if (X) X->Destroy(); ShopGuests.RemoveAt(I); GuestAtB.RemoveAt(I); };
		if (!X || X->bDown) { if (X && Now < X->FearUntil) continue; Gone(); continue; }
		if (bFear && !X->bPanic) { X->bPanic = true; X->FearUntil = Now + 25.f; if (X->Seated() > 0.f) { X->CutScene(); X->Stage(false); X->GetCharacterMovement()->SetMovementMode(MOVE_Walking); } X->bWalks = true; X->EndWait(); if (InShop()) Shout(*X, calloway::ERuf::Angst); }
		if (X->bPanic) // hinaus und die Strasse hinunter
		{
			const La::FOrt P = InFrame(X->GetActorLocation()); X->FollowTarget = ShopWay(X->GetActorLocation(), FromFrame({P.X < 0.f ? -2600.f : 2600.f, -190.f}, 0.f)); if (FMath::Abs(P.X) > 1900.f || Now > X->FearUntil) Gone(); continue;
		}
		if (!X->bWalks || X->IsKnockedDown()) continue;
		const La::FGast& S = All[static_cast<size_t>(FMath::Min(I, static_cast<int32>(All.size()) - 1))]; bool& bAtB = GuestAtB[I]; const FVector To = FromFrame(bAtB ? S.B : S.A, 0.f); X->FollowTarget = To; if (X->IsWaiting()) continue;
		if (FVector::Dist2D(X->GetActorLocation(), To) > 24.) continue;
		if (!X->bGreeted) { X->bGreeted = true; X->Greet(FromFrame(bAtB ? S.SiehB : S.SiehA, 0.f), FMath::FRandRange(9.f, 20.f), false); } // schaut sich in Ruhe an, was da steht
		else { X->bGreeted = false; bAtB = !bAtB; }
	}
}

// ---------------------------------------------------------------- Der Inhaber
/** Ein Satz mitten im Laden: Stimme, Mund und Untertitel, das Spiel laeuft weiter. Liefert die Laenge. */
float ACallowayMode::ShopSay(const calloway::FLine& L)
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bBoss = UStr(L.Who) == TEXT("Lucian"); ACallowayFighter* Who = bBoss ? Boss.Get() : Keeper.Get(); if (!Who) return 0.f;
	if (VoicePlayer) VoicePlayer->Stop(); float Long = 1.4f + .058f * static_cast<float>(UStr(L.Text).Len());
	if (bBoss) { if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) { VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel()); Long = V->GetDuration(); } }
	else if (const float Spoken = UCallowayInstance::VoiceAt(Who, L.Voice, 2400.f, 1.f); Spoken > 0.f) Long = Spoken;
	Who->Talk(L.Voice, L.Text, Long); if (ACallowayFighter* Other = bBoss ? Keeper.Get() : Boss.Get()) Other->Listen(Long + 1.f);
	ChatWho = UStr(L.Who); ChatText = UStr(L.Text); ChatUntil = Now + Long + .4f; return Long;
}
void ACallowayMode::UpdateKeeper()
{
	if (!Keeper || KeeperShop != ShopNow || Keeper->bDown) return;
	const float Now = GetWorld()->GetTimeSeconds(); const FVector Home = KeeperPoint(ShopNow), B = Boss->GetActorLocation(); Keeper->bWalks = true; Keeper->WalkPace = 110.f; Keeper->FollowTarget = Home;
	if (FVector::Dist2D(Keeper->GetActorLocation(), Home) < 30. && !Keeper->IsWaiting()) Keeper->Greet(bShopIn || FVector::Dist2D(B, Home) < 1100. ? B : FromFrame({0.f, 0.f}, 0.f), .6f, false);
	// Begruessung beim Hereinkommen, beim ersten Mal mit Antwort, danach ab und zu
	if (ShopLine >= static_cast<int32>(ShopLines.size()) || Ui == ECallowayUi::Talk || Now < ShopTalkNext) return;
	if (!bShopIn || InCombat()) { ShopLines.clear(); ShopLine = 0; return; }
	ShopTalkNext = Now + ShopSay(ShopLines[static_cast<size_t>(ShopLine++)]) + .45f;
}
void ACallowayMode::EnterShop()
{
	calloway::FGame& G = Game(); const float Now = GetWorld()->GetTimeSeconds(); if (InCombat() || !G.ShopOpen(ShopNow) || G.InPast()) return;
	const calloway::FShop& S = ShopAt(ShopNow); bThanked = false; PriceTags(); ShopLines.clear(); ShopLine = 0; ShopTalkNext = Now + .7f; const float* Last = ShopSeen.Find(ShopNow);
	if (G.VisitShop(ShopNow)) { ShopLines = S.Hello; Say(UStr(S.Name) + TEXT("\nSieh dich um. Was du kaufen willst, nimmst du dir vom Regal."), 4.5f); }
	else if ((!Last || Now - *Last > 240.f) && !S.Hello.empty()) ShopLines = {S.Hello.front()};
	else if (Keeper && KeeperShop == ShopNow) Keeper->Greet(Boss->GetActorLocation(), 1.6f, true);
	ShopSeen.Add(ShopNow, Now);
}

// ---------------------------------------------------------------- Einkaufen
/** Soll er sich hier zum Essen oder Ausruhen hinsetzen? */
bool ACallowayMode::EatsHere() const { const float D = TargetMeters(); return Game().Step().Kind == calloway::EStep::Sit && !bInRoom && !bDriving && D >= 0.f && D < 30.f; }
/** Kauft und tut alles, was dazugehoert. Auch fuer das Menue an der Theke. false: Es ging nicht. */
bool ACallowayMode::BuyGood(int32 Shop, int32 Good)
{
	calloway::FGame& G = Game(); if (!G.Buy(Shop, Good)) return false;
	PlanDone(Shop);
	if (GoodAt(Good).Kind == calloway::EGood::Essen)
	{
		Boss->Health = Boss->Stats.Health;
		if (EatsHere()) { Boss->Greet(KeeperPoint(ShopNow), 1.6f, false); Say(TEXT("Das tat gut."), 2.4f); G.SkipSit(); } // auch im Stehen am Tresen gegessen zaehlt
	}
	if (G.PageHint >= 0) SetWaypoint(ACallowayCity::PagePoint(G.PageHint), TEXT("zur Buchseite"));
	const calloway::FShop& S = ShopAt(Shop); if (!bThanked && !S.Thanks.empty()) { bThanked = true; if (Shop == ShopNow && bShopIn && Ui == ECallowayUi::Play) { ShopLines = {S.Thanks.front()}; ShopLine = 0; ShopTalkNext = GetWorld()->GetTimeSeconds() + .5f; } else Mutter(S.Thanks.front()); }
	SyncCar(); SyncOutfit(); if (Shop == ShopNow) PriceTags(); return true;
}
/** Warum diese Ware gerade nicht geht, leer: Sie geht. */
FString ACallowayMode::WhyNot(int32 Shop, int32 Good) const
{
	const calloway::FGame& G = Game(); if (G.CanBuy(Shop, Good)) return FString();
	const calloway::FGood& X = GoodAt(Good); if (!G.ShopOpen(Shop)) return TEXT("Nicht jetzt."); if (Mine(Good)) return TEXT("Das gehört dir schon.");
	if (X.Kind == calloway::EGood::Munition && !G.Owns(X.Ref)) return TEXT("Dafür fehlt dir die Waffe."); if (G.Money < G.Price(Shop, Good)) return TEXT("Dafür reicht dein Geld nicht."); return X.Kind == calloway::EGood::Munition ? TEXT("Mehr kannst du nicht tragen.") : TEXT("Davon hast du schon genug.");
}
bool ACallowayMode::AtTill() const { const La::FOrt P = InFrame(Boss->GetActorLocation()); const Oh::FHaus* H = City->OwnHouse(ShopNow); return H ? Oh::AnTheke(*H, P) : La::AnTheke(P); }
bool ACallowayMode::ShopServes() const { return bShopIn && Ui == ECallowayUi::Play && !InCombat() && !Boss->bDown && !Game().InPast() && Game().ShopOpen(ShopNow); }
bool ACallowayMode::ShopAct()
{
	if (!ShopServes()) return false;
	if (ShopPick >= 0)
	{
		const int32 Good = ShopSpots[static_cast<size_t>(ShopPick)].Gut; if (const FString Why = WhyNot(ShopNow, Good); !Why.IsEmpty()) { Say(Why, 2.2f); Blip(TEXT("Tippen")); return true; }
		const int32 Cost = Game().Price(ShopNow, Good); if (!BuyGood(ShopNow, Good)) return true;
		UCallowayInstance::SoundAt(Boss, TEXT("Kasse"), KeeperPoint(ShopNow) + FVector(0, 0, 110), .8f, 1800.f); Say(UStr(GoodAt(Good).Name) + TEXT("\n") + MarkText(Cost), 2.6f); return true;
	}
	if (AtTill()) { ShopLines.clear(); ShopLine = 0; OpenPlace(ShopNow, -1); return true; }
	return false;
}
FString ACallowayMode::ShopHint() const
{
	if (!ShopServes()) return FString();
	const FCallowayOptions& O = UCallowayInstance::Options(); const FString Key = TEXT("[") + O.KeyName(ECallowayKey::Interact) + TEXT("] ");
	if (ShopPick >= 0) { const int32 Good = ShopSpots[static_cast<size_t>(ShopPick)].Gut; const FString Name = UStr(GoodAt(Good).Name), Why = WhyNot(ShopNow, Good); return Why.IsEmpty() ? Key + Name + TEXT(" kaufen, ") + MarkText(Game().Price(ShopNow, Good)) : Name + TEXT(". ") + Why; }
	return AtTill() ? Key + TEXT("Alles zeigen lassen") : FString();
}

// ---------------------------------------------------------------- Jedes Bild
void ACallowayMode::UpdateShop(float DeltaSeconds)
{
	if (!City || !Boss) return;
	const float Now = GetWorld()->GetTimeSeconds(); const FVector B = View()->GetActorLocation();
	if (Now > NextShop && !bShopIn && !bInRoom)
	{
		NextShop = Now + .3f; int32 Best = -1; double Far = 9000., Old = 1e9;
		for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) if (City->WalkIn(I)) { const double D = FVector::Dist2D(City->ShopFrame(I).GetLocation(), B); if (I == ShopNow) Old = D; if (D < Far) { Far = D; Best = I; } }
		if (Best >= 0 && Best != ShopNow && Far < Old * .75) OpenUpShop(Best); else if (ShopNow >= 0 && Old > 10500.) CloseUpShop();
	}
	const APlayerCameraManager* Eye0 = UGameplayStatics::GetPlayerCameraManager(this, 0); const bool bUnder = City->Homes && Eye0 && !bInRoom && City->Homes->Roofed(Eye0->GetCameraLocation()); const Oh::FHaus* Home = City->OwnHouse(ShopNow);
	if (ShopNow < 0) { City->Shelter(bUnder); return; }
	const bool bBuilds = FillShop(), bIn = InShop(), bLocked = Game().InPast() || !Game().ShopOpen(ShopNow); const La::FOrt Me = InFrame(Boss->GetActorLocation()); const bool bHere = !bDriving && !bInRoom;
	if (bUnder || Home) City->Shelter(bUnder); else if (const APlayerCameraManager* Cam = Eye0) { const FVector C = City->ShopFrame(ShopNow).InverseTransformPosition(Cam->GetCameraLocation()); City->Shelter(C.Z > -50. && C.Z < 340. && La::Drin({static_cast<float>(C.X), static_cast<float>(C.Y)})); }
	const double Metres = FVector::Dist2D(B, City->ShopFrame(ShopNow).GetLocation()); const float Glow = 26.f * FMath::Clamp(static_cast<float>(1.6 - Metres / 5000.), 0.f, 1.f); for (UPointLightComponent* L : ShopLights) if (L && FMath::Abs(L->Intensity - Glow) > .3f) L->SetIntensity(Glow);
	// Tuer: Wer hindurchgeht, drueckt sie auf. Von innen kommt man immer hinaus.
	if (!Home)
	{
	const bool bShut = bLocked && ShopGuests.Num() == 0 && !(bHere && La::Drin(Me, -La::kFrontTief - 34.f)); TArray<ACallowayFighter*> Goers; if (bHere && (!bLocked || La::Drin(Me))) Goers.Add(Boss);
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&ShopGuests, &Officers, &Guards, &Enemies}) for (ACallowayFighter* X : *List) if (X) Goers.Add(X); if (Rider) Goers.Add(Rider);
	const double Was[2] = {ShopLeaf[0].Winkel, ShopLeaf[1].Winkel}; bool bOpens = false, bFalls = false;
	for (int32 I = 0; I < 2; ++I) { ACallowayFighter::SwingLeaf(ShopLeaf[I], City->ShopFrame(ShopNow), FVector(I ? La::kTuerHalb : -La::kTuerHalb, -18, 0), I ? -1. : 1., La::kTuerHalb, Goers, DeltaSeconds, bShut); bOpens |= ShopLeaf[I].bGing && ShopLeaf[1 - I].Winkel == 0.; bFalls |= ShopLeaf[I].bFiel; }
	if (bOpens) UCallowayInstance::SoundAt(Boss, TEXT("Ladentuer"), FromFrame({0.f, 0.f}, 200.f), .8f, 1600.f); if (bFalls) UCallowayInstance::SoundAt(Boss, TEXT("Tuer_zu"), FromFrame({0.f, 0.f}, 110.f), .5f, 1200.f);
	if (Was[0] != ShopLeaf[0].Winkel || Was[1] != ShopLeaf[1].Winkel || bShut != bShopShut) { bShopShut = bShut; City->SwingDoor(ShopNow, ShopLeaf[0].Winkel, ShopLeaf[1].Winkel, bShut); }
	}
	if (bLocked && !bIn && bHere && Now > NextShut && La::TuerAuf(Me, 150.f) && Ui == ECallowayUi::Play) { NextShut = Now + 6.f; Say(Game().InPast() ? TEXT("Geschlossen.") : Game().Wanted() >= 2 ? TEXT("Die Tür bleibt zu, solange die Polizei dich jagt.") : TEXT("Nicht jetzt.")); }
	// Hereinkommen und Hinausgehen
	const bool bNear = !Home || !Home->bTheke || FMath::Square(Me.X - Home->Kunde.X) + FMath::Square(Me.Y - Home->Kunde.Y) < FMath::Square(900.f); // in grossen Haeusern gruesst man erst in der Naehe der Theke
	if (bIn && !bShopIn && bNear && Me.Y > La::kVorn + 34.f) { bShopIn = true; EnterShop(); } else if (!bIn && bShopIn) { bShopIn = false; ShopPick = -1; PriceTags(); }
	UpdateKeeper(); UpdateGuests(); if (bBuilds) return;
	// Die Ware, vor der er steht und auf die er schaut
	int32 Pick = -1; if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && ShopServes()) { const FVector Eye = City->ShopFrame(ShopNow).InverseTransformVectorNoScale(PC->GetControlRotation().Vector()).GetSafeNormal2D(); Pick = La::Naechste(ShopSpots, Me, {static_cast<float>(Eye.X), static_cast<float>(Eye.Y)}); }
	if (Pick != ShopPick) { ShopPick = Pick; PriceTags(); }
	for (int32 I = 0; I < ShopWares.Num(); ++I) if (UStaticMeshComponent* C = ShopWares[I]) // die gewaehlte Ware kommt ein Stueck entgegen
	{
		const La::FPlatz& P = ShopSpots[static_cast<size_t>(I)]; const La::FWare W = La::Ware(GoodAt(P.Gut)); const FVector Rest(P.X, P.Y, P.Z + (Home && GoodAt(P.Gut).Kind == calloway::EGood::Waffe ? 3.f : -W.Tiefer)), Want = Rest + (I == ShopPick ? FRotator(0, P.Blick, 0).Vector() * 5. + FVector(0, 0, 2.5) : FVector::ZeroVector), At = City->ShopFrame(ShopNow).InverseTransformPosition(C->GetComponentLocation());
		if (FVector::Dist(At, Want) > .05) C->SetWorldLocation(City->ShopFrame(ShopNow).TransformPosition(FMath::VInterpTo(At, Want, DeltaSeconds, 9.f)));
	}
}
