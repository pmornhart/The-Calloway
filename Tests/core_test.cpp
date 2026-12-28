// Prueft den Spielkern ohne Unreal (story, welt, stadt, waffe0 bis waffe5, speichern, neustart, balance, zeit, ruhe, strasse, apps, sprueche, runde; ohne Angabe alles): g++ -std=c++20 -ISource/TheCalloway/Core Tests/core_test.cpp Source/TheCalloway/Core/*.cpp
#include "CallowayCore.h"
#include "CallowayKarte.h"
#include "CallowayFilm.h"
#include "CallowayPassant.h"
#include "CallowayLage.h"
#include "CallowayNetz.h"
#include "CallowaySpruch.h"
#include "CallowayRunde.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <random>
#include <sstream>
using namespace calloway;
static int GChecks = 0;
#define PRUEFE(X) do { ++GChecks; if (!(X)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #X); std::exit(1); } } while (0)

// Tempo des simulierten Spielers. Die Werte entsprechen den Konstanten im Unreal-Teil (Auto 22 m/s Spitze, Text 55 ms je Zeichen).
struct FClock
{
	double Speed = 13.0, Drive = 0, Talk = 0, Fight = 0, Other = 0; int At = 0;
	double Hours() const { return (Drive + Talk + Fight + Other) / 3600.0; }
	void Say(const std::vector<FLine>& L) { for (const FLine& X : L) Talk += 1.4 + .055 * static_cast<double>(X.Text.size()); }
	void Go(int To) { if (To != At) Drive += RouteMeters(At, To) / Speed + 8.0; At = To; }
};
static std::mt19937 GRng(4);
static double Fight(const FGame& G, std::mt19937& R, bool& Won, int Base, double* Seconds = nullptr);
static void Shopping(FGame& G);

static void PlayStep(FGame& G, int Choice, FClock* C = nullptr)
{
	if (G.Resting()) PRUEFE(G.EndRest());
	const FStep S = G.Step(); const std::string Mission = G.Mission().Id; const int I = G.StepIndex, J = G.SideJobs; int Guard = 0;
	PRUEFE(!G.Objective().empty()); PRUEFE(S.Kind != EStep::Free);
	if (C)
	{
		// Saetze unter einem anderen Schritt laufen nebenher: Es zaehlt, was laenger dauert
		const bool bAside = S.Kind != EStep::Talk && S.Kind != EStep::Call && S.Kind != EStep::Film; double Spoken = 0; if (bAside) for (const FLine& X : S.Lines) Spoken += 1.4 + .055 * static_cast<double>(X.Text.size());
		const double Whole = C->Talk + C->Drive + C->Other + C->Fight; if (!bAside) C->Say(G.VisibleLines(S.Lines)); else PRUEFE(S.Choices.empty());
		if (!S.Choices.empty()) { C->Talk += 5; C->Say(S.Choices[static_cast<size_t>(Choice) % S.Choices.size()].Reply); }
		switch (S.Kind)
		{
		case EStep::Goto: case EStep::Race: case EStep::Ride: C->Go(S.Location); break;
		case EStep::Enter: C->Other += 6; break;
		case EStep::Sit: C->Other += S.Amount * .5; break;   // die Haelfte steht frueher auf
		case EStep::Fight: { bool W = false; double T = 0; ::Fight(G, GRng, W, S.Amount, &T); C->Fight += std::max(T, 1.1 * G.EnemyCount(S.Amount)) + 5; break; }
		case EStep::Defend: C->Fight += S.Amount; break;
		case EStep::Watch: C->Other += S.Amount + 6; break;
		case EStep::Chase: C->Drive += 35; break;
		case EStep::Collect: C->Other += 5.0 * S.Amount; break;
		default: C->Other += 3; break;
		}
		if (bAside) C->Talk += std::max(0., Spoken - (C->Talk + C->Drive + C->Other + C->Fight - Whole));
	}
	while (G.Mission().Id == Mission && G.StepIndex == I && G.SideJobs == J)
	{
		PRUEFE(++Guard < 5000);
		switch (S.Kind)
		{
		case EStep::Goto: case EStep::Ride: PRUEFE(!G.OnEnter(S.Location) && !G.SkipSit()); PRUEFE(!G.OnArrived((S.Location + 1) % kLocations)); PRUEFE(G.OnArrived(S.Location)); break;
		case EStep::Enter: PRUEFE(!G.OnArrived(S.Location) && !G.OnEnter((S.Location + 1) % kLocations) && !G.Inside()); PRUEFE(G.OnEnter(S.Location)); break;
		case EStep::Sit: PRUEFE(G.TimeLeft > 0.f && !G.OnTalkDone(-1)); if (Guard > 6) PRUEFE(G.SkipSit()); else G.OnTick(1.f); break;
		case EStep::Race: PRUEFE(G.TimeLeft > 30.f); G.OnTick(1.f); if (Guard > 5) PRUEFE(G.OnArrived(S.Location)); break;
		case EStep::Fight: G.OnKill(); break;
		case EStep::Collect: G.OnCollect(); break;
		case EStep::Defend: case EStep::Watch: case EStep::Chase: { const float T = G.TimeLeft; PRUEFE(!G.OnTick(.5f, false)); PRUEFE(G.TimeLeft == T); G.OnTick(.5f); break; }
		case EStep::Film: PRUEFE(!G.OnTalkDone(-1) && !G.OnArrived(0) && !G.OnTick(1.f) && G.OnFilm()); break;
		default: PRUEFE(!G.OnFilm()); PRUEFE(G.OnTalkDone(S.Choices.empty() ? -1 : Choice % static_cast<int>(S.Choices.size())));
		}
	}
	if (G.Resting()) PRUEFE(G.EndRest());   // die Atempause prueft TestCalm
}
/** Spielt den aktuellen Auftrag oder die aktuelle Story-Mission komplett. */
static void PlayMission(FGame& G, int Choice, FClock* C = nullptr) { const std::string Id = G.Mission().Id; const int J = G.SideJobs; while (G.Mission().Id == Id && G.SideJobs == J) PlayStep(G, Choice, C); }
/** Naechster Bezirkskrieg-Auftrag; -1, wenn keiner offen ist. */
static int NextWar(const FGame& G) { for (int J : G.OpenJobs()) if (Jobs()[static_cast<size_t>(J)].Kind == static_cast<int>(EJob::Krieg)) return J; return -1; }
static void ToStoryEnd(FGame& G, const std::function<int(const FStep&)>& Pick)
{
	int Guard = 0;
	while (!G.StoryDone())
	{
		PRUEFE(++Guard < 5000);
		if (G.StoryLocked()) { const int J = NextWar(G); PRUEFE(J >= 0); PRUEFE(G.StartJob(J)); while (G.Active == J) PlayStep(G, 0); }
		else PlayStep(G, Pick(G.Step()));
	}
}
static double Fight(const FGame& G, std::mt19937& R, bool& Won, int Base, double* Seconds)
{
	// Mittelmaessiger Spieler: 45 % Treffer, 1,2 s bis zum naechsten Ziel. Gegner treffen 35 %.
	std::uniform_real_distribution<float> U(0, 1); const auto B = G.BossStats(), E = G.EnemyStats(); float Hp = B.Health; int N = G.EnemyCount(Base); std::vector<float> En(static_cast<size_t>(N), E.Health);
	std::vector<std::pair<float, float>> GT; for (const auto& X : G.Guards) if (X.Active) GT.push_back({0.f, G.GuardStats(X).Damage}); 
	float T = 0, PT = 0; std::vector<float> ET(En.size(), 0); 
	while (T < 300 && Hp > 0 && !En.empty())
	{
		T += .1f; PT += .1f; if (PT >= B.Interval) { PT = 0; if (U(R) < .45f) { En.back() -= B.Damage; if (En.back() <= 0) PT = -1.2f; } }
		size_t K = 0; for (const auto& X : G.Guards) if (X.Active) { GT[K].first += .1f; if (GT[K].first >= G.GuardStats(X).Interval) { GT[K].first = 0; if (!En.empty() && U(R) < .5f) En.front() -= GT[K].second; } ++K; }
		for (size_t I = 0; I < En.size() && I < 5; ++I) { ET[I] += .1f; if (ET[I] >= E.Interval) { ET[I] = 0; if (U(R) < .35f && U(R) < 1.f / static_cast<float>(1 + GT.size())) Hp -= E.Damage; } }
		std::erase_if(En, [](float H) { return H <= 0; });
	}
	if (Seconds) *Seconds = static_cast<double>(T);
	Won = En.empty(); return Hp / B.Health;
}

