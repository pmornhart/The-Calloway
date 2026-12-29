// THE CALLOWAY - Spielkern: Story, Wirtschaft, Bodyguards, Balance, Speichern.
// Bewusst ohne Unreal, damit Tests/ ihn auf jedem Rechner pruefen kann. Texte sind UTF-8.
#pragma once
#include <cstdint>
#include <iosfwd>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace calloway
{
/** Ruhige Schritte: Enter = zur Tuer gehen und hineingehen (OnEnter). Sit = hinsetzen und durchatmen, Amount Sekunden (OnTick, jederzeit SkipSit).
 *  Ride = Who steigt mit ein, Lines laufen waehrend der Fahrt, fertig bei Ankunft an Location (OnArrived).
 *  Film = Szene aus CallowayFilm, Who ist ihre Kennung (OnFilm, auch wenn uebersprungen). Bei allen anderen Schritten laufen Lines nebenbei. */
enum class EStep { Goto, Talk, Call, Fight, Collect, Defend, Race, Watch, Chase, Enter, Sit, Ride, Film, Free };
/** Gang eines Call-Schritts: das Telefon klingelt, Lucian ruft selbst an, oder die Person kommt zu ihm und redet. Bei Sit heisst Gang 1: oben in seinem Zimmer. */
enum class ECall { Klingelt, Waehlt, Kommt };
enum class EJob { Story, Krieg, Auftrag, Treue, Geschaeft, Kopfgeld, Kurier, Coup, Rennen, Ring, Strang };
constexpr int kJobKinds = 11;
enum class EGuard { Leibwaechter, Scharfschuetze, Schlaeger, Sanitaeter };
constexpr int kLocations = 60, kDistricts = 12;
constexpr int kCellsX = 32, kCellsY = 24;   // Stadtraster, je Bezirk 8 x 8 Blocks
constexpr float kCellMeters = 80.f, kFern = 8000.f;   // Feld auf dem Plan; Adressen liegen dort weit ausserhalb der Karte, siehe CallowayLage.h
constexpr int kViertelX = 4, kViertelY = 3, kViertel = 8; // Bezirke nebeneinander, Felder je Bezirk
constexpr int kPagesPerDistrict = 10, kPages = kDistricts * kPagesPerDistrict;
constexpr int kMaxLevel = 50, kMaxBusiness = 10, kMaxGuards = 10;
constexpr float kChaseSeconds = 6.f;         // so lange muss man am Fluchtwagen dranbleiben
constexpr int kRestSeconds = 120;            // Atempause nach einer Story-Mission, bevor das Telefon wieder klingelt
constexpr const char* kPoor = "neuanfang";    // Merker: Lucian kam mit fast nichts zurueck. Alte Spielstaende haben ihn nicht und behalten ihren Wagen.
constexpr float kTillMinutes = 20.f;         // so viel Betrieb macht eine Kasse voll

struct FLine { std::string Cond, Who, Text, Voice; };
struct FChoice { std::string Text, Voice; int Money = 0, Respect = 0, Loyalty = 0, Falk = 0; std::string Flag; std::vector<FLine> Reply; };
struct FStep { EStep Kind = EStep::Free; std::string Cond, Goal; int Location = -1, Amount = 0, Gang = 0; std::string Who; std::vector<FLine> Lines; std::vector<FChoice> Choices; };
/** Was beim Einsammeln daliegt. Der Schritt traegt die Nummer in Gang (Reihenfolge wie BEUTE in Tools/story_bauen.py). */
inline constexpr const char* kBeute[] = {"Geldkoffer", "Geldtasche", "Geldkassette", "Eulenmaske", "Einladungen", "Buecher", "Kleider", "Bauplan", "Druckplatten", "Spaten", "Sicherungen", "Arznei", "Ladung", "Schluessel", "Torte", "Anker", "Geigenkasten", "Wurst", "Milchkannen", "Akten", "Holzkiste"};
inline constexpr int kBeuten = static_cast<int>(sizeof(kBeute) / sizeof(kBeute[0]));
struct FMission { std::string Id, Title, Brief; int Chapter = 0, Money = 0, Respect = 0; std::vector<FStep> Steps; std::vector<FLine> Sms; std::vector<int> Own; std::string GuardName; int GuardClass = 0; int Kind = 0, District = -1; std::string After, Friend; int Place = -1;
	/** Pause danach in Sekunden, 0 = Schnitt: direkt weiter mit Schwarzblende. Start: hier steht Lucian zu Beginn, -1 = wo er gerade ist. Clock: Uhrzeit dieses Anfangs in Minuten, -1 = sie laeuft weiter. */
	int Rest = kRestSeconds, Start = -1, Clock = -1; };
struct FLocation { std::string Id, Name; int CellX = 0, CellY = 0; std::string Business; int Price = 0, Income = 0, District = 0; };
struct FDistrict { std::string Id, Name, Gang, Chief, Find; };
/** Versteckte Buchseite: Bezirk und Stelle in der Stadt in Metern. */
struct FPage { int District; float X, Y; };
struct FGuard { std::string Name; EGuard Class = EGuard::Leibwaechter; int Level = 1; bool Active = true; };
struct FSms { std::string Who, Text; bool Read = false; };
struct FFighterStats { float Health, Damage, Interval; };

// --- Offene Stadt: Tabellen aus Story/stadt.txt ---
enum class EGood { Waffe, Munition, Anzug, Hut, Schuhe, Essen, Wagen, Dienst, Lack, Schmuck };
enum class EShop { Schuhe, Herren, Hut, Barbier, Waffen, Auto, Essen, Kiosk, Apotheke, Blumen, Schmuck };
enum class ECrime { Schuss, SchussNaheStreife, StreifeGerammt, Transporter, Schlag, Diebstahl, Angefahren, Angeschossen };
constexpr int kCarry = 3, kMaxWanted = 3;
constexpr float kHeatPerLevel = 100.f, kArrestSeconds = 3.f, kOfferSeconds = 20.f;
/** Hits: so viele Treffer braucht jeder Gegner, auf jeder Stufe. Form nur fuers Aussehen. */
struct FWeapon { std::string Id, Name; int Hits = 3, IntervalMs = 240, Magazine = 12, ReloadMs = 660, Pack = 0, PackPrice = 0, MaxAmmo = 0, Price = 0, Noise = 0, Form = 0; };
/** Accel und Turn in Prozent des Startwagens. Form: Limousine, Coupe, Roadster, Lieferwagen, Staatskarosse. */
struct FCarType { std::string Id, Name; int Price = 0, Form = 0, Color = 0, TopKmh = 79, Accel = 100, Turn = 100, Style = 0; };
struct FGood { std::string Id, Name; EGood Kind = EGood::Essen; int Price = 0, Style = 0; std::string Ref; int Color = 0; };
struct FShop { std::string Id, Name, Sign; EShop Kind = EShop::Kiosk; int Location = -1, CellX = 0, CellY = 0; std::string Keeper; std::vector<FLine> Hello, Thanks; std::vector<int> Goods; };
struct FHideout { std::string Id, Name; int Location = 0, Price = 0; };
struct FEndless { std::string Title; std::vector<FStep> Steps; };
struct FEventType { std::string Id, Title; int Weight = 1, Money = 0, PerRank = 0, Respect = 0; std::vector<FStep> Steps; std::vector<std::vector<FLine>> Calls; };
/** Strassengeschichte: beginnt, wenn man Who anspricht. Nur Text, ohne Aufnahme. Look: Figur aus Rohdaten/Modelle (Mann1, Frau3 ...). District -1 = ueberall. */
/** Laut Story/besetzung.json. */
bool IsWoman(const std::string& Name);
struct FStreet { FMission Mission; std::string Who, Look; bool bWoman = false; int District = -1; };
struct FPoliceTalk { std::vector<FLine> Shouts, Arrest, ArrestStranger, Cuffs, Warn; std::vector<std::vector<FLine>> Bribe; std::vector<FLine> Home; };

// --- Telefon: Tabellen aus Story/handy.txt ---
struct FChatReply { std::string Text, Answer; int Money = 0, Respect = 0, Loyalty = 0, Falk = 0; };
struct FChat { std::string Id, Who, After, Text; std::vector<FChatReply> Replies; };
/** Beitrag im Hafenblick. Own: den postet der Boss selbst. Reply: das kann er unter fremde Beitraege schreiben. */
struct FPost { std::string Id, Who, After; int Likes = 0; std::string Picture, Text, Reply; bool Own = false; std::vector<FLine> Comments; };
struct FStation { std::string Id, Name, Host, Sound, Text; };
/** Wohnung oder Club auf einem freien Block. Rent und Profit gelten je Abend. */
struct FEstate { std::string Id, Name; bool Club = false; int CellX = 0, CellY = 0, Price = 0, Rent = 0, Profit = 0; std::string Text; };
constexpr int kShareStep = 25, kMaxClubLevel = 5;
constexpr float kEveningSeconds = 600.f;     // ein Abend: Miete und Gewinnbeteiligung

const std::vector<std::string>& Chapters();
const std::vector<FMission>& Missions();
const std::vector<FLocation>& Locations();
const std::vector<FDistrict>& Districts();
/** Alles ausser der Hauptstory: Bezirkskriege, Auftraege, Geschaefte, Kopfgelder, Kurierfahrten, Bodyguards. */
const std::vector<FMission>& Jobs();
const std::vector<FWeapon>& Weapons();
const std::vector<FCarType>& Cars();
const std::vector<FGood>& Goods();
const std::vector<FShop>& Shops();
const std::vector<FHideout>& Hideouts();
const std::vector<FEndless>& EndlessTypes();
const std::vector<FEventType>& EventTypes();
const FPoliceTalk& PoliceTalk();
/** Kleine Geschichten von der Strasse, aus Story/strasse.txt. */
const std::vector<FStreet>& Streets();
/** Passanten haben vier Stimmen: 0 und 1 sind Maenner, 2 und 3 Frauen. */
constexpr int kVoices = 4;
/** bKnown: sagt nur, wer weiss, wen er vor sich hat. Kommt erst ab FGame::KnownInTown(). */
struct FGruss { std::string Text; int Who = 0; std::string Voice; bool bKnown = false; };
struct FRuf { std::string Text; std::string Voice[kVoices]; };
/** Anlass, aus dem jemand auf der Strasse von sich aus losschimpft. Reihenfolge wie ANLASS in Tools/story_bauen.py. */
enum class ERuf { Rempler, Folgt1, Folgt2, Folgt3, Hupe, Angst, Klau, Schlag, Zeuge };
constexpr int kRufe = 9;
/** Kurze Saetze von Passanten, wenn man sie anspricht: 0 freundlich, 1 aengstlich, 2 frech. */
const std::vector<FGruss>& Greetings(int Mood);
const std::vector<FRuf>& Shouts(ERuf Why);
/** Wobei Lucian von sich aus etwas sagt. Reihenfolge wie ZWISCHEN in Tools/story_bauen.py, Saetze aus Story/sprueche.txt. */
enum class EAnlass { Unfall, Kratzer, Platt, Regen, Nass, Lange, Nacht, Entkommen, Kampf, Arm, Reich, Weg, Sturz, Herum, Geklaut, Wahrzeichen, Rueckkehr };
constexpr int kAnlaesse = 17;
/** When: 0 nur in der Vorgeschichte, 1 erst ab der Rueckkehr, 2 immer. Place: Kennung des Orts, leer = ueberall. */
struct FSpruch { std::string Text, Voice; int When = 1; std::string Place; };
const std::vector<FSpruch>& Quips(EAnlass Why);
/** Die Apps im Telefon. Home ist der Startbildschirm, Travel keine Kachel, sondern die Schnellreise im Imperium. */
enum class EApp { Home, Messages, Map, Settings, Jobs, Radio, Guards, Empire, City, Gear, Garage, Travel, Social, Estate };
constexpr int kApps = 14;
/** After: nach dieser Mission der Hauptstory ist die App da, leer = von Anfang an. Text: der Grund, steht in der Meldung. */
struct FApp { EApp Id = EApp::Home; const char* Key = ""; const char* Name = ""; const char* After = ""; const char* Text = ""; };
/** In der Reihenfolge, in der sie dazukommen. So fuellt sich auch der Startbildschirm. */
const std::vector<FApp>& Apps();
const std::vector<FChat>& Chats();
const std::vector<FPost>& Posts();
const std::vector<FStation>& Stations();
const std::vector<FEstate>& Estates();
int FindEstate(const std::string& Id);
int CrimeHeat(ECrime Crime);
/** Index zur Kennung, -1 wenn es sie nicht gibt. */
int FindGood(const std::string& Id);
int FindShop(const std::string& Id);
int FindWeapon(const std::string& Id);
int FindCar(const std::string& Id);
int FindHideout(const std::string& Id);
FPage Page(int Index);
int DistrictAt(int CellX, int CellY);
/** Kuerzeste Fahrt auf den Strassen in Metern. */
float RouteMeters(int FromLocation, int ToLocation);
struct FPoint { float X, Y; };
/** Mitte eines Feldes auf dem Plan. Felder sind nur Nummern, wo ihre Adresse liegt, sagt Lage in CallowayLage.h. */
FPoint Feldmitte(int CellX, int CellY);
/** Marke auf dem Gehweg vor dem Haus. */
FPoint Doorstep(int Location);
FPoint ShopDoor(int Shop);
FPoint HideoutDoor(int Hideout);
FPoint EstateDoor(int Estate);
FPoint NearestRoad(FPoint P);
/** Navi: Knickpunkte vom naechsten Strassenpunkt bis zum Ziel, immer auf der Strasse. */
std::vector<FPoint> Route(FPoint From, FPoint To);
const char* GangName(int Gang);
/** Setzt Orte und Bande in eine Vorlage ein ($ = Ort, % = Bande). */
std::vector<FStep> FillSteps(const std::vector<FStep>& In, const std::map<int, int>& Places, int Gang);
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
	int Active = -1;                     // -1 Story, -2 endloser Auftrag, -3 Zufallsereignis, -4 Strassengeschichte, sonst Index in Jobs()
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
	/** Atempause zwischen zwei Story-Missionen. Mission() ist so lange das freie Spiel, nichts klingelt. Wird nicht gespeichert. */
	/** Kapitel 1, zwoelf Jahre vorher: nur die Geschichte, keine Auftraege, Ereignisse, Strassengeschichten oder Beitraege. */
	bool InPast() const { return !StoryDone() && Missions()[static_cast<size_t>(MissionIndex)].Chapter == 1; }
	bool Resting() const { return Active == -1 && RestTime > 0.f && !StoryDone() && !StoryLocked(); }
	float RestLeft() const { return Resting() ? RestTime : 0.f; }
	/** Geschichte sofort weiterspielen, statt auf den Anruf zu warten. */
	bool EndRest();
	/** Er ist gerade zu etwas unterwegs, das er sich vorgenommen hat: Solange klingelt nichts, damit das Ziel nicht mittendrin wechselt. */
	bool bErrand = false;
	bool StoryLocked() const { return !StoryDone() && DistrictsOwned() < DistrictsNeeded(); }
	bool JobOpen(int Job) const;
	std::vector<int> OpenJobs() const;
	bool StartJob(int Job);
	/** Endloser Auftrag, sobald nichts anderes mehr offen ist. */
	bool StartEndless();
	/** Eine Geschichte wird immer zu Ende gebracht: Hat ein Auftrag oder eine Mission der Hauptgeschichte begonnen, kommt bis zu ihrem Ende nichts anderes dazwischen. */
	bool Begun() const { return Active != -1 || (StepIndex > 0 && Mission().Id != "frei"); }
	/** Strassengeschichten: Darf man gerade jemanden dafuer ansprechen? Nur im freien Spiel zwischen zwei Missionen, nie gesucht. */
	bool CanStreet() const;
	/** Noch nicht erlebt. */
	bool StreetOpen(int Street) const;
	/** Beginnt mit dem Gespraech (Talk). Danach geht die Geschichte dort weiter, wo sie war. */
	bool StartStreet(int Street);
	std::set<std::string> Met;           // erlebte Strassengeschichten
	/** Auftrag abbrechen und zur Story zurueck. Kostet nichts. */
	bool LeaveJob();
	/** Laeuft gerade eine Mission, die sich von vorn beginnen laesst? Im freien Spiel nicht. */
	bool CanRestart() const { return Mission().Id != "frei"; }
	/** Mission von vorn: nimmt zurueck, was die Antworten darin bewirkt haben. Alles andere bleibt. */
	bool RestartMission();
	/** Merkzettel dazu neben dem Spielstand. Passt er nicht genau zum Stand, liefert das Lesen false und aendert nichts. */
	std::string SaveStart() const;
	bool LoadStart(const std::string& Data);
	/** Fertig in Prozent: Story, Jobs und Buchseiten. Die Stadt zaehlt in Collection(). */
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
	/** Schritt Enter: Der Boss geht am Ziel durch die Tuer. */
	bool OnEnter(int Location);
	/** Schritt Sit: aufstehen, bevor die Zeit um ist. */
	bool SkipSit();
	/** Filmszene zu Ende oder uebersprungen. */
	bool OnFilm();
	/** Drinnen seit dem letzten Enter dieser Mission. RoomPerson: Wessen Zimmer (RaeumeData) dazugehoert, leer = keines. */
	bool Inside() const;
	std::string RoomPerson() const;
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
	/** Vorgeschichte: hat der Richter ihm schon alles genommen? */
	bool Ruined() const;
	/** Was die Anzeige zeigt: Am Anfang gehoert ihm die Stadt, nach dem Richter bleiben zwoelf Mark. Gerechnet wird immer mit Money. */
	int64_t ShownMoney() const;
	int MaxActiveGuards() const;
	int ActiveGuards() const;
	/** Was alle Geschaefte je Minute Betrieb einspielen. Es landet in den Kassen, nie direkt beim Boss. */
	int IncomePerMinute() const;
	/** Betrieb: fuellt Kassen und Abendabrechnung. Kommt aus Missionen und aus Wegen durch die Stadt, nie aus Herumstehen. */
	void Work(float Minutes);
	int TillAt(int Location) const;
	/** Voll nach einem guten Abend, danach kommt nichts mehr dazu. 0 = gehoert dir nicht. */
	int TillCap(int Location) const;
	int TillTotal() const;
	/** Persoenlich abholen. Gehoert der ganze Bezirk dir, liegt hier alles aus dem Bezirk bereit. Liefert den Betrag, 0 = nichts da. */
	int Collect(int Location);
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

	// --- Stadt: Besitz und Laeden. Nichts davon macht staerker, Geld kauft nur Abwechslung ---
	std::set<std::string> Owned;         // Waffen, Wagen, Kleidung, Verstecke, geschaffte Ereignisarten
	std::set<std::string> Tried;         // probierte Gerichte und Dienste, besuchte Laeden
	std::map<std::string, int> Ammo, Paint;   // Waffe -> Vorrat, Wagen -> Farbe
	std::string Car = "halden6", Home = "reiher", Worn[3];   // Worn: Anzug, Hut, Schuhe; leer = wie am Anfang
	bool Owns(const std::string& Id) const;
	bool ShopOpen(int Shop) const;
	int Price(int Shop, int Good) const;
	bool CanBuy(int Shop, int Good) const;
	bool Buy(int Shop, int Good);
	/** Wagen gleich in der gewuenschten Farbe kaufen, der Lack ist im Preis drin. */
	bool BuyCar(int Shop, int Good, int Color);
	/** Erster Besuch: true, dann spricht der Wirt die Begruessung. */
	bool VisitShop(int Shop);
	/** Sammlung in Prozent: Waren, Verstecke und Ereignisarten. */
	float Collection() const;
	int Style() const;
	bool Wear(int Slot, const std::string& Id);
	bool SelectCar(const std::string& Id);
	const FCarType& CarType() const;
	int CarColor() const;
	/** Zeitung: naechste fehlende Buchseite im Bezirk des Kiosks, -1 ohne Hinweis. Wird nicht gespeichert. */
	int PageHint = -1;
	int HideoutCost(int Hideout) const;
	bool BuyHideout(int Hideout);
	/** Schlafen und speichern: neues Zuhause. Wer ungesehen kommt, wird nicht mehr gesucht. */
	bool EnterHideout(int Hideout);

	// --- Stadt: Waffen in der Hand ---
	std::string Carry[kCarry] = {"pistole", "", ""};
	int Hand = 0;
	const FWeapon& Gun() const;
	/** Wie BossStats(), aber mit Schaden und Takt der Waffe in der Hand. */
	FFighterStats ShotStats() const;
	bool CanShoot() const { return Mag[Hand] > 0 && ReloadTime <= 0.f; }
	/** bKnown: Die Polizei bekommt ihn selbst mit. true: Der Schuss war laut, ein Zeuge kann ihn melden. */
	bool OnShot(bool bPoliceNear = false, bool bKnown = true);
	bool Reload();
	bool NextGun();
	int MagLeft() const { return Mag[Hand]; }
	int AmmoLeft() const;                // -1 = unendlich
	float ReloadLeft() const { return ReloadTime; }
	/** Waffenschrank: Platz 1 und 2 belegen, Platz 0 bleibt die Pistole. */
	bool SetCarry(int Slot, const std::string& Weapon);

	// --- Stadt: Polizei. Sie verletzt nie und ruht in jedem Kampf ---
	float Heat = 0.f;                    // 0..300, wird nicht gespeichert
	int Wanted() const;
	bool PoliceOn() const;
	void OnCrime(ECrime Crime);
	/** bSeen: Streife naeher als 80 m. bClose: naeher als 10 m und der Boss steht fast. true = festgenommen. */
	bool OnPolice(float Seconds, bool bSeen, bool bClose);
	/** Sie sind noch unterwegs oder suchen gerade erst: Die Fahndung kuehlt noch nicht ab. */
	void StillLooking() { if (Heat > 0.f && Grace < 1.f) Grace = 1.f; }
	bool Seen() const { return bSeenLast && Wanted() > 0; }
	/** Wie weit die Festnahme schon ist, 0 bis 1. Nur solange ihn einer am Kragen hat. */
	float Held() const { return std::min(1.f, Caught / kArrestSeconds); }
	/** Festnahme: hoechstens die halbe Bestechung als Geldbusse, danach ist die Fahndung vorbei. */
	void Arrest();
	/** Kennt die Polizei seinen Namen? Erst seit dem Schliessfach. Vorher ist er ein Unbekannter mit Hut. */
	bool KnownToPolice() const { return Finished("koffer"); }
	/** Seitdem steht er auch in der Zeitung: Passanten duerfen ihn erkennen. */
	bool KnownInTown() const { return KnownToPolice(); }
	int BribeCost() const;
	/** Helene Falk kennt man erst nach ihrer Mission. */
	bool CanBribe() const;
	bool Bribe();

	// --- Stadt: Zufallsereignisse ---
	int Events = 0, Declined = 0;
	bool Quiet = false;                  // Nicht stoeren
	/** Zaehlt Fahrzeit. true = das Telefon beginnt zu klingeln. */
	bool OnRoam(float Seconds, bool bDriving, int NearLocation);
	bool Offered() const { return OfferLeft > 0.f; }
	bool AcceptOffer();
	void DropOffer();

	// --- Telefon: Apps kommen nach und nach dazu. Das folgt nur aus der Geschichte und steht deshalb nicht im Spielstand ---
	bool HasApp(EApp App) const;
	/** Gerade dazugekommen und noch nie geoeffnet: Das zeigt ein Punkt an der Kachel. */
	bool AppIsNew(EApp App) const;
	/** Zum ersten Mal geoeffnet. true, wenn der Punkt jetzt weg ist. */
	bool SeeApp(EApp App);

	// --- Telefon: Chats und Hafenblick ---
	std::map<std::string, int> Answers;  // Chat -> gewaehlte Antwort
	std::set<std::string> Social;        // herz_, wort_ und post_ plus Kennung des Beitrags, dazu neu_ plus Kennung einer noch nie geoeffneten App
	std::string Radio = "halden";        // Sender, leer = aus
	bool ChatOpen(int Chat) const;
	bool AnswerChat(int Chat, int Reply);
	/** Offene Fragen im Chat, auf die noch keiner geantwortet hat. */
	int ChatsWaiting() const;
	/** Fremder Beitrag schon da, oder eigener schon gepostet. */
	bool PostVisible(int Post) const;
	/** Eigener Beitrag, der jetzt gepostet werden kann. */
	bool CanPublish(int Post) const;
	bool Publish(int Post);
	bool Like(int Post);
	bool Comment(int Post);
	int Likes(int Post) const;
	int Followers() const;
	bool SetRadio(const std::string& Id);

	// --- Wohnungen und Clubs. Miete macht nie Schulden ---
	struct FHolding { int Share = 0, Level = 1; };   // Share 0 = gemietet, sonst Anteil in Prozent
	std::map<std::string, FHolding> Property;
	int Evenings = 0;
	bool Holds(int Estate) const;
	/** Miete oder Pacht: kostet erst am Abend. */
	bool RentEstate(int Estate);
	/** Wohnung ganz, Club in Vierteln. 0 = nichts mehr zu kaufen. */
	int ShareCost(int Estate) const;
	bool BuyShare(int Estate);
	/** Kuendigen kostet nichts, verkaufen bringt 90 % zurueck. */
	int LeaveValue(int Estate) const;
	bool LeaveEstate(int Estate);
	int ClubUpgradeCost(int Estate) const;
	bool UpgradeClub(int Estate);
	/** Was der Abend im Schnitt bringt, Miete schon abgezogen. */
	int EveningBalance() const;
	int EstateBalance(int Estate) const;
	bool EnterEstate(int Estate);
	/** Einmal je Abend im eigenen Club feiern: Respekt und Follower. */
	bool Party(int Estate);

	std::string Save() const;
	/** Liefert false und laesst den Stand unveraendert, wenn die Daten kaputt sind. */
	bool Load(const std::string& Data);

private:
	/** Was die Antworten der laufenden Mission bewirkt haben: [0] Geschichte, [1] Auftrag. */
	struct FEffect { int64_t Money = 0; int Respect = 0, Loyalty = 0, Falk = 0; };
	FEffect Effect[2];
	void Switch(int To, int AtStep);
	mutable FMission Side;
	mutable int SideBuilt = -1;
	std::map<int, float> Tills;          // Ort -> Mark in der Kasse
	int LastPlace[3] = {-1, -1, -1};
	float RestTime = 0.f;
	FMission Event;
	int Street = 0, EventType = 0, NearPlace = 0, Mag[kCarry] = {12, 0, 0};
	float ReloadTime = 0.f, ShotQuiet = 0.f, RoamClock = 0.f, OfferLeft = 0.f, Grace = 0.f, Caught = 0.f;
	bool bSeenLast = false, bCooled = false;
	void ShakeOff();
	void FillMags();
	void TickGun(float Seconds);
	float EveningClock = 0.f;
	int PartyEvening = -1;
	void TickEvening(float Seconds);
	void SavePhone(std::ostream& Out) const;
	bool LoadPhone(std::istream& In);
	void CheckHome();
	void SaveCity(std::ostream& Out) const;
	bool LoadCity(std::istream& In);
	void EnterStep();
	void Advance();
	void FinishMission();
	bool Pay(int Cost);
	bool Finished(const std::string& Id) const;
};
}
