#include "CallowayCore.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace calloway
{
#include "StoryData.inl"

/** Liest die flache Liste aus StoryData.inl. Reihenfolge wie in Tools/story_bauen.py. */
struct FStoryReader
{
	size_t At = 0;
	std::vector<std::string> Chapters; std::vector<int> Need; std::vector<FDistrict> Districts; std::vector<FLocation> Locations; std::vector<FMission> Missions, Jobs;
	std::vector<FWeapon> Weapons; std::vector<FCarType> Cars; std::vector<FGood> Goods; std::vector<FShop> Shops; std::vector<FHideout> Hideouts; std::vector<int> Crimes; std::vector<FEndless> Endless; std::vector<FEventType> Events; FPoliceTalk Police;
	std::vector<FChat> Chats; std::vector<FPost> Posts; std::vector<FStation> Stations; std::vector<FEstate> Estates;
	std::string S() { return GData[At++]; }
	int N() { return std::atoi(GData[At++]); }
	template <class F> void List(F&& Read) { for (int I = N(); I > 0; --I) Read(); }
	FLine Line() { FLine L; L.Cond = S(); L.Who = S(); L.Text = S(); L.Voice = S(); return L; }
	FChoice Choice()
	{
		FChoice C; C.Text = S(); C.Voice = S(); C.Money = N(); C.Respect = N(); C.Loyalty = N(); C.Falk = N(); C.Flag = S();
		List([&] { C.Reply.push_back(Line()); }); return C;
	}
	FStep Step()
	{
		FStep X; X.Kind = static_cast<EStep>(N()); X.Cond = S(); X.Goal = S(); X.Location = N(); X.Amount = N(); X.Gang = N(); X.Who = S();
		List([&] { X.Lines.push_back(Line()); }); List([&] { X.Choices.push_back(Choice()); }); return X;
	}
	FMission Mission()
	{
		FMission M; M.Id = S(); M.Title = S(); M.Brief = S(); M.Chapter = N(); M.Money = N(); M.Respect = N();
		List([&] { M.Steps.push_back(Step()); }); List([&] { M.Sms.push_back(Line()); }); List([&] { M.Own.push_back(N()); });
		M.GuardName = S(); M.GuardClass = N(); M.Kind = N(); M.District = N(); M.After = S(); M.Friend = S(); M.Place = N(); return M;
	}
	FStoryReader()
	{
		List([&] { Chapters.push_back(S()); Need.push_back(N()); });
		List([&] { FDistrict D; D.Id = S(); D.Name = S(); D.Gang = S(); D.Chief = S(); D.Find = S(); Districts.push_back(D); });
		List([&] { FLocation L; L.Id = S(); L.Name = S(); L.CellX = N(); L.CellY = N(); L.Business = S(); L.Price = N(); L.Income = N(); L.District = N(); Locations.push_back(L); });
		List([&] { Missions.push_back(Mission()); }); List([&] { Jobs.push_back(Mission()); });
		const auto Lines = [&](std::vector<FLine>& L) { List([&] { L.push_back(Line()); }); };
		const auto Steps = [&](std::vector<FStep>& L) { List([&] { L.push_back(Step()); }); };
		List([&] { FWeapon W; W.Id = S(); W.Name = S(); W.Hits = N(); W.IntervalMs = N(); W.Magazine = N(); W.ReloadMs = N(); W.Pack = N(); W.PackPrice = N(); W.MaxAmmo = N(); W.Price = N(); W.Noise = N(); W.Form = N(); Weapons.push_back(W); });
		List([&] { FCarType C; C.Id = S(); C.Name = S(); C.Price = N(); C.Form = N(); C.Color = N(); C.TopKmh = N(); C.Accel = N(); C.Turn = N(); C.Style = N(); Cars.push_back(C); });
		List([&] { FGood G; G.Id = S(); G.Name = S(); G.Kind = static_cast<EGood>(N()); G.Price = N(); G.Style = N(); G.Ref = S(); G.Color = N(); Goods.push_back(G); });
		List([&] { FShop X; X.Id = S(); X.Name = S(); X.Sign = S(); X.Kind = static_cast<EShop>(N()); X.Location = N(); X.CellX = N(); X.CellY = N(); X.Keeper = S(); Lines(X.Hello); Lines(X.Thanks); List([&] { X.Goods.push_back(N()); }); Shops.push_back(X); });
		List([&] { FHideout H; H.Id = S(); H.Name = S(); H.Location = N(); H.Price = N(); Hideouts.push_back(H); });
		List([&] { Crimes.push_back(N()); });
		List([&] { FEndless E; E.Title = S(); Steps(E.Steps); Endless.push_back(E); });
		List([&] { FEventType E; E.Id = S(); E.Title = S(); E.Weight = N(); E.Money = N(); E.PerRank = N(); E.Respect = N(); Steps(E.Steps); List([&] { E.Calls.emplace_back(); Lines(E.Calls.back()); }); Events.push_back(E); });
		Lines(Police.Shouts); Lines(Police.Arrest); List([&] { Police.Bribe.emplace_back(); Lines(Police.Bribe.back()); }); Lines(Police.Home);
		List([&] { FChat X; X.Id = S(); X.Who = S(); X.After = S(); X.Text = S(); List([&] { FChatReply R; R.Text = S(); R.Answer = S(); R.Money = N(); R.Respect = N(); R.Loyalty = N(); R.Falk = N(); X.Replies.push_back(R); }); Chats.push_back(X); });
		List([&] { FPost X; X.Id = S(); X.Who = S(); X.After = S(); X.Likes = N(); X.Picture = S(); X.Text = S(); X.Reply = S(); X.Own = N() != 0; Lines(X.Comments); Posts.push_back(X); });
		List([&] { FStation X; X.Id = S(); X.Name = S(); X.Host = S(); X.Sound = S(); X.Text = S(); Stations.push_back(X); });
		List([&] { FEstate X; X.Id = S(); X.Name = S(); X.Club = N() != 0; X.CellX = N(); X.CellY = N(); X.Price = N(); X.Rent = N(); X.Profit = N(); X.Text = S(); Estates.push_back(X); });
	}
};
static const FStoryReader GStory;
static const std::vector<std::string>& GChapters = GStory.Chapters;
static const std::vector<int>& GNeed = GStory.Need;
static const std::vector<FDistrict>& GDistricts = GStory.Districts;
static const std::vector<FLocation>& GLocations = GStory.Locations;
static const std::vector<FMission>& GMissions = GStory.Missions;
static const std::vector<FMission>& GJobs = GStory.Jobs;

const std::vector<std::string>& Chapters() { return GChapters; }
const std::vector<FMission>& Missions() { return GMissions; }
const std::vector<FLocation>& Locations() { return GLocations; }
const std::vector<FDistrict>& Districts() { return GDistricts; }
const std::vector<FMission>& Jobs() { return GJobs; }
const std::vector<FWeapon>& Weapons() { return GStory.Weapons; }
const std::vector<FCarType>& Cars() { return GStory.Cars; }
const std::vector<FGood>& Goods() { return GStory.Goods; }
const std::vector<FShop>& Shops() { return GStory.Shops; }
const std::vector<FHideout>& Hideouts() { return GStory.Hideouts; }
const std::vector<FEndless>& EndlessTypes() { return GStory.Endless; }
const std::vector<FEventType>& EventTypes() { return GStory.Events; }
const std::vector<FChat>& Chats() { return GStory.Chats; }
const std::vector<FPost>& Posts() { return GStory.Posts; }
const std::vector<FStation>& Stations() { return GStory.Stations; }
const std::vector<FEstate>& Estates() { return GStory.Estates; }
const FPoliceTalk& PoliceTalk() { return GStory.Police; }
int CrimeHeat(ECrime C) { return GStory.Crimes[static_cast<size_t>(C)]; }
int DistrictAt(int X, int Y)
{
	static const std::map<int, int> M = [] { std::map<int, int> R; for (const auto& L : GLocations) R[L.CellY / 8 * 4 + L.CellX / 8] = L.District; return R; }();
	const auto I = M.find(std::clamp(Y / 8, 0, 2) * 4 + std::clamp(X / 8, 0, 3)); return I == M.end() ? 0 : I->second;
}
static bool IsLocationCell(int X, int Y) { return std::any_of(GLocations.begin(), GLocations.end(), [&](const FLocation& L) { return L.CellX == X && L.CellY == Y; }); }
FPage Page(int I)
{
	// Je Bezirk zehn feste Verstecke in den Gassen zwischen den Haeusern, nie zweimal derselbe Block.
	static const std::vector<FPage> All = [] {
		std::vector<FPage> R; const float Off[5][2] = {{0, 0}, {0, 22}, {0, -22}, {22, 0}, {-22, 0}};
		for (int D = 0; D < kDistricts; ++D)
		{
			int BX = 0, BY = 0; for (const auto& L : GLocations) if (L.District == D) { BX = L.CellX / 8 * 8; BY = L.CellY / 8 * 8; }
			for (int N = 0, K = D * 11; N < kPagesPerDistrict; K += 27)
			{
				while (IsLocationCell(BX + K % 64 % 8, BY + K % 64 / 8)) ++K;
				const int X = BX + K % 64 % 8, Y = BY + K % 64 / 8;
				if (std::any_of(R.begin(), R.end(), [&](const FPage& P) { return P.CellX == X && P.CellY == Y; })) { K -= 26; continue; }
				R.push_back({X, Y, Off[(N + D) % 5][0], Off[(N + D) % 5][1]}); ++N;
			}
		}
		return R; }();
	return All[static_cast<size_t>(std::clamp(I, 0, kPages - 1))];
}
float RouteMeters(int A, int B)
{
	const FLocation& P = GLocations[static_cast<size_t>(A)]; const FLocation& Q = GLocations[static_cast<size_t>(B)];
	return static_cast<float>(std::abs(P.CellX - Q.CellX) + std::abs(P.CellY - Q.CellY)) * kCellMeters;
}
FPoint Doorstep(int L)
{
	const FLocation& X = GLocations[static_cast<size_t>(std::clamp(L, 0, kLocations - 1))];
	return {(static_cast<float>(X.CellX) + .5f - kCellsX * .5f) * kCellMeters, (static_cast<float>(X.CellY) - kCellsY * .5f) * kCellMeters + 8.f};
}
static float Line(float V, int Cells) { const float H = static_cast<float>(Cells) * .5f; return std::clamp(std::round(V / kCellMeters), -H, H) * kCellMeters; }
FPoint NearestRoad(FPoint P)
{
	P.X = std::clamp(P.X, -kCellsX * .5f * kCellMeters, kCellsX * .5f * kCellMeters); P.Y = std::clamp(P.Y, -kCellsY * .5f * kCellMeters, kCellsY * .5f * kCellMeters);
	const float LX = Line(P.X, kCellsX), LY = Line(P.Y, kCellsY);
	return std::fabs(P.X - LX) < std::fabs(P.Y - LY) ? FPoint{LX, P.Y} : FPoint{P.X, LY};
}
std::vector<FPoint> Route(FPoint From, FPoint To)
{
	const FPoint A = NearestRoad(From), B = NearestRoad(To); std::vector<FPoint> R{A};
	const auto Add = [&](float X, float Y) { if (std::fabs(R.back().X - X) + std::fabs(R.back().Y - Y) > .01f) R.push_back({X, Y}); };
	const bool AOnX = A.Y == Line(A.Y, kCellsY), BOnX = B.Y == Line(B.Y, kCellsY); // liegt auf einer Querstrasse
	if (AOnX && BOnX && A.Y != B.Y)
	{
		float L = Line(A.X, kCellsX), Best = 1e9f; // guenstigste Laengsstrasse zum Abbiegen
		for (int I = 0; I <= kCellsX; ++I) { const float C = (static_cast<float>(I) - kCellsX * .5f) * kCellMeters, D = std::fabs(C - A.X) + std::fabs(C - B.X); if (D < Best) { Best = D; L = C; } }
		Add(L, A.Y); Add(L, B.Y);
	}
	else if (!AOnX && !BOnX && A.X != B.X)
	{
		float L = Line(A.Y, kCellsY), Best = 1e9f;
		for (int I = 0; I <= kCellsY; ++I) { const float C = (static_cast<float>(I) - kCellsY * .5f) * kCellMeters, D = std::fabs(C - A.Y) + std::fabs(C - B.Y); if (D < Best) { Best = D; L = C; } }
		Add(A.X, L); Add(B.X, L);
	}
	else if (AOnX && !BOnX) Add(B.X, A.Y);
	else if (!AOnX && BOnX) Add(A.X, B.Y);
	Add(B.X, B.Y);
	return R;
}
const char* GangName(int G)
{
	static const char* N[] = {"Kr\303\244hen", "Saal-Syndikat", "Maskierte"};
	return G < 0 || G >= 3 + kDistricts ? N[2] : G < 3 ? N[G] : GDistricts[static_cast<size_t>(G - 3)].Gang.c_str();
}
const char* GuardClassName(EGuard C) { static const char* N[] = {"Leibw\303\244chter", "Scharfsch\303\274tze", "Schl\303\244ger", "Sanit\303\244ter"}; return N[static_cast<int>(C) & 3]; }

std::vector<FStep> FillSteps(const std::vector<FStep>& In, const std::map<int, int>& Places, int Gang)
{
	std::vector<FStep> R = In;
	for (FStep& S : R)
	{
		const auto P = Places.find(S.Location); if (P != Places.end()) S.Location = P->second;
		if (const size_t A = S.Goal.find('$'); A != std::string::npos && S.Location >= 0) S.Goal.replace(A, 1, GLocations[static_cast<size_t>(S.Location)].Name);
		if (const size_t A = S.Goal.find('%'); A != std::string::npos) S.Goal.replace(A, 1, GangName(Gang));
		S.Gang = Gang;
	}
	return R;
}

FGame::FGame() { EnterStep(); }

const FMission& FGame::Mission() const
{
	if (Active >= 0) return GJobs[static_cast<size_t>(Active)];
	if (Active == -3) return Event;
	if (Active == -1)
	{
		if (!StoryDone() && !StoryLocked()) return GMissions[static_cast<size_t>(MissionIndex)];
		static const auto Roam = [](const char* Title, const char* Brief, const char* Goal) { FMission M{"frei", Title, Brief, 0, 0, 0, {}, {}, {}, "", 0, 0, -1, "", "", -1}; M.Steps.push_back({EStep::Free, "", Goal, -1, 0, 0, "", {}, {}}); return M; };
		static const FMission Wait = Roam("Freies Spiel", "Das n\303\244chste Kapitel beginnt, sobald dir genug Bezirke geh\303\266ren.", "W\303\244hle im Telefon einen Auftrag");
		static const FMission End = Roam("Port Halden geh\303\266rt dir", "Die Geschichte ist erz\303\244hlt. Die Stadt hat trotzdem noch zu tun f\303\274r dich.", "W\303\244hle im Telefon einen Auftrag");
		return StoryDone() ? End : Wait;
	}
	if (SideBuilt != SideJobs)
	{
		// Endlose Auftraege, reproduzierbar aus der Auftragsnummer.
		const FEndless& T = EndlessTypes()[static_cast<size_t>(SideJobs) % EndlessTypes().size()]; const int Loc = (SideJobs * 23 + 7) % kLocations;
		Side = FMission{"auftrag", T.Title, "Auftrag am Ort: " + GLocations[static_cast<size_t>(Loc)].Name, 0, 2000 + 250 * Rank(), 10, FillSteps(T.Steps, {{-6, Loc}, {-7, (Loc + 23) % kLocations}, {-8, (Loc + 46) % kLocations}}, SideJobs % 3), {}, {}, "", 0, 2, -1, "", "", -1};
		SideBuilt = SideJobs;
	}
	return Side;
}

int FGame::MissionLocation() const
{
	const auto& S = Mission().Steps;
	for (int I = StepIndex; I >= 0; --I) if (S[static_cast<size_t>(I)].Location >= 0) return S[static_cast<size_t>(I)].Location;
	return -1;
}

std::string FGame::Objective() const
{
	const FStep& S = Step();
	switch (S.Kind)
	{
	case EStep::Call: return "Geh ans Telefon: " + S.Who;
	case EStep::Fight: return S.Goal + " (" + std::to_string(Progress) + "/" + std::to_string(EnemyCount(S.Amount)) + ")";
	case EStep::Collect: return S.Goal + " (" + std::to_string(Progress) + "/" + std::to_string(S.Amount) + ")";
	case EStep::Defend: case EStep::Race: case EStep::Watch: case EStep::Chase: return S.Goal + " (" + std::to_string(static_cast<int>(std::ceil(TimeLeft))) + " s)";
	case EStep::Free: return StoryLocked() ? "Erobere Bezirke: " + std::to_string(DistrictsOwned()) + " von " + std::to_string(DistrictsNeeded()) : S.Goal;
	default: return S.Goal;
	}
}

bool FGame::Holds(const std::string& C) const
{
	if (C.empty()) return true;
	return C[0] == '!' ? Flags.count(C.substr(1)) == 0 : Flags.count(C) != 0;
}
std::vector<FLine> FGame::VisibleLines(const std::vector<FLine>& In) const
{
	std::vector<FLine> Out;
	for (const FLine& L : In) if (Holds(L.Cond)) Out.push_back(L);
	return Out;
}

void FGame::EnterStep()
{
	while (StepIndex < static_cast<int>(Mission().Steps.size()) && !Holds(Step().Cond)) ++StepIndex;
	if (StepIndex >= static_cast<int>(Mission().Steps.size())) { FinishMission(); return; }
	Progress = 0;
	const FStep& S = Step();
	TimeLeft = S.Kind == EStep::Defend || S.Kind == EStep::Watch ? static_cast<float>(S.Amount) : S.Kind == EStep::Chase ? kChaseSeconds : 0.f;
	if (S.Kind == EStep::Race)
	{
		// Grosszuegige Uhr: 32 km/h reichen, ein Auto faehrt mehr als doppelt so schnell.
		int From = S.Location; for (int I = StepIndex - 1; I >= 0; --I) if (Mission().Steps[static_cast<size_t>(I)].Location >= 0) { From = Mission().Steps[static_cast<size_t>(I)].Location; break; }
		TimeLeft = 45.f + (From == S.Location ? 1500.f : RouteMeters(From, S.Location)) / 9.f;
	}
}
void FGame::Advance() { ++StepIndex; EnterStep(); }

void FGame::FinishMission()
{
	const FMission M = Mission();
	Money += M.Money; Respect += M.Respect;
	Notices.push_back({"Mission erf\303\274llt: " + M.Title, "+" + std::to_string(M.Money) + " Mark, +" + std::to_string(M.Respect) + " Respekt"});
	for (int L : M.Own) if (Businesses.emplace(L, 1).second)
		Notices.push_back({"Neues Revier: " + Locations()[static_cast<size_t>(L)].Name, "+" + std::to_string(Locations()[static_cast<size_t>(L)].Income) + " Mark pro Minute"});
	if (!M.GuardName.empty() && std::none_of(Guards.begin(), Guards.end(), [&](const FGuard& G) { return G.Name == M.GuardName; }))
	{
		Guards.push_back({M.GuardName, static_cast<EGuard>(M.GuardClass), std::max(1, Rank()), ActiveGuards() < MaxActiveGuards()});
		Notices.push_back({"Neuer Bodyguard", M.GuardName});
	}
	for (const FLine& L : VisibleLines(M.Sms)) Inbox.push_back({L.Who, L.Text, false});
	if (Active >= 0)
	{
		const int Before = DistrictsOwned(); const bool bLocked = StoryLocked(); Done.insert(M.Id);
		if (M.Kind == static_cast<int>(EJob::Treue)) for (FGuard& G : Guards) if (G.Name == M.Friend) { G.Level = std::min(kMaxLevel, G.Level + 3); Notices.push_back({G.Name + " vertraut dir noch mehr", "+3 Stufen"}); }
		if (DistrictsOwned() > Before) Notices.push_back({"Bezirk erobert: " + GDistricts[static_cast<size_t>(M.District)].Name, std::to_string(DistrictsOwned()) + " von " + std::to_string(kDistricts) + " Bezirken geh\303\266ren dir"});
		if (M.Kind == static_cast<int>(EJob::Geschaeft)) { int& L = Businesses[M.Place]; L = std::min(kMaxBusiness, L + 1); Notices.push_back({GLocations[static_cast<size_t>(M.Place)].Name + ": Stufe " + std::to_string(L), "Der Laden l\303\244uft besser denn je."}); }
		if (bLocked && !StoryLocked()) Notices.push_back({"Die Geschichte geht weiter", GChapters[static_cast<size_t>(GMissions[static_cast<size_t>(MissionIndex)].Chapter - 1)]});
		Active = -1; StepIndex = StoryStep;
	}
	else if (Active == -2) { ++SideJobs; Active = -1; StepIndex = StoryStep; }
	else if (Active == -3)
	{
		// Der Geldtransporter hat ein Nachspiel: abhaengen oder freikaufen.
		const std::string& Id = EventTypes()[static_cast<size_t>(EventType)].Id; Owned.insert("ereignis_" + Id); Active = -1; StepIndex = StoryStep;
		if (Id == "transporter") { Heat = std::max(Heat, static_cast<float>(CrimeHeat(ECrime::Transporter))); Grace = 5.f; }
	}
	else { ++MissionIndex; StepIndex = StoryStep = 0; }
	EnterStep();
}

bool FGame::Finished(const std::string& Id) const
{
	if (Id.empty() || Done.count(Id)) return true;
	for (int I = 0; I < MissionIndex; ++I) if (GMissions[static_cast<size_t>(I)].Id == Id) return true;
	return false;
}
bool FGame::OwnsDistrict(int D) const { return D >= 0 && D < kDistricts && Done.count(GDistricts[static_cast<size_t>(D)].Id + "_8") != 0; }
int FGame::DistrictsOwned() const { int N = 0; for (int D = 0; D < kDistricts; ++D) N += OwnsDistrict(D); return N; }
int FGame::DistrictsNeeded() const { return StoryDone() ? 0 : GNeed[static_cast<size_t>(GMissions[static_cast<size_t>(MissionIndex)].Chapter - 1)]; }
bool FGame::JobOpen(int J) const
{
	if (J < 0 || J >= static_cast<int>(GJobs.size())) return false;
	const FMission& M = GJobs[static_cast<size_t>(J)];
	return !Done.count(M.Id) && Finished(M.After) && (M.Place < 0 || Businesses.count(M.Place)) && (M.Friend.empty() || std::any_of(Guards.begin(), Guards.end(), [&](const FGuard& G) { return G.Name == M.Friend; }));
}
std::vector<int> FGame::OpenJobs() const { std::vector<int> R; for (int J = 0; J < static_cast<int>(GJobs.size()); ++J) if (JobOpen(J)) R.push_back(J); return R; }
void FGame::Switch(int To, int AtStep) { if (Active == -1) StoryStep = StepIndex; Active = To; StepIndex = AtStep; EnterStep(); }
bool FGame::StartJob(int J) { if (J == Active || !JobOpen(J)) return false; Switch(J, 0); return true; }
bool FGame::StartEndless() { if (Active == -2 || DistrictsOwned() == 0) return false; Switch(-2, 0); return true; }
bool FGame::LeaveJob() { if (Active == -1) return false; Switch(-1, StoryStep); return true; }
float FGame::Completion() const { return 100.f * static_cast<float>(MissionIndex + static_cast<int>(Done.size() + Pages.size())) / static_cast<float>(static_cast<int>(GMissions.size() + GJobs.size()) + kPages); }
bool FGame::OnPage(int I)
{
	if (I < 0 || I >= kPages || !Pages.insert(I).second) return false;
	if (I == PageHint) PageHint = -1;
	const int D = I / kPagesPerDistrict; int N = 0; for (int P : Pages) N += P / kPagesPerDistrict == D;
	Money += 150; Respect += 2;
	Notices.push_back({"Seite aus dem Schuldbuch", GDistricts[static_cast<size_t>(D)].Name + ": " + std::to_string(N) + " von " + std::to_string(kPagesPerDistrict)});
	if (N == kPagesPerDistrict) { Money += 5000; Respect += 30; Notices.push_back({"Alle Seiten gefunden: " + GDistricts[static_cast<size_t>(D)].Name, "+5000 Mark. Lies die Nachricht im Telefon."}); Inbox.push_back({"Schuldbuch", GDistricts[static_cast<size_t>(D)].Find, false}); }
	return true;
}

bool FGame::OnArrived(int L) { if ((Step().Kind != EStep::Goto && Step().Kind != EStep::Race) || Step().Location != L) return false; Advance(); return true; }
bool FGame::OnKill()
{
	Money += 20 + 10 * Rank();
	if (Step().Kind != EStep::Fight) return false;
	if (++Progress >= EnemyCount(Step().Amount)) Advance();
	return true;
}
bool FGame::OnCollect() { if (Step().Kind != EStep::Collect) return false; if (++Progress >= Step().Amount) Advance(); return true; }
bool FGame::OnTick(float S, bool bActive)
{
	S = std::clamp(S, 0.f, 1.f);
	IncomeCarry += static_cast<float>(IncomePerMinute()) * S / 60.f;
	const int Whole = static_cast<int>(IncomeCarry); Money += Whole; IncomeCarry -= static_cast<float>(Whole);
	TickGun(S); TickEvening(S);
	const EStep K = Step().Kind;
	if (!bActive) return false;
	if (K == EStep::Race)
	{
		TimeLeft -= S; if (TimeLeft > 0.f) return false;
		Notices.push_back({"Zu sp\303\244t", "Kein Problem: Die Uhr beginnt von vorn."}); EnterStep(); return false;
	}
	if (K != EStep::Defend && K != EStep::Watch && K != EStep::Chase) return false;
	TimeLeft -= S;
	if (TimeLeft > 0.f) return false;
	Advance(); return true;
}
bool FGame::OnTalkDone(int C)
{
	if (Step().Kind != EStep::Talk && Step().Kind != EStep::Call) return false;
	const auto& Ch = Step().Choices;
	if (!Ch.empty())
	{
		if (C < 0 || C >= static_cast<int>(Ch.size())) return false;
		const FChoice& X = Ch[static_cast<size_t>(C)];
		Money = std::max<int64_t>(0, Money + X.Money); Respect += X.Respect;
		Loyalty = std::clamp(Loyalty + X.Loyalty, 0, 200); Falk = std::clamp(Falk + X.Falk, -100, 100);
		if (!X.Flag.empty()) Flags.insert(X.Flag);
	}
	Advance(); return true;
}
void FGame::OnBossDown()
{
	EnterStep();
}

int FGame::Rank() const { static const int T[] = {0, 60, 200, 450, 800, 1300, 1900, 2600, 3400, 4300, 5300, 6400}; int R = 0; while (R < 11 && Respect >= T[R + 1]) ++R; return R + 1; }
std::string FGame::RankTitle() const
{
	static const char* T[] = {"Der Totgeglaubte", "Der Wirt", "Der Nachbar", "Der Strippenzieher", "Der Makler", "Der Schatten", "Der Pate vom Hafen", "Der Diplomat", "Der Unantastbare", "Die Graue Eminenz", "Der Herr der Bezirke", "K\303\266nig von Port Halden"};
	return T[Rank() - 1];
}
int FGame::MaxActiveGuards() const { return std::min(4, 1 + Rank() / 2); }
int FGame::ActiveGuards() const { return static_cast<int>(std::count_if(Guards.begin(), Guards.end(), [](const FGuard& G) { return G.Active; })); }
int FGame::IncomePerMinute() const { int S = 0; for (const auto& B : Businesses) S += Locations()[static_cast<size_t>(B.first)].Income * B.second; return S; }
bool FGame::Pay(int C) { if (C <= 0 || Money < C) return false; Money -= C; return true; }
int FGame::BusinessCap(int L) const { int C = 4; for (const char* N : {"_1", "_2", "_3"}) C += 2 * static_cast<int>(Done.count("laden_" + GLocations[static_cast<size_t>(L)].Id + N)); return std::min(C, kMaxBusiness); }
int FGame::BusinessCost(int L) const { const auto I = Businesses.find(L); const FLocation& X = GLocations[static_cast<size_t>(L)]; if (I == Businesses.end()) return OwnsDistrict(X.District) ? X.Price : 0; return I->second >= BusinessCap(L) ? 0 : X.Price * I->second; }
bool FGame::UpgradeBusiness(int L) { if (!Pay(BusinessCost(L))) return false; ++Businesses[L]; Respect += 5; return true; }
int FGame::GuardCost() const { return Guards.size() >= static_cast<size_t>(kMaxGuards) ? 0 : 1500 + 1500 * static_cast<int>(Guards.size()); }
bool FGame::HireGuard()
{
	static const char* N[] = {"Bruno Eick", "Tilda Rahn", "Oskar Falke", "Yara Demir", "Henk Moor", "Lotte Prinz", "Milan Kurz", "Ada Stern"};
	const int Cost = GuardCost();
	for (int I = 0; I < 8; ++I)
	{
		if (std::any_of(Guards.begin(), Guards.end(), [&](const FGuard& G) { return G.Name == N[I]; })) continue;
		if (!Pay(Cost)) return false;
		Guards.push_back({N[I], static_cast<EGuard>((I + 2) % 4), 1, ActiveGuards() < MaxActiveGuards()}); return true;
	}
	return false;
}
int FGame::GuardUpgradeCost(size_t I) const { return I >= Guards.size() || Guards[I].Level >= kMaxLevel ? 0 : 300 + 200 * Guards[I].Level + 20 * Guards[I].Level * Guards[I].Level; }
bool FGame::UpgradeGuard(size_t I) { if (!Pay(GuardUpgradeCost(I))) return false; ++Guards[I].Level; return true; }
bool FGame::ToggleGuard(size_t I)
{
	if (I >= Guards.size() || (!Guards[I].Active && ActiveGuards() >= MaxActiveGuards())) return false;
	Guards[I].Active = !Guards[I].Active; return true;
}
int FGame::WeaponCost() const { return Weapon >= kMaxLevel ? 0 : 400 * Weapon + 45 * Weapon * Weapon; }
bool FGame::UpgradeWeapon() { if (!Pay(WeaponCost())) return false; ++Weapon; return true; }
int FGame::VestCost() const { return Vest >= kMaxLevel ? 0 : 350 * Vest + 40 * Vest * Vest; }
bool FGame::UpgradeVest() { if (!Pay(VestCost())) return false; ++Vest; return true; }

FFighterStats FGame::BossStats() const { return {100.f + 15.f * static_cast<float>(Vest - 1), 20.f + 5.f * static_cast<float>(Weapon - 1), .28f}; }
FFighterStats FGame::GuardStats(const FGuard& G) const
{
	// Bodyguards wachsen relativ zum Boss, damit sie nie nutzlos und nie uebermaechtig werden.
	static const float H[] = {1.6f, .8f, 2.f, 1.f}, D[] = {.45f, .9f, .6f, .35f}, T[] = {.8f, 1.6f, .7f, .9f};
	const int C = static_cast<int>(G.Class) & 3; const FFighterStats B = BossStats(); const float L = 1.f + .01f * static_cast<float>(G.Level - 1);
	return {B.Health * H[C] * L, B.Damage * D[C] * L, T[C]};
}
FFighterStats FGame::EnemyStats() const { const FFighterStats B = BossStats(); return {B.Damage * 3.f, B.Health * .035f, 1.3f}; }
int FGame::EnemyCount(int Base) const { return Base + ActiveGuards(); }

std::string FGame::Save() const
{
	const auto Id = [](const std::vector<FMission>& In, int I) { return I >= 0 && I < static_cast<int>(In.size()) ? In[static_cast<size_t>(I)].Id : std::string("ENDE"); };
	std::ostringstream O;
	O << "CALLOWAY 4\n" << Money << ' ' << Respect << ' ' << Loyalty << ' ' << Falk << ' ' << Weapon << ' ' << Vest << ' ' << SideJobs << '\n';
	O << Id(GMissions, MissionIndex) << ' ' << StoryStep << ' ' << (Active == -1 || Active == -3 ? "story" : Active == -2 ? "endlos" : Id(GJobs, Active)) << ' ' << (Active == -3 ? StoryStep : StepIndex) << '\n';   // ein laufendes Ereignis wird nicht gespeichert
	O << Flags.size(); for (const auto& F : Flags) O << ' ' << F; O << '\n';
	O << Done.size(); for (const auto& D : Done) O << ' ' << D; O << '\n';
	O << Pages.size(); for (int P : Pages) O << ' ' << P; O << '\n';
	O << Businesses.size(); for (const auto& B : Businesses) O << ' ' << GLocations[static_cast<size_t>(B.first)].Id << ' ' << B.second; O << '\n';
	O << Guards.size() << '\n'; for (const auto& G : Guards) O << static_cast<int>(G.Class) << ' ' << G.Level << ' ' << G.Active << ' ' << G.Name << '\n';
	O << Inbox.size() << '\n'; for (const auto& S : Inbox) O << S.Read << '\t' << S.Who << '\t' << S.Text << '\n';
	SaveCity(O); SavePhone(O); O << "ENDE\n";
	return O.str();
}
bool FGame::Load(const std::string& Data)
{
	const auto Find = [](const auto& In, const std::string& Id) { for (size_t K = 0; K < In.size(); ++K) if (In[K].Id == Id) return static_cast<int>(K); return -1; };
	std::istringstream I(Data); std::string Magic, Rest, Story, Job; int Ver = 0; FGame G; size_t N = 0;
	if (!(I >> Magic >> Ver) || Magic != "CALLOWAY" || Ver < 2 || Ver > 4) return false;
	if (!(I >> G.Money >> G.Respect >> G.Loyalty >> G.Falk >> G.Weapon >> G.Vest >> G.SideJobs >> Story >> G.StoryStep >> Job >> G.StepIndex)) return false;
	if (G.Money < 0 || G.Weapon < 1 || G.Weapon > kMaxLevel || G.Vest < 1 || G.Vest > kMaxLevel || G.SideJobs < 0 || G.SideJobs > 1000000) return false;
	G.MissionIndex = Story == "ENDE" ? static_cast<int>(GMissions.size()) : Find(GMissions, Story);
	G.Active = Job == "story" ? -1 : Job == "endlos" ? -2 : Find(GJobs, Job);
	if (G.MissionIndex < 0 || (G.Active == -1 && Job != "story")) return false;
	if (!(I >> N) || N > 200) return false;
	while (N--) { if (!(I >> Rest)) return false; G.Flags.insert(Rest); }
	if (!(I >> N) || N > 5000) return false;
	while (N--) { if (!(I >> Rest)) return false; G.Done.insert(Rest); }
	if (!(I >> N) || N > static_cast<size_t>(kPages)) return false;
	while (N--) { int P = 0; if (!(I >> P) || P < 0 || P >= kPages) return false; G.Pages.insert(P); }
	if (!(I >> N) || N > static_cast<size_t>(kLocations)) return false;
	while (N--) { int S = 0; if (!(I >> Rest >> S) || Find(GLocations, Rest) < 0 || S < 1 || S > kMaxBusiness) return false; G.Businesses[Find(GLocations, Rest)] = S; }
	if (!(I >> N) || N > 16) return false;
	while (N--) { int C = 0; FGuard X; if (!(I >> C >> X.Level >> X.Active) || C < 0 || C > 3 || X.Level < 1 || X.Level > kMaxLevel) return false; X.Class = static_cast<EGuard>(C); I.get(); if (!std::getline(I, X.Name)) return false; G.Guards.push_back(X); }
	if (!(I >> N) || N > 10000) return false;
	I.ignore();
	while (N--) { if (!std::getline(I, Rest)) return false; const size_t A = Rest.find('\t'), B = A == std::string::npos ? A : Rest.find('\t', A + 1); if (B == std::string::npos) return false; G.Inbox.push_back({Rest.substr(A + 1, B - A - 1), Rest.substr(B + 1), Rest[0] == '1'}); }
	if (Ver >= 3 && !G.LoadCity(I)) return false;
	if (Ver >= 4 && !G.LoadPhone(I)) return false;
	if (!(I >> Magic) || Magic != "ENDE") return false;
	G.CheckHome();
	if (Ver == 2 && G.Active == -2) { G.Active = -1; G.StepIndex = G.StoryStep; }   // die endlosen Auftraege sind jetzt andere
	if (G.Active >= 0 && !G.JobOpen(G.Active)) return false;
	if (G.StoryStep < 0 || (!G.StoryDone() && G.StoryStep >= static_cast<int>(GMissions[static_cast<size_t>(G.MissionIndex)].Steps.size()))) return false;
	G.SideBuilt = -1;
	if (G.StepIndex < 0 || G.StepIndex >= static_cast<int>(G.Mission().Steps.size()) || !G.Holds(G.Step().Cond)) return false;
	G.Notices.clear(); G.EnterStep(); *this = G; return true;
}
}