static void TestStory()
{
	// Jede Kombination der Entscheidungen, die den Verlauf aendern (Merker), mal drei Enden. Der Rest wird zufaellig gewaehlt.
	const std::vector<std::string> Key = {"rocco_lebt", "saal_verhaftet", "morel_partner", "mara_vergeben"}; std::set<std::string> Ends, Asked;
	for (const auto& M : Missions()) for (const auto& S : M.Steps) for (const auto& C : S.Choices) if (!C.Flag.empty()) Asked.insert(C.Flag);
	PRUEFE(Asked.size() == Key.size() + 3);
	for (int Mask = 0; Mask < 16; ++Mask) for (int End = 0; End < 3; ++End)
	{
		FGame G;
		ToStoryEnd(G, [&](const FStep& S) {
			if (S.Choices.size() == 3) return End;
			for (size_t C = 0; C < S.Choices.size(); ++C) for (size_t K = 0; K < Key.size(); ++K) if (S.Choices[C].Flag == Key[K]) return static_cast<int>(Mask >> K & 1 ? C : 1 - C);
			return static_cast<int>(GRng() % 2); });
		for (size_t K = 0; K < Key.size(); ++K) PRUEFE(G.Holds(Key[K]) == (Mask >> K & 1));
		PRUEFE(G.Guards.size() == 2 && G.Money > 0 && G.DistrictsOwned() == kDistricts);
		for (const char* E : {"ende_koenig", "ende_frei", "ende_handel"}) if (G.Flags.count(E)) Ends.insert(E);
	}
	PRUEFE(Ends.size() == 3); std::printf("Story: 48 komplette Durchlaeufe, 3 Enden\n");
}
static void TestWorld()
{
	// Daten: Orte und Seiten liegen im richtigen Bezirk und nie uebereinander
	std::set<std::pair<int, int>> Cells; PRUEFE(static_cast<int>(Locations().size()) == kLocations && static_cast<int>(Districts().size()) == kDistricts);
	for (const auto& L : Locations()) { PRUEFE(Cells.insert({L.CellX, L.CellY}).second); PRUEFE(L.CellX > 0 && L.CellX < kCellsX - 1 && L.CellY > 0 && L.CellY < kCellsY - 1); PRUEFE(DistrictAt(L.CellX, L.CellY) == L.District); }
	for (int I = 0; I < kPages; ++I) { const FPage P = Page(I); PRUEFE(P.District == I / kPagesPerDistrict && netz::Bezirk({P.X, P.Y}) == P.District); for (int J = 0; J < I; ++J) PRUEFE(std::hypot(P.X - Page(J).X, P.Y - Page(J).Y) > 12.f); }
	// Navi: von ueberall kommt man an, jede Teilstrecke liegt auf einer Strasse und Umwege bleiben klein
	const auto OnLine = [](FPoint P) { return netz::Nah(P, 50.f, true).Weit < .3f; }; float Umweg = 0.f;
	std::uniform_real_distribution<float> UX(-2100.f, 2100.f), UY(-1500.f, 1500.f);
	for (int K = 0; K < 6000; ++K)
	{
		const FPoint From{UX(GRng), UY(GRng)}, To = K % 2 ? Doorstep(K / 2 % kLocations) : FPoint{UX(GRng), UY(GRng)}; const auto Way = Route(From, To); float Len = 0;
		PRUEFE(!Way.empty() && Way.size() < 900);
		const FPoint End = NearestRoad(To); PRUEFE(std::fabs(Way.back().X - End.X) + std::fabs(Way.back().Y - End.Y) < .1f);
		for (size_t I = 1; I < Way.size(); ++I) { const FPoint A = Way[I - 1], B = Way[I]; PRUEFE(OnLine(A) && OnLine(B) && OnLine({(A.X + B.X) * .5f, (A.Y + B.Y) * .5f})); Len += std::hypot(A.X - B.X, A.Y - B.Y); }
		const float Luft = std::hypot(Way[0].X - End.X, Way[0].Y - End.Y); Umweg += Len / (Luft + 50.f); PRUEFE(Len <= Luft * 2.2f + 2200.f); // zwischen zwei Bezirken kann eine Bucht oder ein Berg liegen, am weitesten ist es vom Villenhuegel ins Galerieviertel (564 m Luftlinie, 3349 m Weg)
	}
	PRUEFE(Umweg / 6000.f < 1.4f); std::printf("Navi: im Schnitt das %.2f-fache der Luftlinie\n", static_cast<double>(Umweg / 6000.f));
	for (int L = 0; L < kLocations; ++L) { const FPoint D = Lage(Doorstep(L)).Ort, N = NearestRoad(D); PRUEFE(std::hypot(D.X - N.X, D.Y - N.Y) < 16.f); }
	// Zufaelliger Spieler: wechselt staendig, bricht ab, kauft ein. Nie eine Sackgasse, Speichern haelt immer.
	for (int Run = 0; Run < 12; ++Run)
	{
		FGame G; int N = 0;
		while (G.Completion() < 99.99f)
		{
			PRUEFE(++N < 60000); const auto Open = G.OpenJobs(); G.Money += 300; G.HireGuard();
			if (GRng() % 9 == 0) { FGame L; const std::string A = G.Save(); PRUEFE(L.Load(A)); PRUEFE(L.Save() == A); }
			if (GRng() % 25 == 0) { const int A = G.StoryStep, B = G.Active; const std::string Id = B == -1 ? G.Mission().Id : ""; const int St = G.StepIndex; if (!Open.empty() && G.StartJob(Open[GRng() % Open.size()]) && B == -1) { PRUEFE(G.StoryStep == St); if (GRng() % 2) { PRUEFE(G.LeaveJob()); PRUEFE(G.StepIndex == St && G.Mission().Id == Id); } } else PRUEFE(B == -1 || G.StoryStep == A); }
			if (GRng() % 25 == 0) G.LeaveJob();
			if (G.Resting()) G.EndRest();
			if (GRng() % 20 == 0) { const int St = G.StepIndex; const std::string Id = G.Mission().Id; if (G.StartStreet(static_cast<int>(GRng() % Streets().size()))) { while (G.Active == -4) PlayStep(G, static_cast<int>(GRng() % 6)); PRUEFE(G.StepIndex == St && G.Mission().Id == Id); } }
			if (GRng() % 40 == 0) G.StartEndless();
			if (GRng() % 6 == 0) { const int P = static_cast<int>(GRng() % kPages); const bool Had = G.Pages.count(P) != 0; PRUEFE(G.OnPage(P) != Had); }
			if (G.Step().Kind == EStep::Free) { if (Open.empty()) { for (int L = 0; L < kLocations; ++L) if (!G.Businesses.count(L)) { G.Money += 50000; G.UpgradeBusiness(L); } if (G.OpenJobs().empty() && !G.StartEndless()) PRUEFE(false); } else PRUEFE(G.StartJob(Open[GRng() % Open.size()])); if (G.Step().Kind == EStep::Free) continue; }
			if (GRng() % 30 == 0) { G.Money += 400; Shopping(G); G.BuyHideout(static_cast<int>(GRng() % kDistricts)); }
			if (GRng() % 12 == 0) { for (int K = 0; K < 1000 && !G.Offered(); ++K) G.OnRoam(1.f, true, static_cast<int>(GRng() % kLocations)); G.AcceptOffer(); }
			G.OnPolice(1.f, false, false); PlayStep(G, static_cast<int>(GRng() % 6));
		}
		PRUEFE(G.StoryDone() && G.OpenJobs().empty() && G.Rank() == 12); for (int L = 0; L < kLocations; ++L) PRUEFE(G.BusinessCap(L) == kMaxBusiness);
		G.LeaveJob(); for (int I = 0; I < 40; ++I) { PRUEFE(G.StartEndless()); PlayMission(G, 0); PRUEFE(G.Active == -1); }
	}
	std::printf("Offene Welt: 12 zufaellige Spieler, alle schaffen 100 Prozent\n");
}
/** Kauft alles, was der Laden gerade hergibt. */
static void Shopping(FGame& G) { for (int S = 0; S < static_cast<int>(Shops().size()); ++S) { if (G.ShopOpen(S)) G.VisitShop(S); for (int I : Shops()[static_cast<size_t>(S)].Goods) G.Buy(S, I); } }

