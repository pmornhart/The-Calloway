// THE CALLOWAY - Telefon: Chats, Hafenblick und Radio. Dazu Wohnungen und Clubs mit Gewinnbeteiligung.
// Grundsatz wie in der Stadt: nichts hier macht staerker, und Miete macht nie Schulden.
#include "CallowayCore.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace calloway
{
int FindEstate(const std::string& Id) { for (size_t I = 0; I < Estates().size(); ++I) if (Estates()[I].Id == Id) return static_cast<int>(I); return -1; }
FPoint EstateDoor(int I)
{
	const FEstate& E = Estates()[static_cast<size_t>(I)];
	return {(static_cast<float>(E.CellX) + .5f - kCellsX * .5f) * kCellMeters - 14.5f, (static_cast<float>(E.CellY) + .5f - kCellsY * .5f) * kCellMeters - 29.f};
}
template <class T> static bool Valid(const std::vector<T>& In, int I) { return I >= 0 && I < static_cast<int>(In.size()); }

// --- Apps ---
/** Jede App kommt, wenn die Geschichte einen Grund dafuer liefert. Auftraege muessen ab der Rueckkehr da sein: Dort wird abgebrochen, weitergemacht und erobert. */
const std::vector<FApp>& Apps()
{
	static const std::vector<FApp> All = {
		{EApp::Messages, "nachrichten", "Nachrichten", "", ""}, {EApp::Map, "karte", "Karte", "", ""}, {EApp::Settings, "system", "System", "", ""},
		{EApp::Jobs, "auftraege", "Auftr\303\244ge", "abschied", "Zw\303\266lf Jahre sp\303\244ter gibt es wieder zu tun."},
		{EApp::Radio, "radio", "Radio", "heimkehr", "Mara hat deine alten Sender wieder eingestellt."},
		{EApp::Guards, "bodyguards", "Bodyguards", "schatten", "Isaak geht wieder vor. Hier siehst du, wer bei dir ist."},
		{EApp::Empire, "imperium", "Imperium", "kraehennest", "Der Reiher und das Theater geh\303\266ren dir. Hier siehst du deine Kassen."},
		{EApp::City, "stadt", "Stadt", "suppe", "Anselm kennt jede Ecke: L\303\244den, Verstecke und wer dich sucht."},
		{EApp::Gear, "schneider", "Schneider", "anzug", "Meister Falter hat wieder deine Ma\303\237e."},
		{EApp::Garage, "garage", "Garage", "lieferung", "Am Hafen ist jetzt Platz f\303\274r alle deine Wagen."},
		{EApp::Travel, "schnellreise", "Schnellreise", "zollamt", "Deine Leute kennen jetzt jeden Weg. Im Imperium lassen sie dich hinfahren."},
		{EApp::Social, "hafenblick", "Hafenblick", "koffer", "Dein Name macht wieder die Runde. Hier liest du mit."},
		{EApp::Estate, "immobilien", "Immobilien", "einladung", "Vivienne kennt jedes Haus, das zu haben ist."}};
	return All;
}
static const FApp* FindApp(EApp Id) { for (const FApp& A : Apps()) if (A.Id == Id) return &A; return nullptr; }
bool FGame::HasApp(EApp Id) const { const FApp* A = FindApp(Id); return Id == EApp::Home || (A && Finished(A->After)); }
bool FGame::AppIsNew(EApp Id) const { const FApp* A = FindApp(Id); return A && HasApp(Id) && Social.count(std::string("neu_") + A->Key) != 0; }
bool FGame::SeeApp(EApp Id) { const FApp* A = FindApp(Id); return A && HasApp(Id) && Social.erase(std::string("neu_") + A->Key) != 0; }

// --- Chats ---
bool FGame::ChatOpen(int I) const { return Valid(Chats(), I) && (Finished(Chats()[static_cast<size_t>(I)].After) || Answers.count(Chats()[static_cast<size_t>(I)].Id)); }
bool FGame::AnswerChat(int I, int R)
{
	if (!ChatOpen(I)) return false;
	const FChat& C = Chats()[static_cast<size_t>(I)]; if (!Valid(C.Replies, R) || !Answers.emplace(C.Id, R).second) return false;
	const FChatReply& X = C.Replies[static_cast<size_t>(R)];
	Money = std::max<int64_t>(0, Money + X.Money); Respect += X.Respect; Loyalty = std::clamp(Loyalty + X.Loyalty, 0, 200); Falk = std::clamp(Falk + X.Falk, -100, 100);
	return true;
}
int FGame::ChatsWaiting() const { int N = 0; for (int I = 0; I < static_cast<int>(Chats().size()); ++I) N += ChatOpen(I) && !Answers.count(Chats()[static_cast<size_t>(I)].Id); return N; }

// --- Hafenblick ---
bool FGame::PostVisible(int I) const { if (!Valid(Posts(), I) || InPast()) return false; const FPost& P = Posts()[static_cast<size_t>(I)]; return P.Own ? Social.count("post_" + P.Id) != 0 : Finished(P.After); }
bool FGame::CanPublish(int I) const { if (!Valid(Posts(), I)) return false; const FPost& P = Posts()[static_cast<size_t>(I)]; return P.Own && !Social.count("post_" + P.Id) && (Finished(P.After) || Owns(P.After)); }
bool FGame::Publish(int I) { if (!CanPublish(I)) return false; Social.insert("post_" + Posts()[static_cast<size_t>(I)].Id); Respect += 1; return true; }
bool FGame::Like(int I) { if (!PostVisible(I) || Posts()[static_cast<size_t>(I)].Own) return false; const std::string K = "herz_" + Posts()[static_cast<size_t>(I)].Id; if (!Social.insert(K).second) Social.erase(K); return true; }
bool FGame::Comment(int I) { return PostVisible(I) && !Posts()[static_cast<size_t>(I)].Reply.empty() && Social.insert("wort_" + Posts()[static_cast<size_t>(I)].Id).second; }
int FGame::Likes(int I) const { const FPost& P = Posts()[static_cast<size_t>(I)]; return P.Likes + static_cast<int>(Social.count("herz_" + P.Id)) + (P.Own ? std::min(Respect, 100000) / 4 : 0); }
/** Folgt aus Ruf, eigenen Beitraegen und Kommentaren. Muss deshalb nicht gespeichert werden. */
int FGame::Followers() const
{
	int N = 41 + 9 * std::min(Respect, 100000) + 25 * std::min(Evenings, 10000) * static_cast<int>(std::any_of(Property.begin(), Property.end(), [](const auto& P) { const int E = FindEstate(P.first); return E >= 0 && Estates()[static_cast<size_t>(E)].Club; }));
	for (const FPost& P : Posts()) N += (Social.count("post_" + P.Id) ? P.Likes : 0) + (Social.count("wort_" + P.Id) ? 20 + P.Likes / 10 : 0);
	return N;
}
bool FGame::SetRadio(const std::string& Id)
{
	if (Id == Radio || (!Id.empty() && std::none_of(Stations().begin(), Stations().end(), [&](const FStation& S) { return S.Id == Id; }))) return false;
	Radio = Id; return true;
}

// --- Wohnungen und Clubs ---
bool FGame::Holds(int I) const { return Valid(Estates(), I) && Property.count(Estates()[static_cast<size_t>(I)].Id) != 0; }
bool FGame::RentEstate(int I) { return Valid(Estates(), I) && Property.emplace(Estates()[static_cast<size_t>(I)].Id, FHolding{}).second; }
int FGame::ShareCost(int I) const
{
	if (!Valid(Estates(), I)) return 0;
	const FEstate& E = Estates()[static_cast<size_t>(I)]; const auto H = Property.find(E.Id); const int Has = H == Property.end() ? 0 : H->second.Share;
	return Has >= 100 ? 0 : E.Club ? E.Price * kShareStep / 100 : E.Price;
}
bool FGame::BuyShare(int I)
{
	if (!Pay(ShareCost(I))) return false;
	const FEstate& E = Estates()[static_cast<size_t>(I)]; FHolding& H = Property[E.Id]; H.Share = E.Club ? H.Share + kShareStep : 100;
	if (Owned.insert("anteil_" + E.Id + std::to_string(H.Share)).second) Respect += E.Club ? 5 : 3;   // Kaufen und Verkaufen im Kreis bringt keinen Ruf
	if (E.Club && H.Share == 100) Notices.push_back({E.Name + " geh\303\266rt dir ganz", "Ab jetzt steht dein Name auf der Getr\303\244nkekarte."});
	return true;
}
int FGame::LeaveValue(int I) const { if (!Holds(I)) return 0; const FEstate& E = Estates()[static_cast<size_t>(I)]; return static_cast<int>(static_cast<int64_t>(E.Price) * Property.at(E.Id).Share * 9 / 1000); }
bool FGame::LeaveEstate(int I)
{
	if (!Holds(I)) return false;
	const std::string& Id = Estates()[static_cast<size_t>(I)].Id; Money += LeaveValue(I); Property.erase(Id); if (Home == Id) Home = "reiher"; return true;
}
int FGame::ClubUpgradeCost(int I) const { if (!Holds(I) || !Estates()[static_cast<size_t>(I)].Club) return 0; const FEstate& E = Estates()[static_cast<size_t>(I)]; const int L = Property.at(E.Id).Level; return L >= kMaxClubLevel ? 0 : E.Price * L / 10; }
bool FGame::UpgradeClub(int I) { if (!Pay(ClubUpgradeCost(I))) return false; ++Property[Estates()[static_cast<size_t>(I)].Id].Level; Respect += 3; return true; }
int FGame::EstateBalance(int I) const
{
	if (!Holds(I)) return 0;
	const FEstate& E = Estates()[static_cast<size_t>(I)]; const FHolding& H = Property.at(E.Id);
	if (!E.Club) return H.Share > 0 ? 0 : -E.Rent;
	const int Full = E.Profit * (3 + H.Level) / 4; return H.Share > 0 ? Full * H.Share / 100 : Full - E.Rent;   // Pacht: aller Gewinn, aber jeden Abend Pacht
}
int FGame::EveningBalance() const { int N = 0; for (int I = 0; I < static_cast<int>(Estates().size()); ++I) N += EstateBalance(I); return N; }
void FGame::TickEvening(float S)
{
	if (Property.empty()) { EveningClock = 0.f; return; }
	EveningClock += S; if (EveningClock < kEveningSeconds) return;
	EveningClock = 0.f; ++Evenings; int64_t Sum = 0; std::string Best; int Top = 0;
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I)
	{
		int B = EstateBalance(I); if (B > 0) B = B * (85 + (Evenings * 17 + I * 11) % 31) / 100;   // mal voll, mal leer, im Schnitt 100 %
		if (B > Top) { Top = B; Best = Estates()[static_cast<size_t>(I)].Name; }
		Sum += B;
	}
	if (Sum == 0) return;
	const int64_t Before = Money; Money = std::max<int64_t>(0, Money + Sum); const std::string Text = std::to_string(Sum > 0 ? Sum : Before - Money);
	if (Sum > 0) Notices.push_back({"Abrechnung: +" + Text + " Mark", "Am besten lief es hier: " + Best});
	else Notices.push_back({"Miete: " + Text + " Mark", Before + Sum < 0 ? "Den Rest hat dir der Vermieter erlassen. Er mag deinen Hut." : "P\303\274nktlich bezahlt."});
}
bool FGame::EnterEstate(int I)
{
	const EStep K = Step().Kind; if (!Holds(I) || Estates()[static_cast<size_t>(I)].Club || K == EStep::Fight || K == EStep::Defend || K == EStep::Chase) return false;
	Home = Estates()[static_cast<size_t>(I)].Id; if (!bSeenLast) { Heat = 0.f; bCooled = false; }
	return true;
}
bool FGame::Party(int I)
{
	if (!Holds(I) || !Estates()[static_cast<size_t>(I)].Club || PartyEvening == Evenings) return false;
	PartyEvening = Evenings; Respect += 2; Notices.push_back({"Ein guter Abend", Estates()[static_cast<size_t>(I)].Name + " redet noch morgen von dir."}); return true;
}
void FGame::CheckHome()
{
	const int E = FindEstate(Home); if (E >= 0 ? !Holds(E) || Estates()[static_cast<size_t>(E)].Club : FindHideout(Home) < 0 || !Owns(Home)) Home = "reiher";
}

