// Prueft den Spielkern ohne Unreal (story, welt, speichern, balance, zeit; ohne Angabe alles): g++ -std=c++20 -ISource/TheCalloway/Core Tests/core_test.cpp Source/TheCalloway/Core/CallowayCore.cpp
#include "CallowayCore.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>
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
			PlayStep(G, static_cast<int>(GRng() % 6));
		}
		PRUEFE(G.StoryDone() && G.OpenJobs().empty() && G.Rank() == 12); for (int L = 0; L < kLocations; ++L) PRUEFE(G.BusinessCap(L) == kMaxBusiness);
		G.LeaveJob(); for (int I = 0; I < 40; ++I) { PRUEFE(G.StartEndless()); PlayMission(G, 0); PRUEFE(G.Active == -1); }
	}
	std::printf("Offene Welt: 12 zufaellige Spieler, alle schaffen 100 Prozent\n");
}
static void TestSave()
{
	FGame S; std::mt19937 R(4); ToStoryEnd(S, [&](const FStep&) { FGame L; PRUEFE(L.Load(S.Save())); PRUEFE(L.Save() == S.Save()); return static_cast<int>(R() % 6); });
	FGame G = S; G.Money = 500000; for (int I = 0; I < 8; ++I) G.HireGuard(); for (int P = 0; P < 40; ++P) G.OnPage(P); PRUEFE(G.StartJob(G.OpenJobs().front()));
	const std::string Good = G.Save(); FGame Keep = S; const std::string Before = Keep.Save();
	for (size_t I = 0; I + 1 < Good.size() - 1; I += 3) { PRUEFE(!Keep.Load(Good.substr(0, I))); PRUEFE(Keep.Save() == Before); }
	for (int I = 0; I < 12000; ++I) { std::string X = Good; X[R() % X.size()] = static_cast<char>(R() % 256); FGame L; if (L.Load(X)) { L.Objective(); L.IncomePerMinute(); L.RankTitle(); L.OpenJobs(); } }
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
	if (T == "alles" || T == "speichern") TestSave();
	if (T == "alles" || T == "balance") TestBalance();
	if (T == "alles" || T == "zeit") TestTime();
	std::printf("OK (%s): %d Pruefungen\n", T.c_str(), GChecks);
}