/** Bezugskampf mit Magazin und Nachladen, Schritt 0,01 s. bGun = false: die alte Pistole ohne Magazin als Massstab. */
static double GunFight(FGame G, std::mt19937& R, bool& Won, int Base, bool bGun, bool bEmpty, double& Seconds)
{
	std::uniform_real_distribution<float> U(0, 1); const FFighterStats B = bGun ? G.ShotStats() : G.BossStats(), E = G.EnemyStats(); const int Hand = G.Hand;
	std::vector<float> En(static_cast<size_t>(G.EnemyCount(Base)), E.Health), ET(En.size(), 0.f), GT(G.Guards.size(), 0.f); float Hp = B.Health, T = 0, Wait = 0;
	if (bEmpty) while (G.CanShoot() && G.Hand == Hand) { const bool bLast = G.MagLeft() == 1; G.OnShot(); if (bLast) break; }
	while (T < 300 && Hp > 0 && !En.empty())
	{
		T += .01f; Wait -= .01f; if (bGun) G.OnTick(.01f);
		if (Wait <= 0 && (!bGun || G.CanShoot())) { Wait += B.Interval; if (Wait < 0) Wait = B.Interval; if (bGun) G.OnShot(); if (U(R) < .45f) { En.back() -= B.Damage; if (En.back() <= 0) Wait = 1.2f; } }
		for (size_t K = 0; K < G.Guards.size(); ++K) if (G.Guards[K].Active && (GT[K] += .01f) >= G.GuardStats(G.Guards[K]).Interval) { GT[K] = 0; if (!En.empty() && U(R) < .5f) En.front() -= G.GuardStats(G.Guards[K]).Damage; }
		for (size_t I = 0; I < En.size() && I < 5; ++I) if ((ET[I] += .01f) >= E.Interval) { ET[I] = 0; if (U(R) < .35f && U(R) < 1.f / static_cast<float>(1 + G.Guards.size())) Hp -= E.Damage; }
		std::erase_if(En, [](float H) { return H <= 0; });
	}
	Seconds = static_cast<double>(T); Won = En.empty(); return Hp / B.Health;
}
/** Only: nur diese Waffe, -1 alle. So koennen die Waffen gleichzeitig geprueft werden. */
static void TestGuns(int Only)
{
	for (const FWeapon& W : Weapons())
	{
		PRUEFE(W.Hits >= 1 && W.Hits <= 9 && W.Magazine >= 2 && W.ReloadMs <= 1200);
		for (int Lv = 1; Lv <= kMaxLevel; ++Lv) { FGame G; G.Weapon = Lv; G.Owned.insert(W.Id); G.Ammo[W.Id] = 50; if (W.Id != "pistole") { PRUEFE(G.SetCarry(1, W.Id)); PRUEFE(G.NextGun()); } PRUEFE(G.Gun().Id == W.Id); const float Q = G.ShotStats().Damage * static_cast<float>(W.Hits) / G.EnemyStats().Health; PRUEFE(Q >= 1.f && Q < 1.0021f); }
		if (W.Pack > 0) PRUEFE(static_cast<double>(W.PackPrice) / W.Pack * W.Hits / .45 <= 25.0);   // Munition kostet nie mehr, als ein Gegner einbringt
	}
	// Jede Waffe gegen den Massstab: gleiche Dauer, gleiches Restleben, in allen Lagen, auch mit leerem Magazin
	struct FSum { double Time = 0, Life = 0, Low = 1, Off = 0; int N = 0; }; const int Runs = 260;
	const auto All = [&](const FWeapon* W, bool bEmpty, const std::vector<double>* Ref, std::vector<double>* Out)
	{
		std::mt19937 R(11); FSum S; size_t C = 0;
		for (int Base : {3, 6, 10}) for (int Lv : {1, 15, 29, 50}) for (int NG = 0; NG <= 4; ++NG)
		{
			if (Base == 10 && NG == 0) continue;
			FGame X; X.Weapon = X.Vest = Lv; for (int K = 0; K < NG; ++K) X.Guards.push_back({"G", static_cast<EGuard>(K), Lv, true});
			if (W && W->Id != "pistole") { X.Owned.insert(W->Id); X.Ammo[W->Id] = W->MaxAmmo; X.SetCarry(1, W->Id); X.NextGun(); }
			double Sum = 0; int Wins = 0; for (int K = 0; K < Runs; ++K) { bool b = false; double T = 0; S.Life += GunFight(X, R, b, Base, W != nullptr, bEmpty, T); Sum += T; Wins += b; }
			S.Time += Sum; S.N += Runs; S.Low = std::min(S.Low, static_cast<double>(Wins) / Runs); if (Out) Out->push_back(Sum / Runs); if (Ref) S.Off = std::max(S.Off, std::fabs(Sum / Runs / (*Ref)[C] - 1)); ++C;
		}
		S.Time /= S.N; S.Life /= S.N; return S;
	};
	std::vector<double> Ref; const FSum Old = All(nullptr, false, nullptr, &Ref);
	if (Only <= 0) std::printf("  Massstab          %5.1f s, Restleben %4.1f %%\n", Old.Time, Old.Life * 100);
	for (const FWeapon& W : Weapons()) for (const bool bEmpty : {false, true})
	{
		if (Only >= 0 && W.Id != Weapons()[static_cast<size_t>(Only)].Id) continue;
		const FSum S = All(&W, bEmpty, &Ref, nullptr); if (!bEmpty) std::printf("  %-14s %+5.1f %% Dauer (hoechstens %.1f %%), Restleben %4.1f %%, Siege mindestens %.1f %%\n", W.Id.c_str(), (S.Time / Old.Time - 1) * 100, S.Off * 100, S.Life * 100, S.Low * 100);
		PRUEFE(std::fabs(S.Time / Old.Time - 1) < .05); PRUEFE(S.Off < .13); PRUEFE(std::fabs(S.Life - Old.Life) < .03); PRUEFE(S.Low > .97);
	}
}
static void TestCity()
{
	// Daten: alles steht im richtigen Bezirk auf freiem Platz, jede Ware ist zu haben, jede Tuer liegt an der Strasse
	std::set<std::pair<int, int>> Used; for (const auto& L : Locations()) Used.insert({L.CellX, L.CellY});
	std::set<int> Sold, Doors; int Sum = 0, Fame = 0; PRUEFE(Shops().size() == 32 && Hideouts().size() == kDistricts && Weapons().size() == 6 && Cars().size() == 8);
	for (size_t I = 0; I < Shops().size(); ++I)
	{
		const FShop& S = Shops()[I]; PRUEFE(S.Hello.size() == 2 && S.Thanks.size() == 1 && !S.Goods.empty() && S.CellX > 0 && S.CellX < kCellsX - 1 && S.CellY > 0 && S.CellY < kCellsY - 1);
		if (S.Location < 0) PRUEFE(Used.insert({S.CellX, S.CellY}).second);
		for (int G : S.Goods) Sold.insert(G);
		const FPoint D = Lage(ShopDoor(static_cast<int>(I))).Ort, N = NearestRoad(D); PRUEFE(std::hypot(D.X - N.X, D.Y - N.Y) < 30.f); PRUEFE(!Route({0, 0}, D).empty());
	}
	PRUEFE(Sold.size() == Goods().size());
	for (const FGood& G : Goods()) { PRUEFE(G.Price > 0); if (G.Kind != EGood::Munition) { Sum += G.Price; Fame += G.Kind == EGood::Wagen ? 2 * G.Style : G.Style; } if (G.Kind == EGood::Waffe || G.Kind == EGood::Munition) PRUEFE(FindWeapon(G.Ref) > 0); if (G.Kind == EGood::Wagen) PRUEFE(FindCar(G.Ref) >= 0); }
	for (const FHideout& H : Hideouts()) { PRUEFE(Doors.insert(Locations()[static_cast<size_t>(H.Location)].District).second); Sum += H.Price; }
	PRUEFE(Sum < 400000 && Fame <= 270);
	for (const FCarType& C : Cars()) PRUEFE(C.TopKmh >= 72 && C.TopKmh <= 79 && C.Accel <= 100);   // kein Wagen verkuerzt die gemessene Spielzeit

	// Nie wehrlos, Kaufen ist kampfneutral
	for (int Run = 0; Run < 20; ++Run)
	{
		FGame G; G.Money = 60000; const FFighterStats B = G.BossStats(), E = G.EnemyStats(); const int N = G.EnemyCount(5);
		for (int K = 0; K < 5000; ++K)
		{
			const int S = static_cast<int>(GRng() % Shops().size()); const auto& Has = Shops()[static_cast<size_t>(S)].Goods; const FWeapon& W = Weapons()[GRng() % 6]; const FGood& Any = Goods()[GRng() % Goods().size()];
			switch (GRng() % 10) { case 0: G.Reload(); break; case 1: G.NextGun(); break; case 2: G.Buy(S, Has[GRng() % Has.size()]); break; case 3: G.SetCarry(static_cast<int>(GRng() % 4), GRng() % 5 ? W.Id : ""); break; case 4: G.OnTick(.3f); break; case 5: G.Wear(static_cast<int>(GRng() % 4), Any.Id); G.SelectCar(Any.Id); break; default: G.OnShot(); }
			G.Heat = 0; PRUEFE(G.Money >= 0 && G.Carry[0] == "pistole" && G.MagLeft() >= 0 && G.MagLeft() <= G.Gun().Magazine && G.AmmoLeft() >= -1); for (const auto& A : G.Ammo) PRUEFE(A.second >= 0 && A.second <= Weapons()[static_cast<size_t>(FindWeapon(A.first))].MaxAmmo);
			if (K % 10 == 0) { FGame T = G; T.OnTick(.6f); T.OnTick(.6f); PRUEFE(T.CanShoot()); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Save() == G.Save()); }
		}
		PRUEFE(G.BossStats().Health == B.Health && G.BossStats().Damage == B.Damage && G.EnemyStats().Health == E.Health && G.EnemyStats().Damage == E.Damage && G.EnemyCount(5) == N);
	}
	// Polizei: kostet hoechstens Geld, endet immer von selbst, ruht in Kaempfen
	FGame Rich; ToStoryEnd(Rich, [](const FStep&) { return 0; });
	for (int Run = 0; Run < 20; ++Run)
	{
		FGame G = Run % 2 ? Rich : FGame(); const std::string Before = G.Save(); const int64_t Start = G.Money; int64_t Paid = 0;
		for (int K = 0; K < 3000; ++K)
		{
			const int64_t M = G.Money; const int Cost = G.BribeCost();
			switch (GRng() % 5) { case 0: G.OnCrime(static_cast<ECrime>(GRng() % 4)); break; case 1: if (GRng() % 20 == 0 && G.Bribe()) { PRUEFE(M - G.Money == Cost); Paid += Cost; } break; default: if (G.OnPolice(.5f, GRng() % 2 != 0, GRng() % 9 != 0)) { PRUEFE(M - G.Money <= Cost / 2); Paid += M - G.Money; } }
			PRUEFE(G.Money >= 0 && G.Wanted() >= 0 && G.Wanted() <= kMaxWanted); if (G.Wanted() >= 2) PRUEFE(!G.ShopOpen(0));
		}
		PRUEFE(G.Money == Start - Paid); G.Money = Start; PRUEFE(G.Save() == Before);
		G.Heat = 300; int T = 0; while (G.Wanted() > 0) { G.OnPolice(1.f, true, false); PRUEFE(++T <= 300); } G.OnCrime(ECrime::Transporter); G.OnCrime(ECrime::Transporter); T = 0; while (G.Wanted() > 0) { G.OnPolice(1.f, false, false); PRUEFE(++T <= 36); }
		G.OnCrime(ECrime::Transporter); G.OnPolice(.1f, true, false); PRUEFE(G.EnterHideout(FindHideout("reiher")) && G.Wanted() == 2); G.OnPolice(.1f, false, false); PRUEFE(G.EnterHideout(FindHideout("reiher")) && G.Wanted() == 0);
	}
	{ FGame G = Rich; PRUEFE(!G.CanBribe()); G.OnCrime(ECrime::Transporter); PRUEFE(G.CanBribe()); FGame Neu; Neu.OnCrime(ECrime::Transporter); PRUEFE(Neu.Wanted() == 2 && !Neu.CanBribe()); }
	// Autohaus: Preis wie beim einfachen Kauf, Farbe bleibt am Wagen, auch nach dem Speichern
	for (int S = 0; S < static_cast<int>(Shops().size()); ++S) for (int I : Shops()[static_cast<size_t>(S)].Goods)
	{
		const FGood& X = Goods()[static_cast<size_t>(I)]; FGame A; A.Flags.insert(kPoor); if (!A.ShopOpen(S)) continue;
		if (X.Kind != EGood::Wagen) { A.Money = 10000000; PRUEFE(!A.BuyCar(S, I, 0x101010) && A.Money == 10000000); continue; }
		A.Money = A.Price(S, I) - 1; PRUEFE(!A.BuyCar(S, I, 0x123456) && !A.Owns(X.Id)); A.Money += 1; FGame B = A;
		PRUEFE(A.BuyCar(S, I, 0x123456) && A.Money == 0 && A.Owns(X.Id) && A.Car == X.Ref && A.CarColor() == 0x123456); FGame C; PRUEFE(C.Load(A.Save()) && C.CarColor() == 0x123456 && C.Car == A.Car);
		PRUEFE(B.BuyCar(S, I, Cars()[static_cast<size_t>(FindCar(X.Ref))].Color) && B.Paint.count(B.Car) == 0 && B.Money == 0); PRUEFE(!A.BuyCar(S, I, 1));
	}
	for (const auto* List : {&Missions(), &Jobs()}) for (const FMission& M : *List) for (const FStep& S : M.Steps) if (S.Kind == EStep::Fight || S.Kind == EStep::Defend) PRUEFE(S.Amount > 0);
	{
		FGame G = Rich; int Fights = 0; for (std::vector<int> Open = G.OpenJobs(); !Open.empty(); Open = G.OpenJobs()) for (int J : Open) { if (G.Money < 50000) G.Money += 1000000; if (!G.StartJob(J)) continue; const std::string Id = G.Mission().Id; while (G.Mission().Id == Id) { const EStep K = G.Step().Kind; if (K == EStep::Fight || K == EStep::Defend || K == EStep::Race || K == EStep::Watch || K == EStep::Chase) { ++Fights; PRUEFE(!G.PoliceOn()); G.Heat = 0; G.OnTick(1.f); G.OnShot(true); G.OnCrime(ECrime::Transporter); PRUEFE(G.Heat == 0.f); } PlayStep(G, 0); } }
		PRUEFE(Fights > 700);
	}
	// Ereignisse: jede Art kommt vor, jede endet genau dort, wo die Geschichte wartete
	std::map<std::string, int> Seen; FGame G; while (G.DistrictsOwned() < 1) { if (G.StoryLocked()) { G.StartJob(NextWar(G)); PlayMission(G, 0); } else PlayStep(G, 0); }
	// Mitten in einer Mission ruft niemand an
	while (G.StepIndex == 0 || G.Active != -1) PlayStep(G, 0);
	{ FGame Mid = G; for (int T = 0; T < 2000; ++T) PRUEFE(!Mid.OnRoam(1.f, true, 3)); }
	while (!(G.StoryLocked() && G.Active == -1)) { PRUEFE(!G.Offered() && !G.CanStreet()); PlayStep(G, 0); } // Anrufe von Fremden nur, wenn gerade keine Geschichte laeuft
	for (int K = 0; K < 400; ++K)
	{
		const std::string Id = G.Mission().Id; const int St = G.StepIndex; int T = 0; const int Near = static_cast<int>(GRng() % kLocations); G.Heat = 0;
		while (!G.OnRoam(1.f, true, Near)) PRUEFE(++T <= 241 * 4);
		PRUEFE(T >= 147 && G.Offered());
		if (K % 7 == 3) { const int D = G.Declined; const std::string A = G.Save(); for (int I = 0; I < 21; ++I) G.OnRoam(1.f, true, Near); PRUEFE(!G.Offered() && G.Declined == D + 1 && !G.AcceptOffer()); G.Declined = D; PRUEFE(G.Save() == A); continue; }
		const int64_t Money = G.Money; PRUEFE(G.AcceptOffer() && G.Active == -3 && G.Step().Kind == EStep::Call && G.Step().Lines.size() == 2); ++Seen[G.Mission().Id];
		for (const FStep& S : G.Mission().Steps) { if (S.Kind == EStep::Fight) PRUEFE(S.Amount >= 3 && S.Amount <= 8); if (S.Kind == EStep::Goto || S.Kind == EStep::Race) PRUEFE(S.Location >= 0 && S.Location < kLocations && S.Goal.find('$') == std::string::npos); PRUEFE(S.Goal.find('%') == std::string::npos); }
		if (K % 5 == 0) { PlayStep(G, 0); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Active == -1 && L.StepIndex == St && L.Mission().Id == Id); }
		if (K % 9 == 0) { PRUEFE(G.LeaveJob()); PRUEFE(G.StepIndex == St && G.Mission().Id == Id && G.Money == Money); continue; }
		const std::string Ev = G.Mission().Id; PlayMission(G, 0); PRUEFE(G.Active == -1 && G.StepIndex == St && G.Mission().Id == Id && G.Money > Money && G.Owns(Ev)); PRUEFE(G.Wanted() == (Ev == "ereignis_transporter" ? 2 : 0));
	}
	PRUEFE(Seen.size() == EventTypes().size());
	// Endlose Auftraege: jede Art mehrmals. Und die ganze Sammlung ist erreichbar.
	std::set<std::string> Kinds; FGame F = Rich; for (int I = 0; I < 36; ++I) { PRUEFE(F.StartEndless()); Kinds.insert(F.Mission().Title); PlayMission(F, 0); } PRUEFE(Kinds.size() == EndlessTypes().size());
	F.Owned.insert(G.Owned.begin(), G.Owned.end()); F.Money = 5000000; for (int L = 0; L < kLocations; ++L) F.UpgradeBusiness(L); F.Money = 5000000; for (int I = 0; I < kDistricts; ++I) F.BuyHideout(I); Shopping(F); PRUEFE(F.Collection() > 99.99f && F.Style() > 0 && F.PageHint >= 0);
	std::printf("Stadt: 20 Laeden, 12 Verstecke, 400 Ereignisse, alle Waren zusammen %d Mark\n", Sum);
}
/** Echte Staende aus der Zeit vor der offenen Stadt (CALLOWAY 2). Sie muessen fuer immer ladbar bleiben. */
static void TestOldSaves()
{
	// Die .soll-Dateien zaehlen in der alten Liste, vor der Vorgeschichte. Reihenfolge und Kennungen von damals bleiben fuer immer gueltig.
	const std::vector<std::string> Then = {"heimkehr", "schatten", "kraehennest", "suppe", "anzug", "falk", "lieferung", "zollamt", "koffer", "saal", "einladung", "scharfschuetzin", "auktion", "boxen", "richter", "reederin", "buergermeister", "drucker", "einkaufen", "ball", "katerfruehstueck", "verrat", "bruder", "grab", "stromausfall", "bruecken", "letzte_nacht", "turm", "espresso"};
	const auto Now = [&](int Old) { if (Old == static_cast<int>(Then.size())) return static_cast<int>(Missions().size()); for (size_t I = 0; I < Missions().size(); ++I) if (Missions()[I].Id == Then[static_cast<size_t>(Old)]) return static_cast<int>(I); return -1; };
	for (size_t I = 1; I <= Then.size(); ++I) PRUEFE(Now(static_cast<int>(I - 1)) >= 0 && Now(static_cast<int>(I)) > Now(static_cast<int>(I - 1)));
	// Mitten in jeder Mission gespeichert, in Format 4: Jeder alte Schritt fuehrt an eine gueltige Stelle, nie zurueck und nie in die naechste Mission.
	const std::vector<int> Steps = {4, 4, 5, 9, 8, 4, 5, 7, 7, 4, 4, 4, 7, 7, 8, 8, 8, 8, 8, 9, 6, 4, 4, 9, 8, 9, 8, 7, 4};
	for (size_t M = 0; M < Then.size(); ++M)
	{
		FGame G; while (G.Mission().Id != Then[M]) { if (G.StoryLocked()) { G.StartJob(NextWar(G)); while (G.Active != -1) PlayStep(G, 0); } else PlayStep(G, 0); }
		int Last = -1; const std::string Now5 = G.Save(), Key = "\n" + Then[M] + " 0 story 0\n"; PRUEFE(Now5.find(Key) != std::string::npos);
		for (int St = 0; St < Steps[M]; ++St)
		{
			std::string X = Now5; X.replace(X.find(Key), Key.size(), "\n" + Then[M] + " " + std::to_string(St) + " story " + std::to_string(St) + "\n"); X.replace(0, 10, "CALLOWAY 4"); X.replace(X.find("KASSEN "), std::string::npos, "ENDE\n");
			FGame L; PRUEFE(L.Load(X)); PRUEFE(L.Mission().Id == Then[M] && L.StepIndex >= Last && L.StoryStep == L.StepIndex); if (St == 0) PRUEFE(L.StepIndex == 0); Last = L.StepIndex; const std::string Id = L.Mission().Id; PlayMission(L, 1); PRUEFE(L.Mission().Id != Id);
		}
	}
	int N = 0;
	for (const char* Name : {"neu", "auftrag", "endlos", "storyende", "posteingang", "alles"})
	{
		const std::string P = std::string("Tests/staende/v2_") + Name; std::ifstream A(P + ".sav", std::ios::binary), B(P + ".soll"); std::stringstream D; D << A.rdbuf(); PRUEFE(A.good() || !D.str().empty());
		long long Money = 0; int R = 0, Mi = 0, St = 0, Act = 0, Step = 0; size_t Do = 0, Pa = 0, Bu = 0, Gu = 0, In = 0; PRUEFE(static_cast<bool>(B >> Money >> R >> Mi >> St >> Do >> Pa >> Bu >> Gu >> In >> Act >> Step));
		FGame G; PRUEFE(G.Load(D.str())); if (Act == -2) { Act = -1; Step = St; }
		PRUEFE(G.Money == Money && G.Respect == R && G.MissionIndex == Now(Mi) && G.StoryStep == St && G.Done.size() == Do && G.Pages.size() == Pa && G.Businesses.size() == Bu && G.Guards.size() == Gu && G.Inbox.size() == In && G.Active == Act && G.StepIndex == Step);
		PRUEFE(G.Gun().Id == "pistole" && G.CanShoot() && G.Car == "halden6" && G.Home == "reiher"); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Save() == G.Save()); ++N;
	}
	for (const char* Name : {"neu", "laeden", "storyende"})
	{
		const std::string P = std::string("Tests/staende/v3_") + Name; std::ifstream A(P + ".sav", std::ios::binary), B(P + ".soll"); std::stringstream D; D << A.rdbuf();
		long long Money = 0; int R = 0, Mi = 0, St = 0, Act = 0, Step = 0; size_t Do = 0, Pa = 0, Bu = 0, Gu = 0, In = 0; PRUEFE(static_cast<bool>(B >> Money >> R >> Mi >> St >> Do >> Pa >> Bu >> Gu >> In >> Act >> Step));
		FGame G; PRUEFE(G.Load(D.str())); PRUEFE(G.Money == Money && G.Respect == R && G.MissionIndex == Now(Mi) && G.StoryStep == St && G.Done.size() == Do && G.Pages.size() == Pa && G.Businesses.size() == Bu && G.Guards.size() == Gu && G.Inbox.size() == In && G.Active == Act && G.StepIndex == Step);
		PRUEFE(G.Radio == "halden" && G.Property.empty() && G.Answers.empty() && G.Social.empty()); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Save() == G.Save()); ++N;
	}
	std::printf("Alte Spielstaende: %d von 9 geladen\n", N);
}
/** Alles antworten, posten, mieten und kaufen, was gerade geht. */
static void Phoning(FGame& G)
{
	for (int I = 0; I < static_cast<int>(Chats().size()); ++I) G.AnswerChat(I, I % 2);
	for (int I = 0; I < static_cast<int>(Posts().size()); ++I) { G.Publish(I); G.Like(I); G.Comment(I); }
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) { if (I % 2) G.RentEstate(I); else for (int K = 0; K <= I % 5; ++K) G.BuyShare(I); G.UpgradeClub(I); G.Party(I); G.EnterEstate(I); }
	G.SetRadio("neon");
}
static void TestPhone()
{
	// Aufbau: alle Felder frei, vor jeder Tuer Strasse, alle Texte da
	PRUEFE(Chats().size() == 15 && Posts().size() == 28 && Stations().size() == 5 && Estates().size() == 14);
	std::set<std::pair<int, int>> Cells; for (const FLocation& L : Locations()) Cells.insert({L.CellX, L.CellY}); for (const FShop& S : Shops()) if (S.Location < 0) Cells.insert({S.CellX, S.CellY});
	for (size_t I = 0; I < Estates().size(); ++I)
	{
		const FEstate& E = Estates()[I]; PRUEFE(Cells.insert({E.CellX, E.CellY}).second); PRUEFE(E.Price > 0 && E.Rent > 0 && !E.Text.empty()); PRUEFE(!E.Club || E.Profit > E.Rent);
		const FPoint D = EstateDoor(static_cast<int>(I)); PRUEFE(static_cast<int>(std::floor((D.X - kFern) / kCellMeters + kCellsX * .5f)) == E.CellX && static_cast<int>(std::floor(D.Y / kCellMeters + kCellsY * .5f)) == E.CellY);
	}
	for (const FStation& S : Stations()) { std::ifstream A("Rohdaten/Sounds/" + S.Sound + ".wav"), B("Rohdaten/Sounds/" + S.Sound + ".ogg"); PRUEFE(A.good() || B.good()); }
	// Chats: erst nach der Mission, jede Antwort nur einmal
	FGame G; PRUEFE(G.ChatsWaiting() == 0 && !G.AnswerChat(0, 0) && !G.AnswerChat(-1, 0) && !G.AnswerChat(99, 0));
	const auto Boss = G.BossStats(); const auto Enemy = G.EnemyStats(); FGame End; ToStoryEnd(End, [](const FStep&) { return 0; }); PRUEFE(End.ChatsWaiting() == static_cast<int>(Chats().size()));
	for (int I = 0; I < static_cast<int>(Chats().size()); ++I) { PRUEFE(!End.AnswerChat(I, 9)); PRUEFE(End.AnswerChat(I, 0) && !End.AnswerChat(I, 1)); } PRUEFE(End.ChatsWaiting() == 0);
	// Hafenblick
	int Own = 0; for (int I = 0; I < static_cast<int>(Posts().size()); ++I)
	{
		if (Posts()[static_cast<size_t>(I)].Own) { ++Own; if (End.CanPublish(I)) { const int F = End.Followers(); PRUEFE(!End.PostVisible(I) && End.Publish(I) && !End.Publish(I) && End.PostVisible(I) && End.Followers() > F); } continue; }
		PRUEFE(End.PostVisible(I)); const int L = End.Likes(I); PRUEFE(End.Like(I) && End.Likes(I) == L + 1 && End.Like(I) && End.Likes(I) == L); PRUEFE(End.Comment(I) && !End.Comment(I));
	}
	PRUEFE(Own == 8); PRUEFE(!End.SetRadio("gibtsnicht") && End.SetRadio("samt") && End.SetRadio("") && End.Radio.empty());
	// Miete macht nie Schulden, Kaufen im Kreis bringt nie Geld
	FGame P; P.Money = 100; const int Villa = FindEstate("villa"); PRUEFE(P.RentEstate(Villa) && !P.RentEstate(Villa)); for (int I = 0; I < 7000; ++I) P.OnTick(1.f); PRUEFE(P.Evenings == 0); P.Work(11.f); PRUEFE(P.Money >= 0 && P.Evenings == 1 && P.Holds(Villa)); PRUEFE(P.EnterEstate(Villa) && P.Home == "villa"); PRUEFE(P.LeaveEstate(Villa) && P.Home == "reiher");
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) { FGame X; X.Money = 1000000; const int64_t M = X.Money; int64_t Paid = 0; while (X.ShareCost(I) > 0) { Paid += X.ShareCost(I); PRUEFE(X.BuyShare(I)); } PRUEFE(Paid == Estates()[static_cast<size_t>(I)].Price && !X.BuyShare(I)); const int Ruf = X.Respect; PRUEFE(X.LeaveEstate(I) && X.Money < M); while (X.ShareCost(I) > 0) X.BuyShare(I); PRUEFE(X.Respect == Ruf); }
	// Clubs: Pacht und Anteile lohnen sich immer, im Schnitt genau so viel wie angezeigt
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) if (Estates()[static_cast<size_t>(I)].Club) for (int Share = 0; Share <= 4; ++Share)
	{
		FGame X; X.Money = 10000000; if (Share == 0) X.RentEstate(I); for (int K = 0; K < Share; ++K) X.BuyShare(I);
		const int Say = X.EveningBalance(); PRUEFE(Say > 0); const int64_t M = X.Money; int64_t Last = M; for (int E = 0; E < 62; ++E) { for (int T = 0; T < 10; ++T) X.Work(kEveningSeconds / 600.f); X.Notices.clear(); PRUEFE(X.Money > Last); Last = X.Money; }
		const double Mean = static_cast<double>(X.Money - M) / 62.0; PRUEFE(std::fabs(Mean / Say - 1.0) < .02); PRUEFE(X.Party(I) && !X.Party(I)); PRUEFE(X.UpgradeClub(I) && X.EveningBalance() > Say);
	}
	// Immer gleich leicht: nichts davon macht staerker. Und alles uebersteht das Speichern.
	G.Money = 50000000; Phoning(G); PRUEFE(G.BossStats().Health == Boss.Health && G.BossStats().Damage == Boss.Damage && G.EnemyStats().Health == Enemy.Health && G.EnemyStats().Damage == Enemy.Damage);
	End.Money = 50000000; Phoning(End); for (int I = 0; I < 15; ++I) End.Work(1.f);
	FGame L; PRUEFE(L.Load(End.Save())); PRUEFE(L.Save() == End.Save() && L.Property.size() == End.Property.size() && L.Radio == "neon" && L.Home == End.Home && L.Followers() == End.Followers());
	std::printf("Handy: %zu Chats, %zu Beitraege, %zu Sender, %zu Wohnungen und Clubs\n", Chats().size(), Posts().size(), Stations().size(), Estates().size());
}
/** Daten fuer den Stadtplan im Handbuch: Bezirke, Orte, Laeden, Verstecke. */
/** Mission neu starten: Nach dem Neubeginn steht alles wie vor der ersten Antwort, auch nach Speichern und Laden mittendrin. */
static void TestRestart()
{
	FGame G; std::mt19937 R(11); int Times = 0; PRUEFE(G.CanRestart());
	const auto Mix = [&] {
		const std::string Id = G.Mission().Id; const int A = G.Active; const std::set<std::string> F = G.Flags; const int Re = G.Respect, Lo = G.Loyalty, Fa = G.Falk; const int64_t M = G.Money;
		const int Steps = 1 + static_cast<int>(R() % 7);
		for (int K = 0; K < Steps && G.Mission().Id == Id; ++K)
		{
			PlayStep(G, static_cast<int>(R() % 6)); if (G.Mission().Id != Id) break;
			if (R() % 3 == 0) { const std::string S = G.Save(), N = G.SaveStart(); FGame L; PRUEFE(L.Load(S)); PRUEFE(L.LoadStart(N)); PRUEFE(!FGame().LoadStart(N)); PRUEFE(!L.LoadStart(N.substr(0, N.size() / 2))); PRUEFE(!L.LoadStart("")); G = L; }
		}
		if (G.Mission().Id != Id) return;
		PRUEFE(G.RestartMission()); ++Times; PRUEFE(G.Mission().Id == Id && G.Active == A && G.Progress == 0 && G.Holds(G.Step().Cond));
		PRUEFE(G.Flags == F && G.Respect == Re && G.Loyalty == Lo && G.Falk == Fa); PRUEFE(G.Money >= M);
		FGame L; PRUEFE(L.Load(G.Save())); };
	int Guard = 0;
	while (!G.StoryDone())
	{
		PRUEFE(++Guard < 5000);
		if (G.StoryLocked()) { PRUEFE(!G.CanRestart()); const std::string S = G.Save(); PRUEFE(!G.RestartMission()); PRUEFE(G.Save() == S); PRUEFE(G.StartJob(NextWar(G))); }
		const std::string Id = G.Mission().Id; Mix(); if (G.Mission().Id == Id) PlayMission(G, static_cast<int>(R() % 6));
	}
	// Mitten in einer Geschichte beginnt kein Auftrag. Ihr Merkzettel bleibt dabei heil. Vor dem ersten Schritt geht einer, und danach steht die Geschichte, wo sie war
	FGame H; H.Money = 1000; std::string At = H.Mission().Id; int Lo = H.Loyalty, Re = H.Respect, Fa = H.Falk; bool bChecked = false;
	while (!bChecked)
	{
		if (H.StoryLocked()) { PRUEFE(H.StartJob(NextWar(H))); PlayMission(H, 0); continue; }
		if (H.Mission().Id != At) { At = H.Mission().Id; Lo = H.Loyalty; Re = H.Respect; Fa = H.Falk; }
		const bool bAsked = !H.Step().Choices.empty(); PlayStep(H, 0); if (!bAsked || H.Mission().Id != At || H.OpenJobs().empty()) continue;
		const int J = H.OpenJobs().front(), L = H.Loyalty, X = H.Respect; PRUEFE(L != Lo || X != Re || H.Falk != Fa || H.Money != 0);
		{ const std::string Vor = H.Save(); PRUEFE(H.Begun() && !H.StartJob(J) && !H.StartEndless()); PRUEFE(H.Save() == Vor && H.Loyalty == L && H.Respect == X); }
		PRUEFE(H.RestartMission()); PRUEFE(H.Loyalty == Lo && H.Respect == Re && H.Falk == Fa); PRUEFE(!H.Begun() && H.Mission().Id == At);
		PRUEFE(H.StartJob(J)); PlayStep(H, 0); if (H.Active == J) { PRUEFE(H.RestartMission()); PRUEFE(H.Loyalty == Lo && H.Respect == Re); PRUEFE(H.LeaveJob()); PRUEFE(H.Mission().Id == At && !H.Begun()); bChecked = true; }
	}
	PRUEFE(!G.CanRestart()); std::printf("Neustart: %d Missionen mittendrin von vorn begonnen, nichts doppelt\n", Times); PRUEFE(Times > 60);
}
/** Ruhe und Geld: Atempausen, hineingehen, hinsetzen, mitfahren. Nichtstun bringt nichts, Betrieb fuellt die Kassen. */
static void TestCalm()
{
	// Aufbau: Die ersten beiden Missionen sind friedlich, jede hat Abwechslung, die Vorgeschichte laeuft als Schnitt durch
	const auto Rough = [](EStep K) { return K == EStep::Fight || K == EStep::Defend || K == EStep::Chase; };
	std::map<EStep, int> Calm; int Peaceful = 0, Links = 0;
	for (size_t I = 0; I < Missions().size(); ++I)
	{
		const FMission& M = Missions()[I]; std::set<EStep> Kinds; bool bRough = false;
		for (const FStep& S : M.Steps) { ++Calm[S.Kind]; if (S.Kind == EStep::Film) { const film::FFilm* F = film::Film(S.Who); PRUEFE(F && !F->Bilder.empty() && F->Zeilen.size() == S.Lines.size()); } if (S.Kind == EStep::Call) PRUEFE(S.Gang >= 0 && S.Gang <= 2); if (S.Kind == EStep::Watch) PRUEFE(S.Gang >= 0 && S.Gang <= 2); bRough |= Rough(S.Kind); if (S.Kind != EStep::Goto && S.Kind != EStep::Fight) Kinds.insert(S.Kind); if (S.Kind == EStep::Enter || S.Kind == EStep::Ride) PRUEFE(S.Location >= 0); if (S.Kind == EStep::Sit) PRUEFE(S.Amount >= 5 && S.Amount <= 60); if (S.Kind == EStep::Ride) PRUEFE(!S.Who.empty() && !S.Lines.empty() && S.Choices.empty()); }
		PRUEFE((M.Clock >= 0) == (M.Start >= 0)); // Wer woanders beginnt, sagt auch, wie spaet es ist
		if (I < 2) PRUEFE(!bRough && M.Rest == 0); else PRUEFE(M.Rest >= 60 && M.Rest <= 180);
		PRUEFE(Kinds.size() >= 2); Peaceful += !bRough; Links += !M.Sms.empty() || M.Rest == 0;
	}
	// Nicht dauernd auf eine Bank: Sitzen ist drinnen am Tisch oder in seinem Zimmer, hoechstens zweimal draussen
	int Benches = 0; for (const FMission& M : Missions()) { int In = -1; for (const FStep& S : M.Steps) { if (S.Kind == EStep::Enter) In = S.Location; else if (S.Kind == EStep::Goto || S.Kind == EStep::Ride || S.Kind == EStep::Race || S.Kind == EStep::Chase) In = -1; else if (S.Kind == EStep::Sit) Benches += In < 0; } } PRUEFE(Benches <= 2);
	// Beim Sitzen gespeichert, bevor in scharfschuetzin die Tuer dazukam: Schritt 6 ist jetzt genau diese Tuer
	for (const FMission& M : Missions()) if (M.Id == "scharfschuetzin") PRUEFE(M.Steps.size() == 8 && M.Steps[6].Kind == EStep::Enter && M.Steps[7].Kind == EStep::Sit);
	PRUEFE(Calm[EStep::Enter] >= 15 && Calm[EStep::Sit] >= 12 && Calm[EStep::Ride] >= 10 && Links == static_cast<int>(Missions().size()));
	// Zwoelf Jahre vorher gibt es nur die Geschichte: keine Auftraege, Angebote, Strassengeschichten oder Beitraege. Gesperrt wird die Story dort nie.
	{ FGame G; while (G.InPast()) { PRUEFE(G.OpenJobs().empty() && !G.CanStreet() && !G.StoryLocked() && !G.Resting() && G.Businesses.empty()); for (int I = 0; I < static_cast<int>(Posts().size()); ++I) PRUEFE(!G.PostVisible(I)); if (G.Step().Kind == EStep::Goto) for (int I = 0; I < 2000; ++I) PRUEFE(!G.OnRoam(1.f, true, I % kLocations)); PlayStep(G, 0); } PRUEFE(G.Mission().Id == "heimkehr" && G.PostVisible(0)); PlayMission(G, 0); PRUEFE(!G.OpenJobs().empty()); }
	// Zimmer: wer hineingeht, landet beim richtigen Gespraech
	{ FGame G; while (G.Step().Kind != EStep::Enter) { PRUEFE(!G.Inside() && G.RoomPerson().empty()); PlayStep(G, 0); } PRUEFE(!G.Inside() && G.RoomPerson() == "Mara Voss"); PlayStep(G, 0); PRUEFE(G.Inside() && G.Step().Kind == EStep::Talk); const int L = G.MissionLocation(); PRUEFE(Locations()[static_cast<size_t>(L)].Id == "reiher"); PlayStep(G, 0); PRUEFE(G.Step().Kind == EStep::Call && G.Inside());
	  while (G.Step().Kind != EStep::Enter) PlayStep(G, 0);
	  PRUEFE(G.RoomPerson() == "Elias Thorn"); PlayStep(G, 0); PRUEFE(G.Inside() && G.RoomPerson() == "Elias Thorn"); while (G.Step().Kind != EStep::Film) PlayStep(G, 0);
	  PRUEFE(G.Inside());
	  while (G.Step().Kind != EStep::Sit) PlayStep(G, 0);
	  const float T = G.TimeLeft; PRUEFE(T >= 5.f); G.OnTick(1.f, false); PRUEFE(G.TimeLeft == T); G.OnTick(1.f); PRUEFE(G.TimeLeft == T - 1.f && G.SkipSit() && !G.SkipSit()); }
	// Atempause: freies Spiel, laeuft ab oder endet auf Wunsch, Auftraege gehen, der Spielstand vergisst sie
	FGame G; while (G.Mission().Id != "schatten") PlayStep(G, 0); while (G.StepIndex + 1 < static_cast<int>(G.Mission().Steps.size())) PlayStep(G, 0); PRUEFE(G.SkipSit()); PRUEFE(G.Resting() && G.Step().Kind == EStep::Free && !G.CanRestart() && !G.StoryLocked() && G.MissionLocation() < 0 && G.RestLeft() == 120.f && !G.Objective().empty() && G.CanStreet());
	{ FGame A = G; int T = 0; while (A.Resting()) { A.OnTick(1.f); PRUEFE(++T <= 120); } PRUEFE(T == 120 && A.Step().Kind == EStep::Call && A.Mission().Id == "kraehennest" && !A.EndRest()); }
	{ FGame A = G; A.bErrand = true; for (int T = 0; T < 900; ++T) { A.OnTick(1.f); PRUEFE(!A.OnRoam(1.f, true, T / 60)); } PRUEFE(A.Resting() && A.RestLeft() == 120.f); A.bErrand = false; for (int T = 0; T < 120; ++T) A.OnTick(1.f); PRUEFE(A.Step().Kind == EStep::Call); } // unterwegs zu etwas: Das Ziel wechselt nicht
	{ FGame A = G; PRUEFE(A.EndRest() && A.Mission().Id == "kraehennest" && A.RestLeft() == 0.f); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(!L.Resting() && L.Mission().Id == "kraehennest"); PRUEFE(L.Save() == G.Save()); }
	{ FGame A = G; PRUEFE(!A.OpenJobs().empty() && A.StartJob(A.OpenJobs().front()) && !A.Resting()); A.OnTick(1.f); PRUEFE(A.LeaveJob() && A.Resting() && A.RestLeft() == 120.f && A.EndRest() && A.StepIndex == 0); }
	// Kassen: Herumstehen bringt nichts, Pendeln zwischen zwei Ecken auch nicht, Wege und Missionen schon
	const int R = 0; PRUEFE(G.Businesses.count(R) && G.TillCap(R) > 0 && G.TillCap(59) == 0); G.Collect(R); const int64_t M = G.Money; { FGame A = G; const std::string Before = A.Save(); for (int I = 0; I < 36000; ++I) { A.OnTick(1.f); A.OnRoam(1.f, false, 0); } PRUEFE(A.Money == M && A.TillTotal() == G.TillTotal() && A.TillTotal() <= 7); }
	for (int I = 0; I < 5; ++I) G.OnRoam(1.f, true, I);
	const int Had = G.TillTotal();
	for (int I = 0; I < 500; ++I) G.OnRoam(1.f, true, 3 + I % 2);
	PRUEFE(G.TillTotal() == Had);
	for (int I = 0; I < 5000; ++I) G.OnRoam(1.f, true, I % kLocations);
	PRUEFE(G.TillAt(R) == G.TillCap(R) && G.Money == M);
	{ FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.TillAt(R) == G.TillAt(R) && L.Save() == G.Save()); }
	const int Got = G.TillAt(R); PRUEFE(G.Collect(R) == Got && G.Money == M + Got && G.TillAt(R) == 0 && G.Collect(R) == 0 && G.Collect(59) == 0 && G.Collect(-1) == 0);
	// Ganzer Bezirk: ein Weg reicht
	while (!G.OwnsDistrict(0)) { G.StartJob(NextWar(G)); while (G.Active != -1) PlayStep(G, 0); } G.Money = 100000; for (int L = 0; L < 5; ++L) G.UpgradeBusiness(L); G.Work(60.f); int Sum = 0; for (int L = 0; L < 5; ++L) Sum += G.TillCap(L); const int All = G.TillTotal(); PRUEFE(G.Collect(4) == Sum && G.TillTotal() == All - Sum);
	std::printf("Ruhe: %d von %zu Story-Missionen ohne Kampf, %d mal hineingehen, %d mal hinsetzen, %d Mitfahrten, kein Geld fuers Herumstehen\n", Peaceful, Missions().size(), Calm[EStep::Enter], Calm[EStep::Sit], Calm[EStep::Ride]);
}
/** Strassengeschichten und Saetze der Passanten: nur Text, einmal je Stand, die Hauptgeschichte wartet genau dort. */
static void TestStreets()
{
	PRUEFE(Streets().size() >= 12); std::set<std::string> Who; int Said = 0; for (int M = 0; M < 3; ++M) { PRUEFE(Greetings(M).size() >= 12); Said += static_cast<int>(Greetings(M).size()); int Men = 0; for (const FGruss& X : Greetings(M)) { PRUEFE(!X.Text.empty() && Who.insert(X.Text).second && X.Who >= 0 && X.Who < kVoices && X.Voice.rfind("VO_", 0) == 0); Men += X.Who < 2; } PRUEFE(Men >= 4 && static_cast<int>(Greetings(M).size()) - Men >= 4); }
	for (const ERuf W : {ERuf::Rempler, ERuf::Hupe}) { int Aus = 0; for (const FRuf& X : Shouts(W)) Aus += passant::AusDemWagen(X.Text); PRUEFE(Aus >= 3 && Aus < static_cast<int>(Shouts(W).size())); } // auch Autofahrer finden darin etwas zu schimpfen
	for (int W = 0; W < kRufe; ++W) { PRUEFE(Shouts(static_cast<ERuf>(W)).size() >= 3); for (const FRuf& X : Shouts(static_cast<ERuf>(W))) { PRUEFE(!X.Text.empty() && Who.insert(X.Text).second); for (const std::string& V : X.Voice) PRUEFE(V.rfind("VO_", 0) == 0 && Who.insert(V).second); } }
	PRUEFE(&Greetings(-1) == &Greetings(0) && &Greetings(9) == &Greetings(2));
	for (size_t I = 0; I < Streets().size(); ++I)
	{
		const FStreet& S = Streets()[I]; PRUEFE(Who.insert(S.Who).second && !S.Look.empty() && S.District >= -1 && S.District < kDistricts && S.Mission.Steps.size() >= 2 && S.Mission.Steps.size() <= 4 && S.Mission.Steps[0].Kind == EStep::Talk && S.Mission.Steps[0].Who == S.Who); PRUEFE(S.Mission.Money <= 250);
		bool bWork = false; for (const FStep& X : S.Mission.Steps) { bWork |= X.Kind == EStep::Collect || X.Kind == EStep::Race || X.Kind == EStep::Fight; for (const FLine& L : X.Lines) PRUEFE(L.Voice.rfind("VO_", 0) == 0); for (const FChoice& C : X.Choices) { PRUEFE(C.Voice.rfind("VO_", 0) == 0 && C.Money <= 0); for (const FLine& L : C.Reply) PRUEFE(L.Voice.rfind("VO_", 0) == 0); } } PRUEFE(bWork || S.Mission.Money == 0);
	}
	FGame G; PRUEFE(!G.CanStreet() && !G.StartStreet(0)); while (G.Mission().Id != "heimkehr") PlayStep(G, 0); while (G.Step().Kind != EStep::Goto) PlayStep(G, 0); PRUEFE(!G.CanStreet() && !G.StartStreet(0)); while (!G.StoryLocked()) { if (G.StepIndex > 0) for (const int J : G.OpenJobs()) PRUEFE(!G.StartJob(J)); PlayStep(G, 0); } PRUEFE(G.CanStreet() && !G.StreetOpen(-1) && !G.StreetOpen(99)); const float Done = G.Completion(); const int St = G.StepIndex;
	for (int I = 0; I < static_cast<int>(Streets().size()); ++I) for (int Pass = 0; Pass < 2; ++Pass)
	{
		PRUEFE(G.StreetOpen(I) && G.StartStreet(I) && G.Active == -4 && !G.CanStreet() && G.Step().Who == Streets()[static_cast<size_t>(I)].Who); PRUEFE(G.CanRestart()); PlayStep(G, Pass);
		if (Pass == 0) { FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Active == -1 && L.StepIndex == St && L.StreetOpen(I)); PRUEFE(G.Active == -4 && G.LeaveJob() && G.StreetOpen(I) && G.StepIndex == St); continue; }
		while (G.Active == -4) PlayStep(G, Pass);
		PRUEFE(!G.StreetOpen(I) && !G.StartStreet(I) && G.Mission().Id == "frei" && G.StepIndex == St);
	}
	PRUEFE(G.Met.size() == Streets().size() && G.Completion() == Done); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Met == G.Met && L.Save() == G.Save());
	PRUEFE(CrimeHeat(ECrime::Angefahren) > CrimeHeat(ECrime::Schlag) && CrimeHeat(ECrime::Angefahren) < CrimeHeat(ECrime::Diebstahl));
	std::printf("Strasse: %zu kleine Geschichten, %d Saetze von Passanten\n", Streets().size(), Said);
}
/** Apps kommen nach und nach. Einmal durch die ganze Geschichte: Jede ist da, bevor ein Schritt oder ein Hinweis sie braucht. */
static void TestApps()
{
	const std::vector<FApp>& All = Apps(); PRUEFE(static_cast<int>(All.size()) == kApps - 1);
	std::set<int> Ids; std::set<std::string> Keys; int Last = -1;
	for (const FApp& A : All)
	{
		PRUEFE(A.Id != EApp::Home && Ids.insert(static_cast<int>(A.Id)).second && Keys.insert(A.Key).second && *A.Name); int At = -1;
		for (size_t I = 0; I < Missions().size(); ++I) if (Missions()[I].Id == A.After) At = static_cast<int>(I);
		PRUEFE((At < 0) == !*A.After && At >= Last && (At < 0 || *A.Text)); Last = At;   // in der Reihenfolge der Geschichte, und die Mission gibt es wirklich
	}
	const auto Has = [&](const FGame& G) { std::set<EApp> S; for (const FApp& A : All) if (G.HasApp(A.Id)) S.insert(A.Id); return S; };
	const auto Marks = [&](const FGame& G) { int N = 0; for (const FApp& A : All) N += G.AppIsNew(A.Id); return N; };
	const auto Needs = [&](const FGame& G)
	{
		PRUEFE(G.HasApp(EApp::Home) && G.HasApp(EApp::Settings) && !G.AppIsNew(EApp::Home));
		if (G.Active != -1 || G.StoryLocked() || G.StoryDone() || G.Resting() || G.Step().Kind == EStep::Free) PRUEFE(G.HasApp(EApp::Jobs));
		if (G.Step().Location >= 0) PRUEFE(G.HasApp(EApp::Map));
		if (!G.Inbox.empty() || G.ChatsWaiting() > 0) PRUEFE(G.HasApp(EApp::Messages));
		if (!G.InPast() && !G.Guards.empty()) PRUEFE(G.HasApp(EApp::Guards));
		if (G.DistrictsOwned() > 0) PRUEFE(G.HasApp(EApp::Empire));
		if (G.CanBribe()) PRUEFE(G.HasApp(EApp::City));
		// Kein Satz des Spiels nennt eine App, die noch fehlt. Nur die Meldung selbst darf es, und dann ist sie da.
		std::string Said = G.Objective() + "\n" + G.Mission().Brief; for (const FNotice& N : G.Notices) Said += "\n" + N.Title + "\n" + N.Text;
		for (const FApp& A : All) if (A.Id != EApp::Map && A.Id != EApp::City && Said.find(A.Name) != std::string::npos) PRUEFE(G.HasApp(A.Id));
	};
	FGame G; PRUEFE(G.InPast() && Has(G) == (std::set<EApp>{EApp::Messages, EApp::Map, EApp::Settings}) && Marks(G) == 0 && G.Social.empty());
	{ FGame P; int Low = 0; PRUEFE(P.ShownMoney() == 4200000 && P.RankTitle() != "Der Totgeglaubte" && !P.Ruined()); while (P.InPast()) { if (P.Ruined()) { ++Low; PRUEFE(P.ShownMoney() == 12); } else PRUEFE(Low == 0); PlayStep(P, 0); } PRUEFE(Low > 3 && P.ShownMoney() == P.Money && P.RankTitle() == "Der Totgeglaubte"); }
	size_t Seen = 3; int Told = 0;
	while (!G.StoryDone())
	{
		Needs(G); const std::set<EApp> Before = Has(G); const std::string Id = G.Mission().Id; const bool bStory = G.Active == -1; G.Notices.clear();
		if (G.StoryLocked()) { PRUEFE(G.StartJob(NextWar(G))); while (G.Active != -1) { Needs(G); PlayStep(G, 0); } PRUEFE(Has(G) == Before); continue; }
		PlayStep(G, 0); Needs(G); const std::set<EApp> Now = Has(G); PRUEFE(std::includes(Now.begin(), Now.end(), Before.begin(), Before.end())); // nie wird eine wieder weggenommen
		if (G.InPast()) PRUEFE(Now.size() == 3);
		for (const FApp& A : All)
		{
			const bool bCame = Now.count(A.Id) && !Before.count(A.Id); int N = 0; for (const FNotice& X : G.Notices) N += X.Title == std::string("Neue App: ") + A.Name; PRUEFE(N == bCame && G.AppIsNew(A.Id) == bCame); if (!bCame) continue;
			PRUEFE(bStory && Id == A.After && G.Mission().Id != Id); ++Told; ++Seen;
			FGame L; PRUEFE(L.Load(G.Save()) && L.Save() == G.Save() && L.AppIsNew(A.Id) && Has(L) == Now);             // der Punkt uebersteht das Speichern
			PRUEFE(G.SeeApp(A.Id) && !G.AppIsNew(A.Id) && !G.SeeApp(A.Id)); PRUEFE(L.Load(G.Save()) && !L.AppIsNew(A.Id) && L.HasApp(A.Id)); // einmal geoeffnet, nie wieder neu
		}
		PRUEFE(Now.size() == Seen);
	}
	Needs(G); PRUEFE(Seen == All.size() && Told == static_cast<int>(All.size()) - 3);
	// Alte Staende: Was nach dem Fortschritt frei waere, ist sofort da, ohne Punkt und ohne Meldung
	int Old = 0;
	for (const char* Name : {"v2_neu", "v2_auftrag", "v2_endlos", "v2_storyende", "v2_posteingang", "v2_alles", "v3_neu", "v3_laeden", "v3_storyende"})
	{
		std::ifstream F(std::string("Tests/staende/") + Name + ".sav", std::ios::binary); std::stringstream D; D << F.rdbuf(); FGame L; PRUEFE(L.Load(D.str())); PRUEFE(Marks(L) == 0 && L.Notices.empty()); Needs(L); ++Old;
		for (const FApp& A : All) { int At = -1; for (size_t I = 0; I < Missions().size(); ++I) if (Missions()[I].Id == A.After) At = static_cast<int>(I); PRUEFE(L.HasApp(A.Id) == (L.MissionIndex > At)); }
		if (L.StoryDone()) PRUEFE(Has(L).size() == All.size());
	}
	std::printf("Apps: %d kommen nach und nach dazu, jede bevor sie gebraucht wird, %d alte Staende behalten ihre\n", Told, Old);
}
/** Lucians Sprueche zwischendurch: genug Auswahl, nie zu dicht, nie doppelt, nie wenn es nicht passt. Und Passanten kennen seinen Namen erst, wenn die Stadt ihn kennt. */
static void TestQuips()
{
	using namespace spruch; std::set<std::string> Texts; size_t Chars = 0; int Young = 0, Swears = 0;
	for (int A = 0; A < kAnlaesse; ++A)
	{
		const EAnlass Why = static_cast<EAnlass>(A); const bool bPlace = Why == EAnlass::Wahrzeichen || Why == EAnlass::Rueckkehr; int Old = 0;
		for (const FSpruch& X : Quips(Why))
		{
			PRUEFE(Texts.insert(X.Text).second && X.Voice.rfind("VO_", 0) == 0 && X.When >= 0 && X.When <= 2 && X.Place.empty() == !bPlace); PRUEFE(X.Text.find("\342\200\223") == std::string::npos && X.Text.find("\342\200\224") == std::string::npos);
			if (bPlace) PRUEFE(std::any_of(Locations().begin(), Locations().end(), [&](const FLocation& L) { return L.Id == X.Place; }));
			if (Why == EAnlass::Rueckkehr) PRUEFE(X.When == 1);
			if (X.When != 1) { ++Young; PRUEFE(X.Text.find("lf Jahre") == std::string::npos && X.Text.find("Lissabon") == std::string::npos); }
			for (const char C : X.Text) Chars += (static_cast<unsigned char>(C) & 0xC0) != 0x80;
			Old += X.When != 0; Swears += X.Text.find("Schei") != std::string::npos;
		}
		PRUEFE(Old >= 2);
	}
	PRUEFE(Texts.size() >= 65 && Chars <= 3500 && Young >= 8 && Swears >= 3);
	// Eine lange Fahrt, auf der dauernd etwas passiert
	std::mt19937 R(11);
	for (const bool bYoung : {false, true})
	{
		FMund M; double Before = -1e9; std::vector<double> Each(static_cast<size_t>(kAnlaesse), -1e9); std::map<std::string, int> Times; std::vector<std::string> LastOf(static_cast<size_t>(kAnlaesse)); int Said = 0;
		for (double T = 0; T < 40000; T += .25)
		{
			if (R() % 60 == 0) { const EAnlass Why = static_cast<EAnlass>(R() % 15); M.Melde(Why, T, 1., 6.); }
			const bool bFree = static_cast<int>(T / 20) % 3 != 0; const FSpruch* X = M.Sag(T, bFree, bYoung, static_cast<unsigned>(R())); if (!X) continue;
			int A = -1; for (int I = 0; I < kAnlaesse; ++I) for (const FSpruch& Y : Quips(static_cast<EAnlass>(I))) if (&Y == X) A = I;
			const size_t S = static_cast<size_t>(A); PRUEFE(A >= 0 && bFree && T - Before >= kAbstand && T - Each[S] >= kJeAnlass && (X->When == 2 || (X->When == 0) == bYoung));
			int Fit = 0, Least = 1 << 20; for (const FSpruch& Y : Quips(static_cast<EAnlass>(A))) if (Y.When == 2 || (Y.When == 0) == bYoung) { ++Fit; Least = std::min(Least, Times[Y.Text]); }
			PRUEFE((Fit > 2 || Times[X->Text] == Least) && Times[X->Text] <= Least + 1 && (Fit < 2 || LastOf[S] != X->Text)); ++Times[X->Text]; LastOf[S] = X->Text; Before = Each[S] = T; ++Said; // erst alle, dann von vorn
		}
		PRUEFE(Said > (bYoung ? 60 : 300)); if (!bYoung) for (int A = 0; A < 15; ++A) for (const FSpruch& X : Quips(static_cast<EAnlass>(A))) if (X.When) PRUEFE(Times[X.Text] > 0);
	}
	FMund M; M.Melde(EAnlass::Unfall, 10., 1., 6.); PRUEFE(M.Will() && !M.Sag(10.5, true, false, 0)); M.Melde(EAnlass::Kratzer, 10.6, 1., 6.); const FSpruch* X = M.Sag(12., true, false, 0); PRUEFE(X == &Quips(EAnlass::Unfall)[0]); // der Unfall geht vor
	M.Melde(EAnlass::Platt, 20., 1., 6.); PRUEFE(!M.Sag(22., true, false, 0) && !M.Will() && !M.Bereit(EAnlass::Platt, 22.) && M.Bereit(EAnlass::Platt, 60.) && !M.Bereit(EAnlass::Unfall, 60.)); // zu dicht: bleibt weg
	M.Melde(EAnlass::Platt, 100., 1., 6.); PRUEFE(!M.Sag(103., false, false, 0) && !M.Sag(108., true, false, 0) && !M.Will());                                 // kein ruhiger Moment: verfaellt
	M.Melde(EAnlass::Rueckkehr, 200., 0., 9., "kiosk"); X = M.Sag(200., true, false, 7); PRUEFE(X && X->Place == "kiosk"); M.Melde(EAnlass::Rueckkehr, 900., 0., 9., "kiosk"); PRUEFE(!M.Sag(900., true, false, 7));  // zum selben Ort nur einmal
	M.Melde(EAnlass::Rueckkehr, 1300., 0., 9., "hafen"); PRUEFE(!M.Sag(1300., true, true, 0)); M.Melde(EAnlass::Nass, 1400.); M.Vergiss(); PRUEFE(!M.Sag(1402., true, false, 0));
	spruch::FLage L; L.bSpielt = true; L.Still = 5.; PRUEFE(Darf(L)); for (bool spruch::FLage::* B : {&spruch::FLage::bRedet, &spruch::FLage::bKlingelt, &spruch::FLage::bKampf, &spruch::FLage::bLauert, &spruch::FLage::bMitfahrer, &spruch::FLage::bWeg}) { spruch::FLage N = L; N.*B = true; PRUEFE(!Darf(N)); } L.Still = .5; PRUEFE(!Darf(L)); L.Still = 5.; L.bSpielt = false; PRUEFE(!Darf(L));
	// Passanten: Wer ihn erkennt, ist gekennzeichnet, und fuer jede Laune und Stimme bleibt genug, bevor ihn die Stadt kennt
	int Known = 0;
	for (int Mood = 0; Mood < 3; ++Mood) { int Men = 0, Women = 0; for (const FGruss& G : Greetings(Mood)) { PRUEFE(G.bKnown || !passant::KenntIhn(G.Text)); Known += G.bKnown; if (!G.bKnown) ++(G.Who < 2 ? Men : Women); }
		PRUEFE(Men >= 2 && Women >= 2); }
	int Wait = 0; for (const FStreet& S : Streets()) Wait += passant::KenntIhn(S);
	PRUEFE(Known >= 15 && Wait >= 1 && Wait * 2 < static_cast<int>(Streets().size()));
	FGame G; bool bKoffer = false; while (!G.StoryDone()) { PRUEFE(G.KnownInTown() == bKoffer); const std::string Id = G.Mission().Id; if (G.StoryLocked()) { G.StartJob(NextWar(G)); while (G.Active != -1) PlayStep(G, 0); } else PlayStep(G, 0); bKoffer |= Id == "koffer" && G.Mission().Id != Id; } PRUEFE(bKoffer);
	std::printf("Sprueche: %zu Saetze, %zu Zeichen, %d fuer den jungen Lucian. %d Gruesse und %d Strassengeschichten warten, bis ihn die Stadt kennt\n", Texts.size(), Chars, Young, Known, Wait);
}
/** Fuer den Stadtplan im Handbuch: Tueren in Metern der echten Stadt und der Ausschnitt der gemalten Karte. */
static void PrintMap()
{
	const auto Punkt = [](const char* Art, FPoint Plan, const std::string& Name) { const FPoint P = Lage(Plan).Ort; std::printf("%s %.0f %.0f %s\n", Art, static_cast<double>(P.X), static_cast<double>(P.Y), Name.c_str()); };
	std::printf("bild %.1f %.1f %.1f\n", static_cast<double>(kBildX), static_cast<double>(kBildY), static_cast<double>(kBildMeter));
	for (size_t I = 0; I < Shops().size(); ++I) Punkt("laden", ShopDoor(static_cast<int>(I)), Shops()[I].Name);
	for (size_t I = 0; I < Hideouts().size(); ++I) Punkt("versteck", HideoutDoor(static_cast<int>(I)), Hideouts()[I].Name);
	for (size_t I = 0; I < Estates().size(); ++I) Punkt(Estates()[I].Club ? "club" : "wohnung", EstateDoor(static_cast<int>(I)), Estates()[I].Name);
}
/** Lucian faengt bei null an und kommt langsam hoch. Alte Spielstaende behalten Geld und Wagen. */
static void TestPoor()
{
	FGame G; PRUEFE(G.Car == "halden6" && G.Owns("halden6")); while (G.InPast()) PlayStep(G, 0);
	PRUEFE(G.Mission().Id == "heimkehr" && G.Money == 12 && G.Car == "lastesel" && !G.Owns("halden6")); { FGame L; PRUEFE(L.Load(G.Save()) && L.Save() == G.Save() && L.Car == "lastesel" && !L.Owns("halden6")); }
	// Nur der Geschichte nach, ohne etwas zu kaufen: So viel darf er hoechstens haben
	const std::map<std::string, int> Most = {{"schatten", 120}, {"suppe", 60}, {"falk", 250}, {"saal", 1500}, {"richter", 6500}}; size_t Seen = 0; std::string Id; int64_t War = 0;
	while (!G.StoryDone())
	{
		if (G.Mission().Id != Id) { Id = G.Mission().Id; if (const auto M = Most.find(Id); M != Most.end()) { ++Seen; std::printf("  %-14s %lld Mark\n", Id.c_str(), static_cast<long long>(G.Money - War)); PRUEFE(G.Money - War <= M->second); } }
		const int64_t Vor = G.Money; if (G.StoryLocked()) { PRUEFE(G.StartJob(NextWar(G))); while (G.Active != -1) PlayStep(G, 0); War += G.Money - Vor; } else PlayStep(G, 0);
	}
	PRUEFE(Seen == Most.size()); std::printf("Arm: am Ende der Geschichte %lld Mark\n", static_cast<long long>(G.Money));
}
static void TestSave()
{
	TestOldSaves();
	FGame S; std::mt19937 R(4); ToStoryEnd(S, [&](const FStep&) { FGame L; PRUEFE(L.Load(S.Save())); PRUEFE(L.Save() == S.Save()); return static_cast<int>(R() % 6); });
	FGame G = S; G.Money = 500000; for (int I = 0; I < 8; ++I) G.HireGuard(); for (int P = 0; P < 40; ++P) G.OnPage(P); PRUEFE(G.StartJob(G.OpenJobs().front())); G.Money = 5000000; Shopping(G); PRUEFE(G.NextGun()); G.Quiet = true; G.Events = 12; Phoning(G);
	const std::string Good = G.Save(); FGame Keep = S; const std::string Before = Keep.Save();
	for (size_t I = 0; I + 1 < Good.size() - 1; I += 3) { PRUEFE(!Keep.Load(Good.substr(0, I))); PRUEFE(Keep.Save() == Before); }
	for (int I = 0; I < 12000; ++I) { std::string X = Good; X[R() % X.size()] = static_cast<char>(R() % 256); FGame L; if (L.Load(X)) { L.Objective(); L.IncomePerMinute(); L.RankTitle(); L.OpenJobs(); L.ShotStats(); L.OnShot(); L.NextGun(); L.OnTick(1.f); L.CarType(); L.Style(); L.Collection(); L.Followers(); L.EveningBalance(); Phoning(L); L.OnTick(700.f); L.Work(30.f); for (int Q = 0; Q < kLocations; ++Q) L.Collect(Q); Shopping(L); } }
	std::printf("Speichern: jeder Schritt ladbar, kaputte Daten werden abgelehnt\n");
}
static void TestBalance()
{
	std::mt19937 R(7); FGame G; ToStoryEnd(G, [](const FStep&) { return 0; });
	for (int I = 0; I < 40000; ++I) { switch (R() % 7) { case 0: G.HireGuard(); break; case 1: G.UpgradeGuard(R() % 12); break; case 2: G.UpgradeWeapon(); break; case 3: G.UpgradeVest(); break; case 4: G.ToggleGuard(R() % 12); break; case 5: G.UpgradeBusiness(static_cast<int>(R() % kLocations)); break; default: G.Money += static_cast<int>(R() % 90000); } PRUEFE(G.Money >= 0); PRUEFE(G.ActiveGuards() <= G.MaxActiveGuards()); PRUEFE(G.Weapon <= kMaxLevel && G.Vest <= kMaxLevel); }
	PRUEFE(G.Guards.size() == static_cast<size_t>(kMaxGuards)); PRUEFE(static_cast<int>(G.Businesses.size()) == kLocations);
	// Immer gleich einfach: von Stufe 1 bis 50, mit 0 bis 4 Bodyguards, vom kleinsten bis zum groessten Kampf
	double Lo = 1, Hi = 0, LoWin = 1;
	for (int Base : {3, 6, 10}) for (int Lv = 1; Lv <= kMaxLevel; Lv += 7) for (int NG = 0; NG <= 4; ++NG)
	{
		if (Base == 10 && NG == 0) continue; // so grosse Kaempfe gibt es erst mit Isaak
		FGame X; X.Weapon = X.Vest = Lv; for (int K = 0; K < NG; ++K) X.Guards.push_back({"G", static_cast<EGuard>(K), Lv, true});
		PRUEFE(std::fabs(X.EnemyStats().Health / X.BossStats().Damage - 3.f) < .001f);
		double Sum = 0; int Wins = 0; const int N = 300; for (int K = 0; K < N; ++K) { bool W = false; Sum += Fight(X, R, W, Base); Wins += W; }
		Lo = std::min(Lo, Sum / N); Hi = std::max(Hi, Sum / N); LoWin = std::min(LoWin, static_cast<double>(Wins) / N);
	}
	std::printf("Balance: Restleben %.0f-%.0f %%, schlechteste Siegquote %.1f %%\n", Lo * 100, Hi * 100, LoWin * 100); PRUEFE(LoWin > .97);
}
static void TestTime()
{
	// Reine Spielzeit: ein zuegiger Spieler, der jeden Weg direkt faehrt, nie stirbt, nie sucht und nie in Menues verweilt.
	FGame G; FClock C; double Mark = 0; const char* Name[] = {"Hauptstory", "Bezirkskriege", "Einzelauftraege", "Bodyguard-Geschichten", "Geschaefte", "Kopfgelder", "Kurierfahrten", "Grosse Coups", "Strassenrennen", "Kampfabende", "Bekannte"}; double Part[kJobKinds] = {}; double StoryOnly = 0; int Rounds = 0;
	const auto Run = [&](int Kind) { Mark = C.Hours(); const double Before = Mark; PlayMission(G, 0, &C); Part[Kind] += C.Hours() - Before; G.OnTick(1.f); if (++Rounds % 4 == 0) for (int L = 0; L < kLocations; ++L) G.Collect(L);   // alle paar Missionen eine Runde durch die Laeden, ohne Fahrzeit gerechnet
		for (int I = 0; I < 40; ++I) { G.HireGuard(); G.UpgradeWeapon(); G.UpgradeVest(); int Best = -1; for (int L = 0; L < kLocations; ++L) if (G.BusinessCost(L) > 0 && (Best < 0 || G.BusinessCost(L) < G.BusinessCost(Best))) Best = L; if (Best < 0 || !G.UpgradeBusiness(Best)) break; } };
	double MaxedAt = -1; int Loops = 0;
	while (G.StepIndex >= 0 && ++Loops < 2000)
	{
		if (G.StoryLocked()) { PRUEFE(G.StartJob(NextWar(G))); Run(1); }
		else if (!G.StoryDone()) Run(0);
		else if (!G.OpenJobs().empty()) { if (StoryOnly == 0) StoryOnly = C.Hours(); const int J = G.OpenJobs()[0]; G.StartJob(J); Run(Jobs()[static_cast<size_t>(J)].Kind); }
		else break;
		if (MaxedAt < 0 && G.Weapon == kMaxLevel) MaxedAt = C.Hours();
	}
	double PagesTime = 0; { std::set<int> Left; for (int I = 0; I < kPages; ++I) Left.insert(I); FPoint Hier{0.f, 0.f}; while (!Left.empty()) { int B = -1; float D = 1e9f; for (int I : Left) { const FPage P = Page(I); const float E = std::fabs(P.X - Hier.X) + std::fabs(P.Y - Hier.Y); if (E < D) { D = E; B = I; } } Hier = {Page(B).X, Page(B).Y}; Left.erase(B); PagesTime += D / C.Speed + 25; } PagesTime /= 3600; }
	for (int I = 0; I < kJobKinds; ++I) std::printf("  %-24s %5.1f h\n", Name[I], Part[I]);
	std::printf("  %-24s %5.1f h\n  %-24s %5.1f h\n", "120 Buchseiten", PagesTime, "GESAMT", C.Hours() + PagesTime);
	std::printf("  Nur der Story nach (mit noetigen Bezirken): %.1f h. Fahren %.1f h, Kampf %.1f h, Gespraeche %.1f h, Rest %.1f h\n", StoryOnly, C.Drive / 3600, C.Fight / 3600, C.Talk / 3600, C.Other / 3600);
	std::printf("  Respekt %d, Rang %d, Geld %lld, volle Kassen %d, Waffe Stufe %d, voll nach %.1f h\n", G.Respect, G.Rank(), static_cast<long long>(G.Money), [&] { int N = 0; for (int L = 0; L < kLocations; ++L) N += G.TillCap(L); return N; }(), G.Weapon, MaxedAt);
	PRUEFE(C.Hours() + PagesTime >= 40.0);
}
/** Zusammensitzen: Wer sich zu jemandem setzt, bekommt ein Gespraech. Geht alle Schritte "sit" der ganzen Geschichte durch. */
static void TestTable()
{
	// Auftraege: Wer mitfaehrt, bleibt dabei, bis er wieder einsteigt. Und nicht jeder Auftrag endet mit einer Schiesserei.
	{
		FGame H; int Fahrten = 0, Bleibt = 0, Friedlich = 0;
		for (size_t J = 0; J < Jobs().size(); ++J)
		{
			if (Jobs()[J].Kind != static_cast<int>(EJob::Auftrag)) continue;
			H.Active = static_cast<int>(J); std::string Gast; bool bKampf = false;
			for (size_t I = 0; I < Jobs()[J].Steps.size(); ++I)
			{
				const FStep& X = Jobs()[J].Steps[I]; H.StepIndex = static_cast<int>(I); bKampf = bKampf || X.Kind == EStep::Fight || X.Kind == EStep::Defend;
				if (X.Kind == EStep::Ride) { ++Fahrten; Gast = X.Who; PRUEFE(X.Who == Jobs()[J].Steps[0].Who && X.Location >= 0 && Jobs()[J].Steps[I - 1].Location != X.Location); }
				else if (!Gast.empty()) Bleibt += runde::Begleitet(H, Gast);
			}
			Friedlich += !bKampf;
		}
		std::printf("Auftraege: %d Mitfahrten, %d Schritte zusammen, %d ohne Kampf\n", Fahrten, Bleibt, Friedlich); PRUEFE(Fahrten >= 20 && Bleibt >= 8 && Friedlich >= 12);
	}
	// Wer mitfaehrt und unterwegs mitredet, geht am Halt nicht weg. Wer am Ziel redet, steht schon da.
	{
		namespace Rb = runde; FGame H; int Halt = 0, Da = 0;
		for (size_t M = 0; M < Missions().size(); ++M)
		{
			H.MissionIndex = static_cast<int>(M); const auto& Sch = H.Mission().Steps; std::string Faehrt;
			for (size_t I = 0; I < Sch.size(); ++I)
			{
				H.StepIndex = static_cast<int>(I); const FStep& X = Sch[I];
				if (X.Kind == EStep::Ride) Faehrt = X.Who;
				else if (X.Kind != EStep::Talk && X.Kind != EStep::Call) Faehrt.clear();
				if (X.Kind == EStep::Talk && !Faehrt.empty()) for (const FLine& L : X.Lines) if (L.Who == Faehrt) { ++Halt; PRUEFE(Rb::Begleitet(H, Faehrt)); break; }
				if (!Rb::Voraus(H).empty()) { ++Da; PRUEFE(X.Kind == EStep::Ride || X.Kind == EStep::Goto || X.Kind == EStep::Race); PRUEFE(Rb::Voraus(H) != "Mara Voss" || H.InPast()); }
			}
		}
		PRUEFE(Halt >= 2); PRUEFE(Da >= 8);
	}
	namespace Ru = runde; FGame G; for (const FMission& J : Jobs()) G.Done.insert(J.Id); int Sitze = 0, Gleich = 0, Saetze = 0;
	for (size_t I = 0; I < Missions().size(); ++I) for (size_t J = 0; J < Missions()[I].Steps.size(); ++J)
	{
		G.MissionIndex = static_cast<int>(I); G.StepIndex = static_cast<int>(J); const FStep& S = Missions()[I].Steps[J]; if (S.Kind != EStep::Sit) { PRUEFE(Ru::Naechster(G).empty()); continue; }
		++Sitze; const std::string N = Ru::Naechster(G); Gleich += !N.empty(); Saetze += !S.Lines.empty(); if (S.Gang == 1) continue; // oben im Zimmer ist er allein
		// Unten am Tisch oder auf der Bank: Es gibt eigene Saetze, oder es geht gleich mit einem Gespraech weiter
		PRUEFE(!S.Lines.empty() || !N.empty());
		if (!N.empty()) { PRUEFE(Ru::Lage(G, {N}, false) == Ru::ELage::Gleich); PRUEFE(Ru::Einladung(G, {"Anselm", N}) == "Zu " + N + " setzen"); PRUEFE(Ru::ImSitzen(G, Ru::ELage::Gleich).Tut == "Mit " + N + " sprechen"); }
		else PRUEFE(Ru::Lage(G, {"Anselm"}, false) == Ru::ELage::Still);
		PRUEFE(Ru::Lage(G, {"Anselm"}, true) == Ru::ELage::Spricht && Ru::Lage(G, {}, false) == Ru::ELage::Allein);
	}
	PRUEFE(Sitze > 10 && Gleich >= 3 && Saetze >= 6);
	std::printf("Zusammensitzen: %d Mal in der Geschichte, %d Mal gleich ins Gespraech, %d Mal mit eigenen Saetzen\n", Sitze, Gleich, Saetze);
}
int main(int N, char** A)
{
	const std::string T = N > 1 ? A[1] : "alles";
	if (T == "alles" || T == "story") TestStory();
	if (T == "alles" || T == "welt") TestWorld();
	if (T == "karte") { PrintMap(); return 0; }
	if (T == "alles" || T == "stadt") TestCity();
	if (T == "alles" || T == "handy") TestPhone();
	if (T == "alles" || T.rfind("waffe", 0) == 0) TestGuns(T.size() > 5 && T != "alles" ? T[5] - '0' : -1);
	if (T == "alles" || T == "speichern") TestSave();
	if (T == "alles" || T == "neustart") TestRestart();
	if (T == "alles" || T == "balance") TestBalance();
	if (T == "alles" || T == "arm") TestPoor();
	if (T == "alles" || T == "zeit") TestTime();
	if (T == "alles" || T == "ruhe") TestCalm();
	if (T == "alles" || T == "strasse") TestStreets();
	if (T == "alles" || T == "apps") TestApps();
	if (T == "alles" || T == "sprueche") TestQuips();
	if (T == "alles" || T == "runde") TestTable();
	std::printf("OK (%s): %d Pruefungen\n", T.c_str(), GChecks);
}