// --- Speichern ---
void FGame::SavePhone(std::ostream& O) const
{
	O << "HANDY " << (Radio.empty() ? "-" : Radio) << ' ' << Evenings << ' ' << PartyEvening << ' ' << static_cast<int>(EveningClock) << '\n';
	O << Answers.size(); for (const auto& A : Answers) O << ' ' << A.first << ' ' << A.second; O << '\n';
	O << Social.size(); for (const std::string& S : Social) O << ' ' << S; O << '\n';
	O << Property.size(); for (const auto& P : Property) O << ' ' << P.first << ' ' << P.second.Share << ' ' << P.second.Level; O << '\n';
}
bool FGame::LoadPhone(std::istream& I)
{
	std::string W; size_t N = 0; int Clock = 0;
	if (!(I >> W) || W != "HANDY" || !(I >> Radio >> Evenings >> PartyEvening >> Clock) || Evenings < 0 || Evenings > 1000000 || PartyEvening < -1 || PartyEvening > Evenings || Clock < 0 || Clock > static_cast<int>(kEveningSeconds)) return false;
	EveningClock = static_cast<float>(Clock);
	if (!(I >> N) || N > 1000) return false;
	while (N--) { int V = 0; if (!(I >> W >> V) || V < 0 || V > 9) return false; Answers[W] = V; }
	if (!(I >> N) || N > 5000) return false;
	while (N--) { if (!(I >> W)) return false; Social.insert(W); }
	if (!(I >> N) || N > 200) return false;
	while (N--) { FHolding H; if (!(I >> W >> H.Share >> H.Level) || H.Share < 0 || H.Share > 100 || H.Share % kShareStep || H.Level < 1 || H.Level > kMaxClubLevel) return false; Property[W] = H; }
	// Was es nach einem Update nicht mehr gibt, faellt still weg. Der Stand bleibt ladbar.
	std::erase_if(Property, [](const auto& P) { return FindEstate(P.first) < 0; });
	std::erase_if(Answers, [](const auto& A) { return std::none_of(Chats().begin(), Chats().end(), [&](const FChat& C) { return C.Id == A.first && A.second < static_cast<int>(C.Replies.size()); }); });
	if (Radio == "-") Radio.clear(); else if (std::none_of(Stations().begin(), Stations().end(), [&](const FStation& S) { return S.Id == Radio; })) Radio = "halden";
	return true;
}
}
