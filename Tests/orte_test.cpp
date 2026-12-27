// Prueft die eigenen Haeuser aller Orte, Laeden und Clubs: Groesse, Modelle, begehbarer Anteil, freie Wege von der Tuer zu Theke, Waren, Sitzen und allem, was es zu tun gibt.
#include "CallowayOrte.h"
#include "CallowayLage.h"
#include "CallowayNetz.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
using namespace calloway; using namespace calloway::orte;

static int Fehler = 0;
static void Pruefe(bool bGut, const std::string& Was) { if (!bGut) { ++Fehler; std::printf("FEHLER: %s\n", Was.c_str()); } }
static std::string Datei(const std::string& Name) { std::ifstream D("Rohdaten/Modelle/" + Name + ".fbx", std::ios::binary); std::stringstream T; T << D.rdbuf(); return T.str(); }

int main()
{
	int Alle = 0, Offen = 0, Waren = 0, Sitze = 0, Ohne = 0; std::set<std::string> Namen; std::map<std::string, std::string> Fronten;
	const auto Haus = [&](const std::string& Id, const std::string& Name) { ++Alle; const FHaus* H = Finde(Id); Pruefe(H != nullptr, Name + ": hat kein eigenes Haus"); if (H) { Offen += H->bBegehbar; Namen.insert(Id); Pruefe(H->bBegehbar || *H->Grund, Name + ": bleibt ohne Grund zu"); } };
	for (const FLocation& L : Locations()) Haus(L.Id, L.Name);
	for (const FShop& S : Shops()) { const FHaus* H = HausVon(S); if (S.Location < 0 || Friedhof(S.CellX, S.CellY)) Haus(S.Id, S.Name); else Pruefe(H != nullptr, S.Name + ": steckt in keinem Haus"); }
	for (const FEstate& E : Estates()) if (E.Club) Haus(E.Id, E.Name);
	Pruefe(Offen * 100 >= Alle * 80, "Nur " + std::to_string(Offen) + " von " + std::to_string(Alle) + " sind begehbar"); Pruefe(Namen.size() == Haeuser().size(), "Ein Haus gehoert niemandem");
	for (const netz::FAdresse& A : netz::Adressen()) if (const FHaus* H = AufFeld(A.CX, A.CY)) { const FOrtshaus F = Feldhaus(A.CX, A.CY, 0.f); Pruefe(Friedhof(A.CX, A.CY) || (H->Breit <= F.W + 1.f && H->Tief <= F.D + 1.f), std::string(H->Id) + ": passt nicht auf sein Grundstueck, " + std::to_string(H->Breit) + " x " + std::to_string(H->Tief)); }
	for (const FHaus& H : Haeuser()) for (const FMoebel& M : H.Moebel) Namen.insert(Modell(M.Modell));
	for (const std::string& N : Namen) if (N.rfind("SM_", 0) == 0) Pruefe(!Datei(N).empty(), "Modell fehlt: " + N);
	for (const FHaus& H : Haeuser())
	{
		const std::string Id = H.Id, D = Datei("SM_Haus_" + Id); Pruefe(!D.empty(), Id + ": Modell des Hauses fehlt"); Pruefe(!H.bBegehbar || !Datei("SM_Innen_" + Id).empty(), Id + ": Modell des Inneren fehlt"); Pruefe(H.Tueren.N == 0 || !Datei("SM_Tuer_" + Id).empty(), Id + ": Modell der Tuer fehlt");
		if (!D.empty()) { const auto [It, bNeu] = Fronten.insert({D.substr(D.size() / 3, 4000), Id}); Pruefe(bNeu, Id + " sieht aus wie " + It->second); }
		if (!H.bBegehbar) continue;
		FWege W(H); const FOrt Draussen{0.f, -140.f}; Pruefe(Drin(H, {0.f, 200.f}) || H.Tueren.N > 0, Id + ": hinter der Tuer ist nichts");
		Pruefe(W.Kommt(Draussen, {0.f, 130.f}, 60.f) || H.Tueren.N > 0, Id + ": durch die Tuer geht es nicht"); Pruefe(H.bTheke, Id + ": hat keine Theke");
		if (H.bTheke) { Pruefe(W.Kommt(Draussen, {H.Kunde.X, H.Kunde.Y}, 26.f), Id + ": die Theke ist nicht zu erreichen"); Pruefe(Frei(H, {H.Wirt.X, H.Wirt.Y}, 24.f), Id + ": der Mensch hinter der Theke steckt fest"); const float Weit = std::hypot(H.Kunde.X - H.Wirt.X, H.Kunde.Y - H.Wirt.Y); Pruefe(Weit > 90.f && Weit < 330.f, Id + ": Kunde und Bedienung stehen falsch, " + std::to_string(Weit)); }
		Pruefe(H.Tun.N > 0, Id + ": es gibt nichts zu tun");
		// Hinsetzen: aus jeder Ecke zu Fuss vor den Sitz, nie von hinten durch die Lehne
		for (const FTun& T : H.Tun) if (T.bSitzt) { ++Sitze; const auto Gang = ZumSitz(H, T, Draussen); const float A = T.Blick * 3.14159265f / 180.f; bool bVorn = Gang.size() > 1; if (bVorn) { const FOrt V = Gang[Gang.size() - 2]; bVorn = (V.X - T.X) * std::cos(A) + (V.Y - T.Y) * std::sin(A) > -20.f; } Ohne += !bVorn; if (!bVorn) std::printf("  Hinweis: %s, %s: kein Weg vor den Sitz\n", H.Id, T.Text); }
		for (const FTun& T : H.Tun) Pruefe(W.Kommt(Draussen, {T.X, T.Y}, T.bSitzt || T.Art == 0 ? 95.f : 45.f), Id + ": nicht zu erreichen: " + T.Text);
		for (const FMensch& M : H.Leute) Pruefe(Frei(H, {M.X, M.Y}, 16.f) || M.Z > 5.f, Id + ": jemand steckt in einem Moebel bei " + std::to_string(M.X) + " " + std::to_string(M.Y));
		for (const FSitz& T : H.Sitze) Pruefe(!T.bGast || W.Kommt(Draussen, {T.X, T.Y}, 420.f), Id + ": ein Sitz ist nicht zu erreichen, " + std::to_string(T.X) + " " + std::to_string(T.Y));
		// Ohne die Tueren kommt keiner hinein: sonst haben die Waende ein Loch
		FWege Zu(H); for (const FTuer& T : H.Tueren) { const float A = T.Dreh * 3.14159265f / 180.f; for (int I = 0; I < Zu.NX * Zu.NY; ++I) for (float S = 0.f; S <= T.Breit; S += 10.f) { const FOrt P = Zu.Ort(I); if (std::hypot(P.X - T.X + std::cos(A) * S, P.Y - T.Y + std::sin(A) * S) < 42.f) Zu.Frei0[static_cast<size_t>(I)] = 0; } }
		int Loch = 0; FOrt Wo; if (H.Tueren.N > 0 && Zu.Kommt(Draussen, Draussen)) for (int I = 0; I < Zu.NX * Zu.NY; ++I) if (const FOrt P = Zu.Ort(I); Zu.Weit[static_cast<size_t>(I)] >= 0 && Drin(H, P, 60.f) && UnterDach(H, P)) { ++Loch; if (Wo.Y == 0.f) Wo = P; }
		if (Loch > 6) std::printf("  Hinweis %s: %d Stellen im Haus sind auch ohne Tuer erreichbar, zum Beispiel %.0f %.0f\n", H.Id, Loch, static_cast<double>(Wo.X), static_cast<double>(Wo.Y));
	}
	// Wo Auftraege jemanden hinstellen, darf kein Kuebel und keine Wand stehen
	for (int I = 0; I < kLocations; ++I)
	{
		const FLocation& L = Locations()[static_cast<size_t>(I)]; const FHaus* H = AufFeld(L.CellX, L.CellY); if (!H) continue;
		const FPoint T = Tuerpunkt(*H, L.CellX, L.CellY); const auto Steht = [&](FPoint P, const char* Was) { const FOrt Q{(P.X - T.X) * 100.f, (P.Y - T.Y) * 100.f}; Pruefe(Frei(*H, Q, 30.f), L.Id + ": " + Was + " steht in etwas, bei " + std::to_string(Q.X) + " " + std::to_string(Q.Y)); };
		Steht(Doorstep(I), "Treffpunkt"); Steht(Haustuer(I), "Haustuer"); Steht(Treffpunkt(I, EStep::Sit), "Platz an der Bank"); Steht(Treffpunkt(I, EStep::Talk), "Gespraech");
	}
	for (const FShop& S : Shops())
	{
		const FHaus* H = HausVon(S); if (!H || !H->bBegehbar || S.Kind == EShop::Auto) continue;
		const std::vector<laden::FPlatz> P = Plaetze(*H, S); Pruefe(P.size() == S.Goods.size(), S.Name + ": nicht jede Ware hat einen Platz (" + std::to_string(P.size()) + " von " + std::to_string(S.Goods.size()) + ")"); FWege W(*H);
		for (size_t I = 0; I < P.size(); ++I)
		{
			const laden::FPlatz& Q = P[I]; const std::string Name = S.Name + ", " + Goods()[static_cast<size_t>(Q.Gut)].Name; ++Waren; Pruefe(W.Kommt({0.f, -140.f}, Q.Steh, 26.f), Name + ": der Platz davor ist nicht zu erreichen");
			const float Weit = std::hypot(Q.X - Q.Steh.X, Q.Y - Q.Steh.Y); Pruefe(laden::Naechste(P, Q.Steh, {(Q.X - Q.Steh.X) / Weit, (Q.Y - Q.Steh.Y) / Weit}) == static_cast<int>(I), Name + ": davor wird eine andere Ware gewaehlt");
			for (const laden::FKasten& K : H->Hind) if (K.Z1 > 80.f && K.Z1 < 140.f && Q.X > K.X0 && Q.X < K.X1 && Q.Y > K.Y0 && Q.Y < K.Y1 && std::fabs(K.Z1 - Q.Z) < 16.f) Pruefe(Q.SchildZ - 4.3f > Q.Z - .5f, Name + ": das Preisschild steckt in der Theke");
			Pruefe(Q.Z > 30.f && Q.Z < 215.f, Name + ": liegt zu hoch oder zu tief");
			for (size_t V = I + 1; V < P.size(); ++V) Pruefe(std::hypot(P[V].X - Q.X, P[V].Y - Q.Y) > 24.f, Name + ": Waren stehen ineinander");
		}
	}
	Pruefe(Ohne == 0, std::to_string(Ohne) + " von " + std::to_string(Sitze) + " Sitzen nicht von vorn zu erreichen");
	std::printf("%s (orte): %d Orte, Laeden und Clubs, %d davon begehbar (%d %%), %d Waren\n", Fehler ? "GESCHEITERT" : "OK", Alle, Offen, Offen * 100 / std::max(1, Alle), Waren); return Fehler > 0;
}
