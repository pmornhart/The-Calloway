// THE CALLOWAY - Offene Stadt: Waffen, Laeden, Wagen, Kleidung, Verstecke, Polizei und Zufallsereignisse.
// Grundsatz: Nichts hier aendert BossStats, EnemyStats, GuardStats oder EnemyCount. Es bleibt ueberall gleich einfach.
#include "CallowayCore.h"
#include "CallowayLaden.h"
#include "CallowayLage.h"
#include <algorithm>
#include <cmath>
#include <istream>
#include <ostream>

namespace calloway
{
template <class T> static int IndexOf(const std::vector<T>& In, const std::string& Id) { for (size_t I = 0; I < In.size(); ++I) if (In[I].Id == Id) return static_cast<int>(I); return -1; }
int FindGood(const std::string& Id) { return IndexOf(Goods(), Id); }
int FindShop(const std::string& Id) { return IndexOf(Shops(), Id); }
int FindWeapon(const std::string& Id) { return IndexOf(Weapons(), Id); }
int FindCar(const std::string& Id) { return IndexOf(Cars(), Id); }
int FindHideout(const std::string& Id) { return IndexOf(Hideouts(), Id); }
/** Einen Schritt vor der Vorderwand. Laeden stehen rechts neben dem Haupteingang, Verstecke links. In schmalen Haeusern ist der Laden das ganze Erdgeschoss: Der Raum reicht links weiter als rechts, deshalb sitzt die Tuer etwas neben der Mitte. */
FPoint ShopDoor(int I)
{
	const FShop& S = Shops()[static_cast<size_t>(I)]; const FPoint T = Vordertuer(S.CellX, S.CellY); if (Friedhof(S.CellX, S.CellY)) { const FPoint C = Feldmitte(S.CellX, S.CellY); return {C.X + 22.5f, C.Y - 20.4f}; } // eigenes Haeuschen
	const float W = Feldhaus(S.CellX, S.CellY, 0.f).W * .01f; const bool bRaum = laden::Begehbar(S.Kind); return {T.X + (S.Location >= 0 && W > 19.f ? std::min(W * .5f - (bRaum ? 3.8f : 1.9f), 9.f) : bRaum ? .8f : 0.f), T.Y - .9f};
}
FPoint HideoutDoor(int I) { const FLocation& L = Locations()[static_cast<size_t>(Hideouts()[static_cast<size_t>(I)].Location)]; const FPoint T = Vordertuer(L.CellX, L.CellY); return {T.X - std::min(Feldhaus(L.CellX, L.CellY, 0.f).W * .005f - 1.4f, 9.f), T.Y - .9f}; }

// --- Besitz und Laeden ---
/** Wird nicht nur einmal gekauft: Munition und Lack, dazu Essen und Dienste ohne Dauerwirkung. */
static bool IsOnce(const FGood& G) { return G.Kind == EGood::Waffe || G.Kind == EGood::Wagen || G.Kind == EGood::Anzug || G.Kind == EGood::Hut || G.Kind == EGood::Schuhe || G.Kind == EGood::Schmuck; }
static bool IsFlower(const FGood& G) { return G.Id == "veilchen" || G.Id == "rosen" || G.Id == "orchidee"; }
static int WearSlot(EGood K) { return K == EGood::Anzug ? 0 : K == EGood::Hut ? 1 : K == EGood::Schuhe ? 2 : -1; }
static bool Fighting(EStep K) { return K == EStep::Fight || K == EStep::Defend || K == EStep::Chase; }

bool FGame::Owns(const std::string& Id) const { return Id == "pistole" || (Id == "halden6" && !Flags.count(kPoor)) || Id == "reiher" || Owned.count(Id) != 0; }
bool FGame::ShopOpen(int S) const { return S >= 0 && S < static_cast<int>(Shops().size()) && !Fighting(Step().Kind) && Wanted() < 2; }
int FGame::Price(int S, int G) const
{
	const FShop& X = Shops()[static_cast<size_t>(S)]; const int P = Goods()[static_cast<size_t>(G)].Price;
	return OwnsDistrict(DistrictAt(X.CellX, X.CellY)) ? std::max(1, P * 4 / 5) : P;
}
bool FGame::CanBuy(int S, int I) const
{
	if (!ShopOpen(S) || I < 0 || I >= static_cast<int>(Goods().size())) return false;
	const std::vector<int>& Has = Shops()[static_cast<size_t>(S)].Goods; if (std::find(Has.begin(), Has.end(), I) == Has.end()) return false;
	const FGood& G = Goods()[static_cast<size_t>(I)];
	if (IsOnce(G) && Owns(G.Id)) return false;
	if (IsFlower(G) && Tried.count(G.Id)) return false;
	if (G.Id == "stadtplan" && Tried.count(G.Id)) return false;
	if (G.Kind == EGood::Lack && CarColor() == G.Color) return false;
	if (G.Kind == EGood::Munition) { const auto A = Ammo.find(G.Ref); if (!Owns(G.Ref) || (A != Ammo.end() && A->second >= Weapons()[static_cast<size_t>(FindWeapon(G.Ref))].MaxAmmo)) return false; }
	return Money >= Price(S, I);
}
bool FGame::BuyCar(int S, int I, int Color)
{
	if (I < 0 || I >= static_cast<int>(Goods().size()) || Goods()[static_cast<size_t>(I)].Kind != EGood::Wagen || !Buy(S, I)) return false;
	if (Color != CarType().Color) Paint[Car] = Color;
	return true;
}
bool FGame::Buy(int S, int I)
{
	if (!CanBuy(S, I) || !Pay(Price(S, I))) return false;
	const FGood& G = Goods()[static_cast<size_t>(I)];
	if (IsOnce(G)) { Owned.insert(G.Id); Respect += G.Kind == EGood::Wagen ? 2 * G.Style : G.Style; }
	switch (G.Kind)
	{
	case EGood::Waffe: case EGood::Munition:
	{
		const FWeapon& W = Weapons()[static_cast<size_t>(FindWeapon(G.Ref))]; int& A = Ammo[W.Id]; A = std::min(W.MaxAmmo, A + W.Pack);
		if (G.Kind == EGood::Waffe) for (int K = 1; K < kCarry; ++K) if (Carry[K].empty()) { Carry[K] = W.Id; break; }
		FillMags(); break;
	}
	case EGood::Anzug: case EGood::Hut: case EGood::Schuhe: Worn[WearSlot(G.Kind)] = G.Id; ShakeOff(); break;
	case EGood::Wagen: Car = G.Id; ShakeOff(); break;
	case EGood::Lack: Paint[Car] = G.Color; ShakeOff(); break;
	case EGood::Schmuck: break; // zaehlt nur als Ansehen, oben schon gutgeschrieben
	case EGood::Essen: Tried.insert(G.Id); break;
	case EGood::Dienst:
		if (IsFlower(G)) Falk = std::min(100, Falk + 3);
		if (G.Id == "rasur") ShakeOff();
		if (G.Id == "zeitung")
		{
			const int D = DistrictAt(Shops()[static_cast<size_t>(S)].CellX, Shops()[static_cast<size_t>(S)].CellY); PageHint = -1;
			for (int K = 0; K < kPages && PageHint < 0; ++K) { const int P = (D * kPagesPerDistrict + K) % kPages; if (!Pages.count(P)) PageHint = P; }
			Notices.push_back({"Kleinanzeigen, Seite vier", PageHint < 0 ? "Du hast schon alle Seiten gefunden." : "Auf der Karte ist jetzt eine Buchseite markiert."});
		}
		Tried.insert(G.Id); break;
	}
	return true;
}
bool FGame::VisitShop(int S) { return Tried.insert("besuch_" + Shops()[static_cast<size_t>(S)].Id).second; }
float FGame::Collection() const
{
	int Have = 0, All = 0; const auto Count = [&](bool b) { ++All; Have += b; };
	for (const FGood& G : Goods()) if (G.Kind != EGood::Munition && G.Kind != EGood::Lack) Count(IsOnce(G) ? Owns(G.Id) : Tried.count(G.Id) != 0);
	for (const FHideout& H : Hideouts()) Count(Owns(H.Id));
	for (const FEventType& E : EventTypes()) Count(Owns("ereignis_" + E.Id));
	return 100.f * static_cast<float>(Have) / static_cast<float>(All);
}
int FGame::Style() const { int R = CarType().Style; for (const std::string& W : Worn) if (const int G = FindGood(W); G >= 0) R += Goods()[static_cast<size_t>(G)].Style; return R; }
bool FGame::Wear(int Slot, const std::string& Id)
{
	if (Slot < 0 || Slot > 2 || Worn[Slot] == Id) return false;
	if (!Id.empty()) { const int G = FindGood(Id); if (G < 0 || WearSlot(Goods()[static_cast<size_t>(G)].Kind) != Slot || !Owns(Id)) return false; }
	Worn[Slot] = Id; ShakeOff(); return true;
}
bool FGame::SelectCar(const std::string& Id) { if (Id == Car || FindCar(Id) < 0 || !Owns(Id)) return false; Car = Id; ShakeOff(); return true; }
const FCarType& FGame::CarType() const { return Cars()[static_cast<size_t>(std::max(0, FindCar(Car)))]; }
int FGame::CarColor() const { const auto P = Paint.find(Car); return P == Paint.end() ? CarType().Color : P->second; }
int FGame::HideoutCost(int I) const
{
	if (I < 0 || I >= static_cast<int>(Hideouts().size())) return 0;
	const FHideout& H = Hideouts()[static_cast<size_t>(I)]; return Owns(H.Id) || !Businesses.count(H.Location) ? 0 : H.Price;
}
bool FGame::BuyHideout(int I) { if (!Pay(HideoutCost(I))) return false; Owned.insert(Hideouts()[static_cast<size_t>(I)].Id); return true; }
bool FGame::EnterHideout(int I)
{
	if (I < 0 || I >= static_cast<int>(Hideouts().size()) || !Owns(Hideouts()[static_cast<size_t>(I)].Id) || Fighting(Step().Kind)) return false;
	Home = Hideouts()[static_cast<size_t>(I)].Id; if (!bSeenLast) { Heat = 0.f; bCooled = false; }
	return true;
}

// --- Waffen ---
const FWeapon& FGame::Gun() const { return Weapons()[static_cast<size_t>(std::max(0, FindWeapon(Carry[Hand])))]; }
FFighterStats FGame::ShotStats() const { const FWeapon& W = Gun(); return {BossStats().Health, EnemyStats().Health / static_cast<float>(W.Hits) * 1.001f, static_cast<float>(W.IntervalMs) / 1000.f}; }
int FGame::AmmoLeft() const { if (Hand == 0) return -1; const auto A = Ammo.find(Carry[Hand]); return A == Ammo.end() ? 0 : std::max(0, A->second - Mag[Hand]); }
/** Ammo zaehlt alles, auch was im Magazin steckt. So geht beim Speichern nichts verloren. */
void FGame::FillMags()
{
	for (int K = 0; K < kCarry; ++K)
	{
		const int W = FindWeapon(Carry[K]); if (W < 0) { Mag[K] = 0; continue; }
		const int Size = Weapons()[static_cast<size_t>(W)].Magazine; if (K == 0) Mag[K] = Size; else { const auto A = Ammo.find(Carry[K]); Mag[K] = std::min(Size, A == Ammo.end() ? 0 : A->second); }
	}
	ReloadTime = 0.f;
}
bool FGame::OnShot(bool bPoliceNear, bool bKnown)
{
	if (!CanShoot()) return false;
	--Mag[Hand]; if (Hand > 0) --Ammo[Carry[Hand]];
	const bool bLoud = Gun().Noise > 0 && ShotQuiet <= 0.f; if (bLoud) { ShotQuiet = 1.5f; if (bKnown) OnCrime(bPoliceNear ? ECrime::SchussNaheStreife : ECrime::Schuss); }
	if (Mag[Hand] > 0) return bLoud;
	if (AmmoLeft() == 0) { Hand = 0; if (Mag[0] > 0) return bLoud; }   // leer: zurueck zur Pistole, nie wehrlos
	ReloadTime = static_cast<float>(Gun().ReloadMs) / 1000.f; return bLoud;
}
bool FGame::Reload()
{
	if (ReloadTime > 0.f || Mag[Hand] >= Gun().Magazine || AmmoLeft() == 0) return false;
	ReloadTime = static_cast<float>(Gun().ReloadMs) / 1000.f; return true;
}
bool FGame::NextGun()
{
	for (int K = 1; K < kCarry; ++K)
	{
		const int To = (Hand + K) % kCarry; if (Carry[To].empty()) continue;
		if (To > 0) { const auto A = Ammo.find(Carry[To]); if (A == Ammo.end() || A->second <= 0) continue; }
		Hand = To; ReloadTime = Mag[Hand] > 0 ? 0.f : static_cast<float>(Gun().ReloadMs) / 1000.f; return true;
	}
	return false;
}
void FGame::TickGun(float S)
{
	ShotQuiet = std::max(0.f, ShotQuiet - S);
	if (ReloadTime <= 0.f) return;
	ReloadTime -= S; if (ReloadTime > 0.f) return;
	ReloadTime = 0.f; Mag[Hand] = Hand == 0 ? Gun().Magazine : std::min(Gun().Magazine, Ammo[Carry[Hand]]);
}
bool FGame::SetCarry(int Slot, const std::string& Id)
{
	if (Slot < 1 || Slot >= kCarry || Carry[Slot] == Id || Id == "pistole") return false;
	if (!Id.empty() && (FindWeapon(Id) < 0 || !Owns(Id))) return false;
	for (std::string& C : Carry) if (!Id.empty() && C == Id) C.clear();
	Carry[Slot] = Id; Hand = 0; FillMags(); return true;
}

// --- Polizei ---
int FGame::Wanted() const { return std::min(kMaxWanted, static_cast<int>(std::ceil(Heat / kHeatPerLevel))); }
bool FGame::PoliceOn() const { const EStep K = Step().Kind; return !Fighting(K) && K != EStep::Race && K != EStep::Watch && K != EStep::Sit; }
void FGame::OnCrime(ECrime C) { if (!PoliceOn()) return; Heat = std::min(kMaxWanted * kHeatPerLevel, Heat + static_cast<float>(CrimeHeat(C))); Grace = 5.f; }
/** Umziehen, Rasur, Lack oder Wagenwechsel ohne Zeugen: eine Stufe weniger, einmal je Fahndung. */
void FGame::ShakeOff() { if (Heat <= 0.f || bSeenLast || bCooled) return; bCooled = true; Heat = std::max(0.f, Heat - kHeatPerLevel); if (Heat <= 0.f) bCooled = false; }
bool FGame::OnPolice(float S, bool bSeen, bool bClose)
{
	S = std::clamp(S, 0.f, 1.f); if (!PoliceOn()) bSeen = bClose = false;
	bSeenLast = bSeen; if (Heat <= 0.f) { Caught = 0.f; bCooled = false; return false; }
	if (bSeen) { Heat -= S; Grace = 5.f; } else if (Grace > 0.f) Grace -= S; else Heat -= 10.f * S;
	Heat = std::max(0.f, Heat); Caught = bClose && Heat > 0.f ? Caught + S : 0.f;
	if (Caught < kArrestSeconds) return false;
	Arrest(); return true;
}
void FGame::Arrest()
{
	const int64_t Fine = std::min<int64_t>(Money, BribeCost() / 2); Money -= Fine; Heat = 0.f; Caught = 0.f; bCooled = false;
	Notices.push_back({"Festgenommen und wieder frei", "Geldbu\303\237e: " + std::to_string(Fine) + " Mark"});
}
int FGame::BribeCost() const { return static_cast<int>(static_cast<int64_t>(Wanted()) * (20 + 15 * Rank() * Rank()) * (200 - Falk) / 200); }
bool FGame::CanBribe() const { return Wanted() > 0 && Finished("falk"); }
bool FGame::Bribe() { if (!CanBribe() || !Pay(BribeCost())) return false; Heat = 0.f; bCooled = false; Notices.push_back({"Die Akte ist verschwunden", "Niemand sucht dich mehr."}); return true; }

// --- Zufallsereignisse ---
bool FGame::OnRoam(float S, bool bDriving, int Near)
{
	S = std::clamp(S, 0.f, 1.f); if (Near >= 0 && Near < kLocations) NearPlace = Near;
	// Unterwegs sein heisst Betrieb. Wer herumsteht oder zwischen zwei Ecken pendelt, verdient nichts.
	if (Near >= 0 && Near < kLocations && std::find(std::begin(LastPlace), std::end(LastPlace), Near) == std::end(LastPlace)) { if (LastPlace[2] >= 0) Work(.3f); LastPlace[0] = LastPlace[1]; LastPlace[1] = LastPlace[2]; LastPlace[2] = Near; }
	const EStep K = Step().Kind; const bool bFree = Active == -1 && !InPast() && K == EStep::Free && Wanted() == 0 && !Quiet;
	if (OfferLeft > 0.f) { OfferLeft -= S; if (!bFree || OfferLeft <= 0.f) DropOffer(); return false; }
	if (!bFree || !bDriving || bErrand) return false;
	RoamClock += S;
	if (RoamClock < static_cast<float>((150 + (Events * 37 + Declined * 11) % 91) * (1 << std::min(Declined, 2)))) return false;
	RoamClock = 0.f; OfferLeft = kOfferSeconds; return true;
}
void FGame::DropOffer() { OfferLeft = 0.f; Declined = std::min(Declined + 1, 1000); }
bool FGame::AcceptOffer()
{
	if (!Offered() || Active != -1) return false;
	OfferLeft = 0.f; Declined = 0;
	const std::vector<FEventType>& All = EventTypes(); int Sum = 0; for (const FEventType& E : All) Sum += E.Weight;
	int Pick = Events * 3 % Sum; EventType = 0; while (Pick >= All[static_cast<size_t>(EventType)].Weight) Pick -= All[static_cast<size_t>(EventType++)].Weight;
	if (All[static_cast<size_t>(EventType)].Id == "ueberfall" && Businesses.empty()) ++EventType;
	const FEventType& E = All[static_cast<size_t>(EventType)];
	const auto Far = [&](int From, int Not) { for (int I = 0; I < kLocations; ++I) { const int L = (Events * 31 + I * 7) % kLocations; const float M = RouteMeters(From, L); if (L != Not && M >= 600.f && M <= 1200.f) return L; } return (From + 7) % kLocations; };
	const int Own = Businesses.empty() ? NearPlace : std::next(Businesses.begin(), (Events * 23 + 7) % static_cast<int>(Businesses.size()))->first, F1 = Far(NearPlace, NearPlace), F2 = Far(F1, NearPlace);
	const std::vector<FLine>& Call = E.Calls[static_cast<size_t>(Events) / 4 % E.Calls.size()];
	Event = FMission{"ereignis_" + E.Id, E.Title, Call.front().Text, 0, E.Money + E.PerRank * Rank() * Rank(), E.Respect, {}, {}, {}, "", 0, 2, -1, "", "", -1};
	Event.Steps = FillSteps(E.Steps, {{-2, Own}, {-3, NearPlace}, {-4, F1}, {-5, F2}}, Events % 3);
	FStep Ring; Ring.Kind = EStep::Call; Ring.Who = Call.front().Who; Ring.Lines = Call; Event.Steps.insert(Event.Steps.begin(), Ring);
	++Events; Switch(-3, 0); return true;
}

// --- Speichern ---
void FGame::SaveCity(std::ostream& O) const
{
	const auto Dash = [](const std::string& S) { return S.empty() ? std::string("-") : S; };
	O << "STADT " << Home << ' ' << Car << ' ' << Events << ' ' << Declined << ' ' << Quiet << '\n';
	for (const auto* L : {&Owned, &Tried}) { O << L->size(); for (const std::string& X : *L) O << ' ' << X; O << '\n'; }
	for (const auto* L : {&Ammo, &Paint}) { O << L->size(); for (const auto& X : *L) O << ' ' << X.first << ' ' << X.second; O << '\n'; }
	for (const std::string& C : Carry) O << Dash(C) << ' ';
	O << Hand << '\n';
	O << Dash(Worn[0]) << ' ' << Dash(Worn[1]) << ' ' << Dash(Worn[2]) << '\n';
}
bool FGame::LoadCity(std::istream& I)
{
	std::string W; size_t N = 0; const auto Undash = [](const std::string& S) { return S == "-" ? std::string() : S; };
	if (!(I >> W) || W != "STADT" || !(I >> Home >> Car >> Events >> Declined >> Quiet) || Events < 0 || Events > 1000000 || Declined < 0 || Declined > 1000) return false;
	for (auto* L : {&Owned, &Tried}) { if (!(I >> N) || N > 500) return false; while (N--) { if (!(I >> W)) return false; L->insert(W); } }
	for (auto* L : {&Ammo, &Paint}) { if (!(I >> N) || N > 100) return false; while (N--) { int V = 0; if (!(I >> W >> V) || V < 0 || V > 0xffffff) return false; (*L)[W] = V; } }
	for (std::string& C : Carry) { if (!(I >> C)) return false; C = Undash(C); }
	if (!(I >> Hand) || Hand < 0 || Hand >= kCarry) return false;
	for (std::string& C : Worn) { if (!(I >> C)) return false; C = Undash(C); }
	// Was es nach einem Update nicht mehr gibt oder nicht dazugehoert, faellt still weg. Der Stand bleibt ladbar.
	std::erase_if(Ammo, [&](const auto& A) { return FindWeapon(A.first) <= 0 || !Owns(A.first); }); for (auto& A : Ammo) A.second = std::min(A.second, Weapons()[static_cast<size_t>(FindWeapon(A.first))].MaxAmmo);
	std::erase_if(Paint, [&](const auto& A) { return FindCar(A.first) < 0; });
	Carry[0] = "pistole"; for (int K = 1; K < kCarry; ++K) if (FindWeapon(Carry[K]) <= 0 || !Owns(Carry[K]) || (K == 2 && Carry[2] == Carry[1])) Carry[K].clear();
	for (int K = 0; K < 3; ++K) if (const int G = FindGood(Worn[K]); G < 0 || !Owns(Worn[K]) || WearSlot(Goods()[static_cast<size_t>(G)].Kind) != K) Worn[K].clear();
	if (FindCar(Car) < 0 || !Owns(Car)) Car = Owns("halden6") ? "halden6" : "lastesel";
	FillMags(); if (Mag[Hand] == 0) Hand = 0;
	return true;
}
}
