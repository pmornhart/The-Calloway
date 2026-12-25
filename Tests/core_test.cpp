// Prueft den Spielkern ohne Unreal (story, welt, stadt, waffe0 bis waffe5, speichern, balance, zeit; ohne Angabe alles): g++ -std=c++20 -ISource/TheCalloway/Core Tests/core_test.cpp Source/TheCalloway/Core/*.cpp
#include "CallowayCore.h"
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
	const FStep S = G.Step(); const std::string Mission = G.Mission().Id; const int I = G.StepIndex, J = G.SideJobs; int Guard = 0;
	PRUEFE(!G.Objective().empty()); PRUEFE(S.Kind != EStep::Free);
	if (C)
	{
		C->Say(G.VisibleLines(S.Lines)); if (!S.Choices.empty()) { C->Talk += 5; C->Say(S.Choices[static_cast<size_t>(Choice) % S.Choices.size()].Reply); }
		switch (S.Kind)
		{
		case EStep::Goto: case EStep::Race: C->Go(S.Location); break;
		case EStep::Fight: { bool W = false; double T = 0; ::Fight(G, GRng, W, S.Amount, &T); C->Fight += std::max(T, 1.1 * G.EnemyCount(S.Amount)) + 5; break; }
		case EStep::Defend: C->Fight += S.Amount; break;
		case EStep::Watch: C->Other += S.Amount + 6; break;
		case EStep::Chase: C->Drive += 35; break;
		case EStep::Collect: C->Other += 5.0 * S.Amount; break;
		default: C->Other += 3; break;
		}
	}
	while (G.Mission().Id == Mission && G.StepIndex == I && G.SideJobs == J)
	{
		PRUEFE(++Guard < 5000);
		switch (S.Kind)
		{
		case EStep::Goto: PRUEFE(!G.OnArrived((S.Location + 1) % kLocations)); PRUEFE(G.OnArrived(S.Location)); break;
		case EStep::Race: PRUEFE(G.TimeLeft > 30.f); G.OnTick(1.f); if (Guard > 5) PRUEFE(G.OnArrived(S.Location)); break;
		case EStep::Fight: G.OnKill(); break;
		case EStep::Collect: G.OnCollect(); break;
		case EStep::Defend: case EStep::Watch: case EStep::Chase: { const float T = G.TimeLeft; PRUEFE(!G.OnTick(.5f, false)); PRUEFE(G.TimeLeft == T); G.OnTick(.5f); break; }
		default: PRUEFE(G.OnTalkDone(S.Choices.empty() ? -1 : Choice % static_cast<int>(S.Choices.size())));
		}
	}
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
	for (int I = 0; I < kPages; ++I) { const FPage P = Page(I); PRUEFE(Cells.insert({P.CellX, P.CellY}).second); PRUEFE(DistrictAt(P.CellX, P.CellY) == I / kPagesPerDistrict); }
	// Navi: von ueberall kommt man an, jede Teilstrecke liegt auf einer Strasse und Umwege bleiben klein
	const auto OnLine = [](float V) { return std::fabs(V / kCellMeters - std::round(V / kCellMeters)) < .001f; };
	std::uniform_real_distribution<float> UX(-1300.f, 1300.f), UY(-980.f, 980.f);
	for (int K = 0; K < 30000; ++K)
	{
		const FPoint From{UX(GRng), UY(GRng)}, To = K % 2 ? Doorstep(K / 2 % kLocations) : FPoint{UX(GRng), UY(GRng)}; const auto Way = Route(From, To); float Len = 0;
		PRUEFE(!Way.empty() && Way.size() <= 4);
		const FPoint End = NearestRoad(To); PRUEFE(std::fabs(Way.back().X - End.X) + std::fabs(Way.back().Y - End.Y) < .1f);
		for (size_t I = 1; I < Way.size(); ++I) { const FPoint A = Way[I - 1], B = Way[I]; PRUEFE((A.X == B.X && OnLine(A.X)) || (A.Y == B.Y && OnLine(A.Y))); Len += std::fabs(A.X - B.X) + std::fabs(A.Y - B.Y); }
		PRUEFE(Len <= std::fabs(Way[0].X - End.X) + std::fabs(Way[0].Y - End.Y) + 2 * kCellMeters);
	}
	for (int L = 0; L < kLocations; ++L) { const FPoint D = Doorstep(L), N = NearestRoad(D); PRUEFE(std::fabs(D.X - N.X) + std::fabs(D.Y - N.Y) < 10.f); }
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
	std::set<std::pair<int, int>> Used; for (const auto& L : Locations()) Used.insert({L.CellX, L.CellY}); for (int I = 0; I < kPages; ++I) Used.insert({Page(I).CellX, Page(I).CellY});
	std::set<int> Sold, Doors; int Sum = 0, Fame = 0; PRUEFE(Shops().size() == 20 && Hideouts().size() == kDistricts && Weapons().size() == 6 && Cars().size() == 8);
	for (size_t I = 0; I < Shops().size(); ++I)
	{
		const FShop& S = Shops()[I]; PRUEFE(S.Hello.size() == 2 && S.Thanks.size() == 1 && !S.Goods.empty() && S.CellX > 0 && S.CellX < kCellsX - 1 && S.CellY > 0 && S.CellY < kCellsY - 1);
		if (S.Location < 0) PRUEFE(Used.insert({S.CellX, S.CellY}).second);
		for (int G : S.Goods) Sold.insert(G);
		const FPoint D = ShopDoor(static_cast<int>(I)), N = NearestRoad(D); PRUEFE(std::fabs(D.X - N.X) + std::fabs(D.Y - N.Y) < 20.f); PRUEFE(!Route({0, 0}, D).empty());
	}
	PRUEFE(Sold.size() == Goods().size());
	for (const FGood& G : Goods()) { PRUEFE(G.Price > 0); if (G.Kind != EGood::Munition) { Sum += G.Price; Fame += G.Kind == EGood::Wagen ? 2 * G.Style : G.Style; } if (G.Kind == EGood::Waffe || G.Kind == EGood::Munition) PRUEFE(FindWeapon(G.Ref) > 0); if (G.Kind == EGood::Wagen) PRUEFE(FindCar(G.Ref) > 0); }
	for (const FHideout& H : Hideouts()) { PRUEFE(Doors.insert(Locations()[static_cast<size_t>(H.Location)].District).second); Sum += H.Price; }
	PRUEFE(Sum < 400000 && Fame <= 250);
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
	for (const auto* List : {&Missions(), &Jobs()}) for (const FMission& M : *List) for (const FStep& S : M.Steps) if (S.Kind == EStep::Fight || S.Kind == EStep::Defend) PRUEFE(S.Amount > 0);
	{
		FGame G = Rich; int Fights = 0; for (std::vector<int> Open = G.OpenJobs(); !Open.empty(); Open = G.OpenJobs()) for (int J : Open) { if (G.Money < 50000) G.Money += 1000000; if (!G.StartJob(J)) continue; const std::string Id = G.Mission().Id; while (G.Mission().Id == Id) { const EStep K = G.Step().Kind; if (K == EStep::Fight || K == EStep::Defend || K == EStep::Race || K == EStep::Watch || K == EStep::Chase) { ++Fights; PRUEFE(!G.PoliceOn()); G.Heat = 0; G.OnTick(1.f); G.OnShot(true); G.OnCrime(ECrime::Transporter); PRUEFE(G.Heat == 0.f); } PlayStep(G, 0); } }
		PRUEFE(Fights > 700);
	}
	// Ereignisse: jede Art kommt vor, jede endet genau dort, wo die Geschichte wartete
	std::map<std::string, int> Seen; FGame G; while (G.DistrictsOwned() < 1) { if (G.StoryLocked()) { G.StartJob(NextWar(G)); PlayMission(G, 0); } else PlayStep(G, 0); }
	while (G.Step().Kind != EStep::Goto && G.Step().Kind != EStep::Free) PlayStep(G, 0);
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
	int N = 0;
	for (const char* Name : {"neu", "auftrag", "endlos", "storyende", "posteingang", "alles"})
	{
		const std::string P = std::string("Tests/staende/v2_") + Name; std::ifstream A(P + ".sav", std::ios::binary), B(P + ".soll"); std::stringstream D; D << A.rdbuf(); PRUEFE(A.good() || !D.str().empty());
		long long Money = 0; int R = 0, Mi = 0, St = 0, Act = 0, Step = 0; size_t Do = 0, Pa = 0, Bu = 0, Gu = 0, In = 0; PRUEFE(static_cast<bool>(B >> Money >> R >> Mi >> St >> Do >> Pa >> Bu >> Gu >> In >> Act >> Step));
		FGame G; PRUEFE(G.Load(D.str())); if (Act == -2) { Act = -1; Step = St; }
		PRUEFE(G.Money == Money && G.Respect == R && G.MissionIndex == Mi && G.StoryStep == St && G.Done.size() == Do && G.Pages.size() == Pa && G.Businesses.size() == Bu && G.Guards.size() == Gu && G.Inbox.size() == In && G.Active == Act && G.StepIndex == Step);
		PRUEFE(G.Gun().Id == "pistole" && G.CanShoot() && G.Car == "halden6" && G.Home == "reiher"); FGame L; PRUEFE(L.Load(G.Save())); PRUEFE(L.Save() == G.Save()); ++N;
	}
	for (const char* Name : {"neu", "laeden", "storyende"})
	{
		const std::string P = std::string("Tests/staende/v3_") + Name; std::ifstream A(P + ".sav", std::ios::binary), B(P + ".soll"); std::stringstream D; D << A.rdbuf();
		long long Money = 0; int R = 0, Mi = 0, St = 0, Act = 0, Step = 0; size_t Do = 0, Pa = 0, Bu = 0, Gu = 0, In = 0; PRUEFE(static_cast<bool>(B >> Money >> R >> Mi >> St >> Do >> Pa >> Bu >> Gu >> In >> Act >> Step));
		FGame G; PRUEFE(G.Load(D.str())); PRUEFE(G.Money == Money && G.Respect == R && G.MissionIndex == Mi && G.StoryStep == St && G.Done.size() == Do && G.Pages.size() == Pa && G.Businesses.size() == Bu && G.Guards.size() == Gu && G.Inbox.size() == In && G.Active == Act && G.StepIndex == Step);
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
		const FPoint D = EstateDoor(static_cast<int>(I)); PRUEFE(static_cast<int>(std::floor(D.X / kCellMeters + kCellsX * .5f)) == E.CellX && static_cast<int>(std::floor(D.Y / kCellMeters + kCellsY * .5f)) == E.CellY);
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
	FGame P; P.Money = 100; const int Villa = FindEstate("villa"); PRUEFE(P.RentEstate(Villa) && !P.RentEstate(Villa)); for (int I = 0; I < 700; ++I) P.OnTick(1.f); PRUEFE(P.Money >= 0 && P.Evenings == 1 && P.Holds(Villa)); PRUEFE(P.EnterEstate(Villa) && P.Home == "villa"); PRUEFE(P.LeaveEstate(Villa) && P.Home == "reiher");
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) { FGame X; X.Money = 1000000; const int64_t M = X.Money; int64_t Paid = 0; while (X.ShareCost(I) > 0) { Paid += X.ShareCost(I); PRUEFE(X.BuyShare(I)); } PRUEFE(Paid == Estates()[static_cast<size_t>(I)].Price && !X.BuyShare(I)); const int Ruf = X.Respect; PRUEFE(X.LeaveEstate(I) && X.Money < M); while (X.ShareCost(I) > 0) X.BuyShare(I); PRUEFE(X.Respect == Ruf); }
	// Clubs: Pacht und Anteile lohnen sich immer, im Schnitt genau so viel wie angezeigt
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) if (Estates()[static_cast<size_t>(I)].Club) for (int Share = 0; Share <= 4; ++Share)
	{
		FGame X; X.Money = 10000000; if (Share == 0) X.RentEstate(I); for (int K = 0; K < Share; ++K) X.BuyShare(I);
		const int Say = X.EveningBalance(); PRUEFE(Say > 0); const int64_t M = X.Money; int64_t Last = M; for (int E = 0; E < 62; ++E) { for (int T = 0; T < static_cast<int>(kEveningSeconds); ++T) X.OnTick(1.f); X.Notices.clear(); PRUEFE(X.Money > Last); Last = X.Money; }
		const double Mean = static_cast<double>(X.Money - M) / 62.0; PRUEFE(std::fabs(Mean / Say - 1.0) < .02); PRUEFE(X.Party(I) && !X.Party(I)); PRUEFE(X.UpgradeClub(I) && X.EveningBalance() > Say);
	}
	// Immer gleich leicht: nichts davon macht staerker. Und alles uebersteht das Speichern.
	G.Money = 50000000; Phoning(G); PRUEFE(G.BossStats().Health == Boss.Health && G.BossStats().Damage == Boss.Damage && G.EnemyStats().Health == Enemy.Health && G.EnemyStats().Damage == Enemy.Damage);
	End.Money = 50000000; Phoning(End); for (int I = 0; I < 900; ++I) End.OnTick(1.f);
	FGame L; PRUEFE(L.Load(End.Save())); PRUEFE(L.Save() == End.Save() && L.Property.size() == End.Property.size() && L.Radio == "neon" && L.Home == End.Home && L.Followers() == End.Followers());
	std::printf("Handy: %zu Chats, %zu Beitraege, %zu Sender, %zu Wohnungen und Clubs\n", Chats().size(), Posts().size(), Stations().size(), Estates().size());
}
/** Daten fuer den Stadtplan im Handbuch: Bezirke, Orte, Laeden, Verstecke. */
static void PrintMap()
{
	for (int Y = 0; Y < kCellsY; ++Y) { std::printf("feld"); for (int X = 0; X < kCellsX; ++X) std::printf(" %d", DistrictAt(X, Y)); std::printf("\n"); }
	for (const FDistrict& D : Districts()) std::printf("bezirk %s\n", D.Name.c_str());
	for (const FLocation& L : Locations()) std::printf("ort %d %d\n", L.CellX, L.CellY);
	for (const FShop& S : Shops()) std::printf("laden %d %d %s\n", S.CellX, S.CellY, S.Name.c_str());
	for (const FHideout& H : Hideouts()) { const FLocation& L = Locations()[static_cast<size_t>(H.Location)]; std::printf("versteck %d %d %s\n", L.CellX, L.CellY, H.Name.c_str()); }
	for (const FEstate& E : Estates()) std::printf("%s %d %d %s\n", E.Club ? "club" : "wohnung", E.CellX, E.CellY, E.Name.c_str());
}
static void TestSave()
{
	TestOldSaves();
	FGame S; std::mt19937 R(4); ToStoryEnd(S, [&](const FStep&) { FGame L; PRUEFE(L.Load(S.Save())); PRUEFE(L.Save() == S.Save()); return static_cast<int>(R() % 6); });
	FGame G = S; G.Money = 500000; for (int I = 0; I < 8; ++I) G.HireGuard(); for (int P = 0; P < 40; ++P) G.OnPage(P); PRUEFE(G.StartJob(G.OpenJobs().front())); G.Money = 5000000; Shopping(G); PRUEFE(G.NextGun()); G.Quiet = true; G.Events = 12; Phoning(G);
	const std::string Good = G.Save(); FGame Keep = S; const std::string Before = Keep.Save();
	for (size_t I = 0; I + 1 < Good.size() - 1; I += 3) { PRUEFE(!Keep.Load(Good.substr(0, I))); PRUEFE(Keep.Save() == Before); }
	for (int I = 0; I < 12000; ++I) { std::string X = Good; X[R() % X.size()] = static_cast<char>(R() % 256); FGame L; if (L.Load(X)) { L.Objective(); L.IncomePerMinute(); L.RankTitle(); L.OpenJobs(); L.ShotStats(); L.OnShot(); L.NextGun(); L.OnTick(1.f); L.CarType(); L.Style(); L.Collection(); L.Followers(); L.EveningBalance(); Phoning(L); L.OnTick(700.f); Shopping(L); } }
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
	FGame G; FClock C; double Mark = 0; const char* Name[] = {"Hauptstory", "Bezirkskriege", "Einzelauftraege", "Bodyguard-Geschichten", "Geschaefte", "Kopfgelder", "Kurierfahrten", "Grosse Coups", "Strassenrennen", "Kampfabende"}; double Part[kJobKinds] = {}; double StoryOnly = 0;
	const auto Run = [&](int Kind) { Mark = C.Hours(); const double Before = Mark; PlayMission(G, 0, &C); Part[Kind] += C.Hours() - Before; G.OnTick(1.f); G.Money += static_cast<int64_t>(G.IncomePerMinute() * (C.Hours() - Before) * 60.0);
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
	double PagesTime = 0; { std::set<int> Left; for (int I = 0; I < kPages; ++I) Left.insert(I); int X = 12, Y = 12; while (!Left.empty()) { int B = -1, D = 999; for (int I : Left) { const FPage P = Page(I); const int E = std::abs(P.CellX - X) + std::abs(P.CellY - Y); if (E < D) { D = E; B = I; } } X = Page(B).CellX; Y = Page(B).CellY; Left.erase(B); PagesTime += static_cast<float>(D) * kCellMeters / C.Speed + 25; } PagesTime /= 3600; }
	for (int I = 0; I < kJobKinds; ++I) std::printf("  %-24s %5.1f h\n", Name[I], Part[I]);
	std::printf("  %-24s %5.1f h\n  %-24s %5.1f h\n", "120 Buchseiten", PagesTime, "GESAMT", C.Hours() + PagesTime);
	std::printf("  Nur der Story nach (mit noetigen Bezirken): %.1f h. Fahren %.1f h, Kampf %.1f h, Gespraeche %.1f h, Rest %.1f h\n", StoryOnly, C.Drive / 3600, C.Fight / 3600, C.Talk / 3600, C.Other / 3600);
	std::printf("  Respekt %d, Rang %d, Geld %lld, Einnahmen %d/min, Waffe Stufe %d, voll nach %.1f h\n", G.Respect, G.Rank(), static_cast<long long>(G.Money), G.IncomePerMinute(), G.Weapon, MaxedAt);
	PRUEFE(C.Hours() + PagesTime >= 40.0);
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
	if (T == "alles" || T == "balance") TestBalance();
	if (T == "alles" || T == "zeit") TestTime();
	std::printf("OK (%s): %d Pruefungen\n", T.c_str(), GChecks);
}
