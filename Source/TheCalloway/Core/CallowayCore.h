// THE CALLOWAY - Spielkern: Story, Wirtschaft, Bodyguards, Balance, Speichern.
// Bewusst ohne Unreal, damit Tests/ ihn auf jedem Rechner pruefen kann. Texte sind UTF-8.
#pragma once
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace calloway
{
enum class EStep { Goto, Talk, Call, Fight, Collect, Defend, Race, Watch, Chase, Free };
enum class EJob { Story, Krieg, Auftrag, Treue, Geschaeft, Kopfgeld, Kurier, Coup, Rennen, Ring };
constexpr int kJobKinds = 10;
enum class EGuard { Leibwaechter, Scharfschuetze, Schlaeger, Sanitaeter };
constexpr int kLocations = 60, kDistricts = 12;
constexpr int kCellsX = 32, kCellsY = 24;   // Stadtraster, je Bezirk 8 x 8 Blocks
constexpr float kCellMeters = 80.f;
constexpr int kPagesPerDistrict = 10, kPages = kDistricts * kPagesPerDistrict;
constexpr int kMaxLevel = 50, kMaxBusiness = 10, kMaxGuards = 10;
constexpr float kChaseSeconds = 6.f;         // so lange muss man am Fluchtwagen dranbleiben

struct FLine { std::string Cond, Who, Text, Voice; };
struct FChoice { std::string Text, Voice; int Money = 0, Respect = 0, Loyalty = 0, Falk = 0; std::string Flag; std::vector<FLine> Reply; };
struct FStep { EStep Kind = EStep::Free; std::string Cond, Goal; int Location = -1, Amount = 0, Gang = 0; std::string Who; std::vector<FLine> Lines; std::vector<FChoice> Choices; };
struct FMission { std::string Id, Title, Brief; int Chapter = 0, Money = 0, Respect = 0; std::vector<FStep> Steps; std::vector<FLine> Sms; std::vector<int> Own; std::string GuardName; int GuardClass = 0; int Kind = 0, District = -1; std::string After, Friend; int Place = -1; };
struct FLocation { std::string Id, Name; int CellX = 0, CellY = 0; std::string Business; int Price = 0, Income = 0, District = 0; };
struct FDistrict { std::string Id, Name, Gang, Chief, Find; };
/** Versteckte Buchseite: Block und Versatz vom Blockmittelpunkt in Metern. */
struct FPage { int CellX, CellY; float X, Y; };
struct FGuard { std::string Name; EGuard Class = EGuard::Leibwaechter; int Level = 1; bool Active = true; };
struct FSms { std::string Who, Text; bool Read = false; };
struct FFighterStats { float Health, Damage, Interval; };

const std::vector<std::string>& Chapters();
const std::vector<FMission>& Missions();
const std::vector<FLocation>& Locations();
const std::vector<FDistrict>& Districts();
/** Alles ausser der Hauptstory: Bezirkskriege, Auftraege, Geschaefte, Kopfgelder, Kurierfahrten, Bodyguards. */
const std::vector<FMission>& Jobs();
FPage Page(int Index);
int DistrictAt(int CellX, int CellY);
/** Strecke ueber das Strassenraster in Metern. */
float RouteMeters(int FromLocation, int ToLocation);
struct FPoint { float X, Y; };
/** Mitte der Karte ist 0/0. Strassen liegen auf den Rasterlinien, Orte an der Suedstrasse ihres Blocks. */
FPoint Doorstep(int Location);
FPoint NearestRoad(FPoint P);
/** Navi: Knickpunkte vom naechsten Strassenpunkt bis zum Ziel, immer auf der Strasse. */
std::vector<FPoint> Route(FPoint From, FPoint To);
const char* GangName(int Gang);
const char* GuardClassName(EGuard Class);

/** Wird bei Aenderungen gefuellt, damit Unreal Meldungen einblenden kann. */
struct FNotice { std::string Title, Text; };

class FGame
{
public:
	// --- Stand ---
	int64_t Money = 400;
	int Respect = 0, Loyalty = 50, Falk = 0;
	int Weapon = 1, Vest = 1;
	std::set<std::string> Flags;
	std::map<int, int> Businesses;       // Ort -> Ausbaustufe 1..5
	std::vector<FGuard> Guards;
	std::vector<FSms> Inbox;
	std::vector<FNotice> Notices;

	// --- Fortschritt ---
	int MissionIndex = 0, StepIndex = 0, Progress = 0, SideJobs = 0;
	int Active = -1;                     // -1 Story, -2 endloser Auftrag, sonst Index in Jobs()
	int StoryStep = 0;                   // wo die Story wartet, waehrend ein Auftrag laeuft
	std::set<std::string> Done;          // erledigte Jobs, per Kennung: haelt auch nach einem Update
	std::set<int> Pages;
	float TimeLeft = 0.f;

	FGame();
	bool StoryDone() const { return MissionIndex >= static_cast<int>(Missions().size()); }
	int DistrictsOwned() const;
	bool OwnsDistrict(int District) const;
	/** So viele Bezirke braucht das naechste Kapitel. */
	int DistrictsNeeded() const;
	bool StoryLocked() const { return !StoryDone() && DistrictsOwned() < DistrictsNeeded(); }
	bool JobOpen(int Job) const;
	std::vector<int> OpenJobs() const;
	bool StartJob(int Job);
	/** Endloser Auftrag, sobald nichts anderes mehr offen ist. */
	bool StartEndless();
	/** Auftrag abbrechen und zur Story zurueck. Kostet nichts. */
	bool LeaveJob();
	/** Fertig in Prozent: Story, Jobs und Buchseiten. */
	float Completion() const;
	/** Aktuelle Mission: Story, gewaehlter Auftrag oder freies Spiel. */
	const FMission& Mission() const;
	const FStep& Step() const { return Mission().Steps[static_cast<size_t>(StepIndex)]; }
	int MissionLocation() const;
	std::string Objective() const;
	std::vector<FLine> VisibleLines(const std::vector<FLine>& In) const;
	bool Holds(const std::string& Cond) const;

	// --- Ereignisse aus der Spielwelt ---
	bool OnArrived(int Location);
	bool OnKill();
	bool OnCollect();
	/** Active: Der Boss ist nah genug fuer Verteidigen, Beschatten oder Verfolgen. */
	bool OnTick(float Seconds, bool bActive = true);
	bool OnPage(int Index);
	/** Gespraech oder Anruf zu Ende; Choice = -1 ohne Antwort. */
	bool OnTalkDone(int Choice);
	/** Boss am Boden: kein Game Over, nur der aktuelle Schritt beginnt neu. */
	void OnBossDown();

	// --- Imperium ---
	int Rank() const;
	std::string RankTitle() const;
	int MaxActiveGuards() const;
	int ActiveGuards() const;
	int IncomePerMinute() const;
	/** Hoechste Ausbaustufe: 4, dazu 2 je erledigter Mission dieses Geschaefts. */
	int BusinessCap(int Location) const;
	int BusinessCost(int Location) const;
	bool UpgradeBusiness(int Location);
	int GuardCost() const;
	bool HireGuard();
	int GuardUpgradeCost(size_t Index) const;
	bool UpgradeGuard(size_t Index);
	bool ToggleGuard(size_t Index);
	int WeaponCost() const;
	bool UpgradeWeapon();
	int VestCost() const;
	bool UpgradeVest();

	// --- Balance: Gegner wachsen exakt mit, es bleibt immer gleich einfach ---
	FFighterStats BossStats() const;
	FFighterStats GuardStats(const FGuard& Guard) const;
	FFighterStats EnemyStats() const;
	int EnemyCount(int Base) const;

	std::string Save() const;
	/** Liefert false und laesst den Stand unveraendert, wenn die Daten kaputt sind. */
	bool Load(const std::string& Data);

private:
	void Switch(int To, int AtStep);
	mutable FMission Side;
	mutable int SideBuilt = -1;
	float IncomeCarry = 0.f;
	void EnterStep();
	void Advance();
	void FinishMission();
	bool Pay(int Cost);
	bool Finished(const std::string& Id) const;
};
}
