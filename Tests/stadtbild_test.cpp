// Prueft Wetter, Hausformen und Stadtplan ohne Unreal. Mit Angabe schreibt es Vorschaudaten:
// welt <Stunde> <0-4> | haeuser | karte <handy|navi|nah> <datei.svg> [x y blick]
#include "CallowayBruecke.h"
#include "CallowayKarte.h"
#include "CallowayLage.h"
#include "CallowayLand.h"
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include "CallowayStadtbild.h"
#include "CallowayWetter.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
using namespace calloway;
static int GChecks = 0;
#define PRUEFE(X) do { ++GChecks; if (!(X)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #X); std::exit(1); } } while (0)
static bool Anteil(float V) { return V >= 0.f && V <= 1.0001f; }

static void Wetterpruefung()
{
	int Zahl[5] = {}; FWelt Alt = Welt(kErsteStunde); bool bTag = false, bNacht = false;
	PRUEFE(Wetter(kErsteStunde) == EWetter::Regen); PRUEFE(Alt.Tag < .01f && Alt.Regen > .7f && Alt.Laternen > .95f && Alt.Fenster > .9f);
	for (double H = kErsteStunde; H < 24.0 * 60; H += .05)
	{
		const FWelt W = Welt(H); ++Zahl[static_cast<int>(Wetter(H))];
		for (const float V : {W.Tag, W.Wolken, W.Regen, W.Nebel, W.Gewitter, W.Nass, W.Fenster, W.Laternen, W.Sterne}) PRUEFE(Anteil(V));
		for (const FTon& T : {W.Zenit, W.Horizont, W.LichtTon}) PRUEFE(T.R >= 0 && T.G >= 0 && T.B >= 0 && T.B <= 1.f);
		// Nichts darf springen: drei Spielminuten sind auf der Uhr hoechstens sieben Sekunden
		PRUEFE(std::fabs(W.Tag - Alt.Tag) < .06f && std::fabs(W.Regen - Alt.Regen) < .13f && std::fabs(W.LichtStark - Alt.LichtStark) < 1.1f && std::fabs(W.Fenster - Alt.Fenster) < .1f && std::fabs(W.Nass - Alt.Nass) < .2f);
		if (W.bSonne != Alt.bSonne) PRUEFE(W.LichtStark < .25f && Alt.LichtStark < .25f); // Lichtwechsel nur, wenn es fast aus ist
		PRUEFE(W.Hoch > 1.f && W.LichtStark >= 0.f); bTag |= W.Tag > .95f; bNacht |= W.Tag < .01f && W.Sterne > .7f; Alt = W;
	}
	PRUEFE(bTag && bNacht); for (const int Z : Zahl) PRUEFE(Z > 0);
	double H = 0; float S = 0; while (H < 24.0) { H = UhrWeiter(H, 1.f); S += 1.f; } PRUEFE(std::fabs(S / 60.f - kTagMinuten - kNachtMinuten) < .2f);
	PRUEFE(std::fabs(UhrBis(22.0, 8.0) - 32.0) < 1e-6 && std::fabs(UhrBis(7.0, 8.0) - 8.0) < 1e-6);
	const FWelt Tag = WeltMit(13.0, EWetter::Klar), Nacht = WeltMit(1.0, EWetter::Klar); PRUEFE(Tag.Tag > .95f && Tag.LichtStark > 5.f && Tag.Laternen < .05f && Nacht.Sterne > .9f && Nacht.LichtStark < 1.2f);
}
struct FStil { const char* Id; float Low, Tall; };
static const FStil Stile[] = {{"altstadt", 11, 9}, {"theater", 16, 22}, {"hafen", 8, 8}, {"bahnhof", 14, 26}, {"galerie", 15, 16}, {"casino", 18, 45}, {"kanal", 9, 10}, {"speicher", 13, 7}, {"oper", 20, 24}, {"kessel", 10, 20}, {"villen", 7, 3}, {"turm", 38, 120}};
/** Alle Haeuser der Stadt in echten Zentimetern: die Orte und Laeden auf ihren Adressen und die Reihen aus dem Netz. */
static std::vector<FTeil> Stadt(std::vector<FHausform>* Formen = nullptr)
{
	std::vector<FTeil> Alle; const auto Hinstellen = [&Alle](const std::vector<FTeil>& Teile) { for (FTeil T : Teile) { const FLage L = Lage({T.X * .01f, T.Y * .01f}); T.X = L.Ort.X * 100.f; T.Y = L.Ort.Y * 100.f; T.Dreh += L.Dreh; Alle.push_back(T); } };
	for (const netz::FAdresse& A : netz::Adressen())
	{
		const std::string& Id = Districts()[static_cast<size_t>(DistrictAt(A.CX, A.CY))].Id; FStil S = Stile[0]; for (const FStil& T : Stile) if (Id == T.Id) S = T; int Ort = -1; for (int L = 0; L < kLocations; ++L) if (Locations()[static_cast<size_t>(L)].CellX == A.CX && Locations()[static_cast<size_t>(L)].CellY == A.CY) Ort = L;
		const float CX = Feldmitte(A.CX, A.CY).X * 100.f, CY = Feldmitte(A.CX, A.CY).Y * 100.f; const unsigned Nr = static_cast<unsigned>(A.CX * 1000 + A.CY * 10); const int Art = WandartFuer(Id, Nr); const FOrtshaus O = Feldhaus(A.CX, A.CY, 1300.f + S.Low * 45.f + static_cast<float>(std::max(Ort, 0) * 37 % 9) * 90.f);
		const FHausform F = Ort >= 0 ? Wahrzeichen(Locations()[static_cast<size_t>(Ort)].Id, CX, CY + O.Y, O.W, O.D, O.H, Art, Nr) : Haus(Id, CX, CY + O.Y, O.W, O.D, 1100.f, Art, false, Nr); Hinstellen(F.Teile); if (Formen) Formen->push_back(F);
	}
	int Nr = 0; for (const netz::FHaus& H : netz::Haeuser()) { const std::vector<FTeil> F = netz::Bauteile(H, Nr++); Alle.insert(Alle.end(), F.begin(), F.end()); }
	return Alle;
}
static void Hauspruefung()
{
	std::vector<FHausform> Formen; Stadt(&Formen); std::set<std::string> Verschieden; size_t Teile = 0;
	for (const FHausform& F : Formen)
	{
		PRUEFE(!F.Teile.empty() && F.Teile[0].Form == ETeil::Wand && F.Teile[0].Z < 20.f); Teile += F.Teile.size(); const FTeil& U = F.Teile[0]; std::string K; float Oben = 0.f;
		for (const FTeil& T : F.Teile)
		{
			PRUEFE(T.W > 0 && T.D > 0 && T.H > 0 && T.Art >= 0 && T.Art < kWandarten); K += static_cast<char>('a' + static_cast<int>(T.Form)); Oben = std::max(Oben, T.Z + T.H);
			const bool bQuer = std::fabs(T.Dreh - 90.f) < 1.f; PRUEFE(std::fabs(T.X - U.X) + (bQuer ? T.D : T.W) * .5f <= U.W * .5f + 420.f && std::fabs(T.Y - U.Y) + (bQuer ? T.W : T.D) * .5f <= U.D * .5f + 420.f); // nichts ragt auf die Strasse
		}
		PRUEFE(Oben < 26000.f); Verschieden.insert(K + std::to_string(U.Art) + std::to_string(static_cast<int>(Oben) / 400));
	}
	for (const netz::FHaus& H : netz::Haeuser()) { std::string K; float Oben = 0.f; for (const FTeil& T : netz::Bauteile(H, static_cast<int>(&H - netz::Haeuser().data()))) { K += static_cast<char>('a' + static_cast<int>(T.Form)); Oben = std::max(Oben, T.Z + T.H); ++Teile; } PRUEFE(!K.empty() && Oben < 40000.f); Verschieden.insert(K + std::to_string(static_cast<int>(H.W) / 4) + "/" + std::to_string(static_cast<int>(Oben) / 400)); }
	PRUEFE(Verschieden.size() > 400); // so viele deutlich verschiedene Haeuser
	// Wahrzeichen: Jedes Modell liegt in Rohdaten, hat dieselben Masse wie im Bauskript und steht irgendwo in der Stadt
	std::ifstream Skript("Tools/werke_bauen.py"); const std::string Text((std::istreambuf_iterator<char>(Skript)), std::istreambuf_iterator<char>()); std::set<ETeil> Benutzt; for (const FHausform& F : Formen) for (const FTeil& T : F.Teile) Benutzt.insert(T.Form);
	for (int I = 0; I < kOrtmodelle; ++I)
	{
		const ETeil Form = static_cast<ETeil>(static_cast<int>(ETeil::Hochofen) + I); const FOrtmodell& M = Ortmodell(Form); PRUEFE(Benutzt.count(Form) == 1 && std::ifstream(std::string("Rohdaten/Modelle/SM_Ort_") + M.Name + ".fbx").good()); char Mass[64]; std::snprintf(Mass, sizeof Mass, ", %.0f, %.0f, %.0f)", static_cast<double>(M.W), static_cast<double>(M.D), static_cast<double>(M.H));
		const size_t Ab = Text.find(std::string("\"") + M.Name + "\": ("); PRUEFE(Ab != std::string::npos && Text.find(Mass, Ab) < Text.find(')', Ab) + 1 && Text.find(Mass, Ab) != std::string::npos);
	}
	for (const char* Id : {"stahlwerk", "kraftwerk", "werft", "bahnhof", "oper", "casino", "bank", "zollamt", "zirkus", "sternwarte"}) { const FOrtshaus O = Ortshaus(Id, 2400.f); const FHausform F = Wahrzeichen(Id, 0.f, O.Y, O.W, O.D, O.H, 0, 5u); PRUEFE(F.Teile[0].Y - F.Teile[0].D * .5f == O.Y - O.D * .5f && F.Teile[0].W == O.W && F.Teile[0].H >= 740.f); } // Tuer, Schaufenster und Schrift bleiben an der Wand
	for (const FTeil& T : Hafenbauten()) PRUEFE(T.W > 0 && T.D > 0 && T.H > 0 && [&T] { const netz::FNah N = netz::Nah({T.X * .01f, T.Y * .01f}, 60.f); return N.Strasse < 0 || T.Z > 500.f || std::fabs(N.Q) > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb + 3.f; }()); // nie auf einer Strasse
	const std::vector<FTeil> Weit = Ferne(); PRUEFE(Weit.size() > 300 && Weit.size() < 2500); for (const FTeil& T : Weit) PRUEFE(!AnLand({T.X * .01f, T.Y * .01f}));
	std::printf("Haeuser %zu, Teile %zu, verschiedene Formen %zu, andere Ufer %zu Teile\n", Formen.size(), Teile, Verschieden.size(), Weit.size());
}
/** Adressen, Kueste, Friedhof: Plan und Stadt passen zusammen, jede Tuer liegt an Land. */
static void Lagepruefung()
{
	for (const netz::FAdresse& A : netz::Adressen())
	{
		const FPoint M = Feldmitte(A.CX, A.CY); PRUEFE(Steht(A.CX, A.CY) && Fern(M) && A.Breite > 5.f && A.Tiefe > 5.f); // ein Fleck gehoert nie zu zwei Adressen, sonst steht man ploetzlich woanders
		for (float X = -A.Breite * .5f + .5f; X < A.Breite * .5f; X += 2.f) for (float Y = kVorn - 5.5f; Y < kVorn + A.Vorplatz + A.Tiefe; Y += 2.f) { const FPoint P{M.X + X, M.Y + Y}, W = Lage(P).Ort; const FPoint Z = Plan(W); PRUEFE(std::hypot(Z.X - P.X, Z.Y - P.Y) < .02f && AnLand(W)); }
	}
	for (int I = 0; I < kLocations; ++I) PRUEFE(AnLand(Lage(Doorstep(I)).Ort) && Steht(Locations()[static_cast<size_t>(I)].CellX, Locations()[static_cast<size_t>(I)].CellY));
	for (size_t I = 0; I < Shops().size(); ++I) PRUEFE(AnLand(Lage(ShopDoor(static_cast<int>(I))).Ort));
	const std::vector<FPoint>& K = Kueste(); PRUEFE(K.size() > 200 && K.size() < 6000); float Rund = 0.f;
	for (size_t I = 0; I < K.size(); ++I) { const FPoint A = K[I], B = K[(I + 1) % K.size()]; const float D = std::hypot(B.X - A.X, B.Y - A.Y); PRUEFE(D > .5f && D < 90.f); Rund += A.X * B.Y - B.X * A.Y; }
	PRUEFE(Rund * .5f > 5.0e6f); for (const FPier& P : Piers()) { PRUEFE(AnLand({P.Fuss.X + (P.Kopf.X - P.Fuss.X) * .9f, P.Fuss.Y + (P.Kopf.Y - P.Fuss.Y) * .9f})); PRUEFE(!AnLand({P.Fuss.X + (P.Kopf.X - P.Fuss.X) * 1.1f, P.Fuss.Y + (P.Kopf.Y - P.Fuss.Y) * 1.1f})); }
	// Friedhof: genau ein Block, Steine auf der Wiese, Weg, Treffpunkt, Kapelle und Laden bleiben frei
	int Hoefe = 0; for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X) if (Friedhof(X, Y)) { ++Hoefe; PRUEFE(Baeume(X, Y).size() == 12); }
	PRUEFE(Hoefe == 1 && Graeber().size() > 70 && std::hypot(Graeber()[0].X, Graeber()[0].Y) < 17.f);
	for (int I = 0; I < kLocations; ++I)
	{	// Die Bank steht an jedem Ort auf dem Gehweg, nie auf der Strasse, und niemand sitzt vor einer Laterne oder in der Ladentuer
		const FLocation& L = Locations()[static_cast<size_t>(I)]; const float CX = Feldmitte(L.CellX, L.CellY).X, CY = Feldmitte(L.CellX, L.CellY).Y; const FSitzbank B = Bank(I); const FPoint Da = Treffpunkt(I, EStep::Sit), Tuer = Doorstep(I);
		PRUEFE(std::fabs(B.Ort.X - CX) < 29.8f && std::fabs(B.Ort.Y - CY) < 29.8f && std::hypot(B.Ort.X - Tuer.X, B.Ort.Y - Tuer.Y) > 3.5f && std::hypot(Da.X - B.Ort.X, Da.Y - B.Ort.Y) < 1.f && AnLand(Lage(B.Ort).Ort));
		// Die Haustuer: mitten vor der Front, einen Schritt vor der Wand, nicht vorn am Gehweg
		const FOrtshaus H = Ortshaus(L.Id.c_str(), 1000.f); const FPoint Ein = Treffpunkt(I, EStep::Enter); const float Wand = CY + (H.Y - H.D * .5f) / 100.f; PRUEFE(std::fabs(Ein.X - CX) < .01f && Wand - Ein.Y > .8f && Wand - Ein.Y < 1.5f && Ein.Y > Tuer.Y + 1.f && AnLand(Lage(Ein).Ort));
		if (!Friedhof(L.CellX, L.CellY)) { PRUEFE(Treffpunkt(I, EStep::Talk).X == Tuer.X && Treffpunkt(I, EStep::Talk).Y == Tuer.Y); continue; }
		// Am Friedhof: Bank und Gespraech innen am neuen Grab, die Bank schaut darauf, kein anderer Stein im Weg
		const FPoint G{CX + Graeber()[0].X, CY + Graeber()[0].Y}, T = Treffpunkt(I, EStep::Talk); PRUEFE(B.Blick == 90.f && std::fabs(B.Ort.X - G.X) < .1f && G.Y - B.Ort.Y > 2.5f && G.Y - B.Ort.Y < 4.f && std::hypot(T.X - G.X, T.Y - G.Y) < 3.f && Treffpunkt(I, EStep::Ride).Y == Tuer.Y);
		for (size_t N = 1; N < Graeber().size(); ++N) PRUEFE(std::hypot(CX + Graeber()[N].X - B.Ort.X, CY + Graeber()[N].Y - B.Ort.Y) > 2.4f && std::hypot(CX + Graeber()[N].X - T.X, CY + Graeber()[N].Y - T.Y) > 1.3f);
		for (const FBaum& X : Baeume(L.CellX, L.CellY)) PRUEFE(std::hypot(CX + X.X - B.Ort.X, CY + X.Y - B.Ort.Y) > 2.5f);
	}
	{	// Wer mitlaeuft, kommt durch das Tor zu Lucian, egal wo beide stehen, und nie durch den Zaun
		const auto Zaun = [](FPoint P) { const float X = std::fabs(P.X), Y = P.Y; return (std::fabs(X - 29.7f) < .4f && Y > -29.6f && Y < 29.7f) || (std::fabs(Y - 29.7f) < .4f && X < 29.7f) || (std::fabs(Y + 29.6f) < .4f && X > 2.55f && X < 29.7f && P.X < 17.f) || (std::fabs(X - 2.55f) < .4f && Y > -29.6f && Y < -23.9f); };
		for (const FPoint Innen : {FPoint{-9.f, -14.f}, {-20.f, -27.f}, {8.f, -26.f}, {20.f, 20.f}, {-9.75f, -14.3f}}) for (const FPoint Aussen : {FPoint{-12.f, -32.f}, {5.f, -31.f}, {33.f, 0.f}, {-33.f, 10.f}, {-5.f, 33.f}, {0.f, -34.f}}) for (const bool bRein : {true, false})
		{
			FPoint P = bRein ? Aussen : Innen; const FPoint Z = bRein ? Innen : Aussen; if (!bRein && Aussen.Y > -30.5f) continue; bool bGut = true; int N = 0;
			for (; N < 4000 && std::hypot(P.X - Z.X, P.Y - Z.Y) > .3f; ++N) { const FPoint W = FriedhofWeg(P, Z); const float D = std::hypot(W.X - P.X, W.Y - P.Y); P = {P.X + (W.X - P.X) / D * std::min(.1f, D), P.Y + (W.Y - P.Y) / D * std::min(.1f, D)}; if (Zaun(P)) bGut = false; }
			if (!bGut || N >= 4000) std::printf("Friedhofsweg %g %g nach %g %g, haengt bei %g %g\n", static_cast<double>(bRein ? Aussen.X : Innen.X), static_cast<double>(bRein ? Aussen.Y : Innen.Y), static_cast<double>(Z.X), static_cast<double>(Z.Y), static_cast<double>(P.X), static_cast<double>(P.Y));
			PRUEFE(bGut && N < 4000);
		}
	}
	for (const FGrab& G : Graeber()) PRUEFE(std::hypot(G.X - EigenesGrab().X, G.Y - EigenesGrab().Y) > 2.6f); // auch vor Lucians eigenem Stein ist Platz
	for (const FGrab& G : Graeber()) { PRUEFE(std::fabs(G.X) > 3.3f && std::fabs(G.X) < 26.5f && G.Y > -28.f && G.Y < 27.f && G.Art >= 0 && G.Art < 3); PRUEFE(!(std::fabs(G.X) < 8.6f && G.Y > 1.4f) && !(G.X > 15.f && G.Y < -11.f)); for (const FGrab& H : Graeber()) PRUEFE(&G == &H || std::hypot(G.X - H.X, G.Y - H.Y) > 2.4f); }
	for (int I = 0; I < kPages; ++I) { const FPage P = Page(I); const FPoint Q{P.X, P.Y}; PRUEFE(P.District == I / kPagesPerDistrict && AnLand(Q) && !netz::ImKanal(Q)); for (const netz::FBaumstelle& T : netz::Baeume()) PRUEFE(std::hypot(T.P.X - P.X, T.P.Y - P.Y) > 1.f); }
	PRUEFE(land::Baeume().size() > 3000 && land::Baeume().size() < 40000); for (const FBaum& T : land::Baeume()) PRUEFE(AnLand({T.X, T.Y}) && Stadtweit({T.X, T.Y}) > 0.f); // nie auf der Strasse
	FGame G; for (int I = 0; I + 1 < kLocations; ++I) { const std::vector<FPoint> W = GebogenerWeg(Route(Doorstep(I), Doorstep(I + 1))); PRUEFE(W.size() >= 2); for (const FPoint& P : W) PRUEFE(AnLand(P)); }
	std::printf("Lage: %zu Adressen, Ufer %zu Punkte\n", netz::Adressen().size(), K.size());
}
/** Alles, was Tools/karte_bauen.py fuer die Karten braucht. Meter in der echten Stadt. */
static void Lagedaten()
{
	bool bErst = true; const auto Komma = [&bErst] { if (!bErst) std::printf(","); bErst = false; }; const auto D = [](float V) { return static_cast<double>(V); };
	const auto Punkte = [&](const std::vector<FPoint>& P) { std::printf("["); for (size_t I = 0; I < P.size(); ++I) std::printf("%s[%.2f,%.2f]", I ? "," : "", D(P[I].X), D(P[I].Y)); std::printf("]"); };
	const auto Teil = [&](const FTeil& T, float Z) { std::vector<FPoint> P; const float C = std::cos(T.Dreh * .0174533f), S = std::sin(T.Dreh * .0174533f); for (const auto& E : {FPoint{-1, -1}, FPoint{1, -1}, FPoint{1, 1}, FPoint{-1, 1}}) { const float A = E.X * T.W * .005f, B = E.Y * T.D * .005f; P.push_back({T.X * .01f + A * C - B * S, T.Y * .01f + A * S + B * C}); } Komma(); std::printf("{\"f\":%d,\"z\":%.0f,\"h\":%.0f,\"a\":%d,\"p\":", static_cast<int>(T.Form), D(T.Z - Z), D(T.H), T.Art); Punkte(P); std::printf("}"); };
	std::printf("{\"kueste\":"); Punkte(Kueste()); std::printf(",\"see\":"); Punkte(See()); std::printf(",\"strassen\":[");
	for (const netz::FStrasse& G : netz::Strassen()) { Komma(); std::printf("{\"klasse\":%d,\"rang\":%d,\"halb\":%.2f,\"weg\":%.2f,\"p\":", static_cast<int>(G.Klasse), G.Rang, D(G.Halb), D(G.Weg)); Punkte(G.P); std::printf("}"); }
	std::printf("],\"bloecke\":["); bErst = true; for (const netz::FBlock& B : netz::Bloecke()) { Komma(); std::printf("{\"bezirk\":%d,\"art\":%d,\"ringe\":[", B.Bezirk, static_cast<int>(B.Art)); for (size_t I = 0; I < B.Ringe.size(); ++I) { if (I) std::printf(","); Punkte(B.Ringe[I]); } std::printf("]}"); }
	std::printf("],\"parkwege\":["); bErst = true; for (const netz::FParkweg& W : netz::Parkwege()) { Komma(); std::printf("{\"halb\":%.2f,\"p\":", D(W.Halb)); Punkte(W.P); std::printf("}"); }
	std::printf("],\"fuellung\":["); bErst = true; for (const netz::FFuellung& F : netz::Fuellungen()) { Komma(); std::printf("[%.1f,%.1f,%.1f,%d,%.1f,%.1f]", D(F.P.X), D(F.P.Y), D(F.Dreh), static_cast<int>(F.Art), D(F.Lang), D(F.Breit)); }
	for (const netz::FHafengut& G : netz::Hafengut()) if (G.Art < 3 || G.Art == 5) { Komma(); std::printf("[%.1f,%.1f,%.1f,%d,%.1f,%.1f]", D(G.P.X), D(G.P.Y), D(G.Dreh), 20 + G.Art, D(G.Lang), D(G.Breit)); }
	// Genau die Dreiecke, die auch im Spiel den Boden bilden: graue Platte und Rasen
	const auto Netz = [&](const netz::FBoden& B) { std::printf("{\"p\":"); Punkte(B.P); std::printf(",\"e\":["); for (size_t I = 0; I < B.Ecken.size(); ++I) std::printf("%s%d", I ? "," : "", static_cast<int>(B.Ecken[I])); std::printf("]}"); };
	std::printf("],\"platte\":"); Netz(netz::Platte()); std::printf(",\"rasen\":["); bErst = true; for (size_t I = 1; I < netz::Belag().size(); I += 2) if (!netz::Belag()[I].Ecken.empty()) { Komma(); Netz(netz::Belag()[I]); }
	std::printf("],\"kanaele\":["); bErst = true; for (const std::vector<FPoint>& K : netz::Kanaele()) { Komma(); Punkte(K); }
	std::printf("],\"gleise\":"); Punkte(netz::Gleise()); std::printf(",\"schienen\":["); bErst = true; for (const netz::FGleisstueck& G : netz::Gleisstuecke()) if (G.bSchiene) { Komma(); const float W = G.Dreh / 57.29578f, X = std::cos(W) * G.Lang * .5f, Y = std::sin(W) * G.Lang * .5f; std::printf("[%.2f,%.2f,%.2f,%.2f]", static_cast<double>(G.P.X - X), static_cast<double>(G.P.Y - Y), static_cast<double>(G.P.X + X), static_cast<double>(G.P.Y + Y)); } std::printf("]"); std::printf(",\"baeume\":["); bErst = true; for (const netz::FBaumstelle& T : netz::Baeume()) { Komma(); std::printf("[%.1f,%.1f,%.2f]", D(T.P.X), D(T.P.Y), D(T.Gross)); }
	std::printf("],\"teile\":["); bErst = true; std::vector<FTeil> Alle = Stadt(); const std::vector<FTeil> Hafen = Hafenbauten(); Alle.insert(Alle.end(), Hafen.begin(), Hafen.end()); for (const FTeil& T : Alle) if (T.W > 160.f && T.D > 160.f) Teil(T, 0.f);
	std::printf("],\"piers\":["); bErst = true; for (const FPier& P : Piers()) { Komma(); Punkte({P.Fuss, P.Kopf}); }
	std::printf("],\"ufer\":["); for (size_t I = 0; I < Ufer().size(); ++I) std::printf("%s%d", I ? "," : "", Ufer()[I].bKai ? 1 : 0);
	// Autobahnen, Landstrassen und Gelaende: Fahrbahnen als Schnitte, Hoehen, Haeuser und Baeume
	std::printf("],\"bahnen\":["); bErst = true;
	for (const ring::FBahn& W : ring::Bahnen()) { Komma(); std::printf("{\"art\":%d,\"haus\":%d,\"p\":[", static_cast<int>(W.Art), W.Haus); for (size_t I = 0; I < W.P.size(); ++I) { const ring::FSchnitt& X = W.P[I]; std::printf("%s[%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%d]", I ? "," : "", D(X.M.X), D(X.M.Y), D(X.Z), D(X.L), D(X.Re), D(X.R.X), D(X.R.Y), X.bErde ? 1 : 0); } std::printf("]}"); }
	const land::FGitter& H = land::Gitter(); std::printf("],\"gelaende\":{\"nx\":%d,\"ny\":%d,\"x\":%.1f,\"y\":%.1f,\"zelle\":%.1f,\"h\":[", H.NX, H.NY, D(H.X0), D(H.Y0), D(land::kZelle)); for (size_t I = 0; I < H.H.size(); ++I) std::printf("%s%.1f", I ? "," : "", D(H.H[I]));
	std::printf("]},\"landteile\":["); bErst = true; for (const FTeil& T : land::Bauten()) if (T.W > 160.f && T.D > 160.f) { float Z = 0.f; land::Boden({T.X * .01f, T.Y * .01f}, Z); Teil(T, Z * 100.f); }
	std::printf("],\"landbaeume\":["); bErst = true; for (const FBaum& T : land::Baeume()) { Komma(); std::printf("[%.1f,%.1f,%.2f]", D(T.X), D(T.Y), D(T.Gross)); }
	std::printf("]}\n");
}
/** Alles fuer die Vorschau der Bruecke und des anderen Ufers (Tests/ferne_ansehen.py): Dreiecke mit 17 Zahlen je Ecke. Stoff: 0 Haus drueben, 1 Wasser, 2 Stahl, 3 Fahrbahn, 4 Beton, 5 Lampe, 6 Rotlicht, 7 Bake, 8 dunkles Metall, 9 Dach, 10 Boden, 11 Gelaender. */
static void Fernsicht(const char* Datei)
{
	std::ofstream O(Datei, std::ios::binary); size_t Zahl = 0;
	const auto Ecke = [&](const float* P, const float* N, const float* Uv, const float* A, const float* B, const float* F, int Stoff) { const float W[17] = {P[0], P[1], P[2], N[0], N[1], N[2], Uv[0], Uv[1], A[0], A[1], B[0], B[1], F[0], F[1], F[2], static_cast<float>(Stoff), 0.f}; O.write(reinterpret_cast<const char*>(W), sizeof W); ++Zahl; };
	const auto Flaeche = [&](const FFlaeche& F, int Stoff) { for (const int I : {0, 1, 2, 0, 2, 3}) Ecke(F.P[I], F.N, F.Uv[I], F.A, F.B, F.Farbe, Stoff); };
	// Kasten, Walze oder Dach aus sechs Ansichten. Neigung kippt um die Querachse wie FRotator in Unreal.
	const auto Teil = [&](FTeil T, bool bPlan, int Stoff, const float* Farbe)
	{
		if (bPlan) { const FLage L = Lage({T.X * .01f, T.Y * .01f}); T.X = L.Ort.X * 100.f; T.Y = L.Ort.Y * 100.f; T.Dreh += L.Dreh; T.W *= L.Mass; T.D *= L.Mass; }
		const float W = T.Dreh / 57.29578f, K = T.Neigung / 57.29578f, C = std::cos(W), S = std::sin(W), CK = std::cos(K), SK = std::sin(K), MZ = T.Z + T.H * .5f;
		const auto Hin = [&](float X, float Y, float Z, float* P, bool bOrt) { const float A = X * CK - Z * SK, B = X * SK + Z * CK; P[0] = A * C - Y * S + (bOrt ? T.X : 0.f); P[1] = A * S + Y * C + (bOrt ? T.Y : 0.f); P[2] = B + (bOrt ? MZ : 0.f); };
		const bool bRund = T.Form == ETeil::Rund || T.Form == ETeil::Rohr || T.Form == ETeil::Lampe || T.Form == ETeil::Rotlicht || T.Form == ETeil::Kuppel || T.Form == ETeil::Spitze || T.Form == ETeil::Krone; const int N = bRund ? (T.H > 900.f && T.W > 300.f ? 20 : 8) : 4; const float Spitz = T.Form == ETeil::Spitze ? .04f : T.Form == ETeil::Krone ? .45f : T.Form == ETeil::Kuppel ? .5f : 1.f, HW = T.W * .5f, HD = T.D * .5f, HH = T.H * .5f; const bool bFirst = T.Form == ETeil::Sattel || T.Form == ETeil::Walm || T.Form == ETeil::Mansarde;
		for (int I = 0; I < N; ++I)
		{
			const float A = (static_cast<float>(I) - .5f) * 6.2831853f / static_cast<float>(N), B = A + 6.2831853f / static_cast<float>(N), R = bRund ? 1.f : 1.41421356f; FFlaeche F{}; const float X0 = std::cos(A) * R * HW, Y0 = std::sin(A) * R * HD, X1 = std::cos(B) * R * HW, Y1 = std::sin(B) * R * HD, OX = bFirst ? (T.Form == ETeil::Sattel ? 1.f : .7f) : Spitz, OY = bFirst ? .02f : Spitz;
			Hin(X0 * OX, Y0 * OY, HH, F.P[0], true); Hin(X1 * OX, Y1 * OY, HH, F.P[1], true); Hin(X1, Y1, -HH, F.P[2], true); Hin(X0, Y0, -HH, F.P[3], true); const float M = (A + B) * .5f, Auf = bFirst ? (std::fabs(std::sin(M)) > .5f ? HD / T.H : .3f) : Spitz < 1.f ? HW * (1.f - Spitz) / T.H : 0.f, L = std::sqrt(1.f + Auf * Auf); Hin(std::cos(M) / L, std::sin(M) / L, Auf / L, F.N, false);
			const float Breit = std::hypot(X1 - X0, Y1 - Y0) * .01f, Hoch = T.H * .01f; F.Uv[1][0] = F.Uv[2][0] = Breit; F.Uv[0][1] = F.Uv[1][1] = Hoch; F.A[0] = Breit; F.A[1] = Hoch; F.B[0] = std::fabs(std::fmod(T.X * .013f + T.Y * .037f, 4000.f)); F.B[1] = static_cast<float>(T.Art % 5); for (int J = 0; J < 3; ++J) F.Farbe[J] = Farbe[J]; Flaeche(F, Stoff);
			FFlaeche D = F; Hin(X0 * OX, Y0 * OY, HH, D.P[0], true); Hin(X1 * OX, Y1 * OY, HH, D.P[1], true); Hin(0, 0, HH, D.P[2], true); Hin(0, 0, HH, D.P[3], true); Hin(0, 0, 1, D.N, false); Flaeche(D, Stoff);
		}
	};
	const float Grau[3] = {.1f, .1f, .105f}, Rot[3] = {.255f, .046f, .024f}, Ziegel[3] = {.115f, .042f, .026f}, Holz[3] = {.19f, .12f, .06f};
	for (const FFlaeche& F : Fernnetz()) Flaeche(F, 0);
	const auto Bau = [&](const FTeil& T, bool bPlan) { switch (T.Form) { case ETeil::Fern: break; case ETeil::Wand: { const float* F = Fernfarbe(T.Art * 16 * 5 + 16); Teil(T, bPlan, 0, F); break; } case ETeil::Stahl: case ETeil::Rohr: Teil(T, bPlan, T.Art == 2 ? 11 : T.Art == 1 ? 8 : 2, Rot); break; case ETeil::Beton: case ETeil::Rund: Teil(T, bPlan, 4, Grau); break; case ETeil::Lampe: Teil(T, bPlan, 5, Grau); break; case ETeil::Rotlicht: Teil(T, bPlan, 6, Grau); break; case ETeil::Bake: Teil(T, bPlan, 7, Grau); break; case ETeil::Holz: Teil(T, bPlan, 9, Holz); break; case ETeil::Sattel: case ETeil::Walm: case ETeil::Mansarde: Teil(T, bPlan, 9, Ziegel); break; case ETeil::Kuppel: case ETeil::Spitze: case ETeil::Krone: Teil(T, bPlan, 9, Grau); break; default: Teil(T, bPlan, 8, Grau); } };
	for (const FTeil& T : Ferne()) Bau(T, false);
	for (const FTeil& T : bruecke::Bauteile()) Bau(T, false);
	for (const FTeil& T : bruecke::Gelaender()) Bau(T, false);
	for (const FTeil& T : Stadt()) Bau(T, false);
	for (const FTeil& T : Hafenbauten()) Bau(T, false);
	for (const FFlaeche& F : bruecke::Netz(bruecke::ENetz::Fahrbahn)) Flaeche(F, 3);
	for (const FFlaeche& F : bruecke::Netz(bruecke::ENetz::Stahl)) { FFlaeche G = F; for (int J = 0; J < 3; ++J) G.Farbe[J] = Rot[J]; Flaeche(G, 2); }
	for (const FFlaeche& F : bruecke::Netz(bruecke::ENetz::Beton)) Flaeche(F, 4);
	for (const bruecke::FLaterne& L : bruecke::Laternen()) { const FPoint P = bruecke::Punkt(L.S, static_cast<float>(L.Seite) * 10.3f), Q = bruecke::Punkt(L.S, static_cast<float>(L.Seite) * 8.4f); const float Z = bruecke::Hoehe(L.S) * 100.f; Teil({ETeil::Stahl, P.X * 100.f, P.Y * 100.f, Z, 16.f, 16.f, 790.f}, false, 8, Grau); Teil({ETeil::Lampe, Q.X * 100.f, Q.Y * 100.f, Z + 780.f, 60.f, 30.f, 14.f}, false, 5, Grau); }
	const auto Platte = [&](FPoint A, FPoint B, FPoint C, FPoint D, float Z, int Stoff) { FFlaeche F{}; int I = 0; for (const FPoint& P : {A, B, C, D}) { F.P[I][0] = P.X * 100.f; F.P[I][1] = P.Y * 100.f; F.P[I++][2] = Z; } F.N[2] = 1.f; F.Farbe[0] = F.Farbe[1] = F.Farbe[2] = .03f; Flaeche(F, Stoff); };
	Platte({-60000, -60000}, {60000, -60000}, {60000, 60000}, {-60000, 60000}, -350.f, 1);
	for (const FUfer& U : Ufer()) { const size_t I = static_cast<size_t>(&U - Ufer().data()); const FUfer& V = Ufer()[(I + 1) % Ufer().size()]; Platte(U.Innen, U.Aussen, V.Aussen, V.Innen, -2.f, 10); Platte({0, 0}, U.Innen, V.Innen, {0, 0}, 0.f, 10); }
	std::printf("%zu Ecken\n", Zahl);
}
static FKartenblick Blick(const std::string& Art, FPoint Ich, float Richtung)
{
	FKartenblick B; B.Ich = B.Mitte = Ich; B.Blick = Richtung; B.bZiel = true; B.Weg = GebogenerWeg(Route(Ich, Doorstep(5))); B.Ziel = Lage(Doorstep(5)).Ort; B.Ich = B.Mitte = Lage(Ich).Ort; Richtung += Biegung(Ich).Dreh; B.Blick = Richtung;
	if (Art == "navi") { B.Breite = 320; B.Hoehe = 210; B.Mass = .95f; B.bKompass = true; B.Dreh = NaviDreh(Richtung); B.Mitte = {B.Ich.X + 45.f * std::cos(Richtung * .0174533f), B.Ich.Y + 45.f * std::sin(Richtung * .0174533f)}; }
	else if (Art == "nah") { B.Breite = 700; B.Hoehe = 440; B.Mass = .8f; B.bNamen = true; }
	else { B.Breite = 700; B.Hoehe = 440; B.Mass = .1f; B.Mitte = {kBildX, kBildY}; Einpassen(B); B.bNamen = true; }
	return B;
}
static void Kartenpruefung()
{
	FGame G; for (const char* Art : {"handy", "navi", "nah"}) for (float W = 0.f; W < 360.f; W += 45.f) for (const FPoint P : {FPoint{0, 0}, FPoint{1270, -940}, FPoint{-1290, 900}})
	{
		const FKartenblick B = Blick(Art, P, W); const std::vector<FKartenform> F = Karte(G, B); PRUEFE(F.size() > 12 && F.size() < 4000);
		FKartenblick Ohne = B; Ohne.bBild = false; PRUEFE(Karte(G, Ohne).size() + 1 >= F.size()); // ohne die Bilder malt sie die Stadt selbst
		for (const FKartenform& K : F) PRUEFE(std::isfinite(K.X) && std::isfinite(K.Y) && std::isfinite(K.X2) && (K.Farbe & 255u) > 0u);
		// Im Navi zeigt der Pfeil immer nach oben: die Spitze liegt ueber dem Schaft
		if (!std::strcmp(Art, "navi")) { const FKartenform& L = F.back(); PRUEFE(L.Art == FKartenform::EArt::Kreis && L.Y < F[F.size() - 2].Y - 8.f); }
	}
	// Karte im Telefon: nie ueber den Bildrand hinaus, und ein Klick trifft genau die gezeichnete Stelle
	for (const float Mass : {.01f, .3f, 9.f}) for (const FPoint P : {FPoint{0, 0}, FPoint{9000, -9000}, FPoint{-9000, 400}})
	{
		FKartenblick B = Blick("nah", {0, 0}, 0.f); B.Mass = Mass; B.Mitte = P; Einpassen(B); const FPoint L = Aufgedeckt(B, 0.f, 0.f), R = Aufgedeckt(B, B.Breite, B.Hoehe);
		PRUEFE((R.X - L.X > kBildMeter ? std::fabs(L.X + R.X - 2.f * kBildX) < 1.f : L.X >= kBildX - kBildMeter * .5f - .5f && R.X <= kBildX + kBildMeter * .5f + .5f) && L.Y >= kBildY - kBildMeter * .5f - .5f && R.Y <= kBildY + kBildMeter * .5f + .5f);
	}
	{ const FKartenblick B = Blick("navi", {163, 5}, 70.f); for (const FKartenform& F : Karte(G, B)) if (F.Art == FKartenform::EArt::Bild) { const FPoint P = Aufgedeckt(B, F.X, F.Y); PRUEFE(std::fabs(P.X - kBildX) < .5f && std::fabs(P.Y - kBildY) < .5f); } }
	PRUEFE(std::fabs(WegMeter({{0, 0}, {30, 40}}) - 50.f) < .01f);
}
static void Svg(const FKartenblick& B, const char* Datei)
{
	FGame G; std::ofstream O(Datei); O << "<svg xmlns='http://www.w3.org/2000/svg' width='" << B.Breite * 3 << "' height='" << B.Hoehe * 3 << "' viewBox='0 0 " << B.Breite << ' ' << B.Hoehe << "' font-family='Libre Franklin,Arial' font-weight='700'>";
	for (const FKartenform& F : Karte(G, B))
	{
		char C[64]; std::snprintf(C, sizeof C, "rgba(%u,%u,%u,%.2f)", F.Farbe >> 24u, (F.Farbe >> 16u) & 255u, (F.Farbe >> 8u) & 255u, static_cast<double>(F.Farbe & 255u) / 255.0);
		switch (F.Art)
		{
		case FKartenform::EArt::Linie: O << "<line x1='" << F.X << "' y1='" << F.Y << "' x2='" << F.X2 << "' y2='" << F.Y2 << "' stroke='" << C << "' stroke-width='" << F.Dick << "' stroke-linecap='butt'/>"; break;
		case FKartenform::EArt::Kreis: O << "<circle cx='" << F.X << "' cy='" << F.Y << "' r='" << F.X2 << "' fill='" << C << "'/>"; break;
		case FKartenform::EArt::Bild: O << "<image href='" << F.Text << ".jpg' x='" << -F.X2 * .5f << "' y='" << -F.X2 * .5f << "' width='" << F.X2 << "' height='" << F.X2 << "' transform='translate(" << F.X << ' ' << F.Y << ") rotate(" << F.Dreh << ")'/>"; break;
		case FKartenform::EArt::Text: O << "<text x='" << F.X << "' y='" << F.Y + F.Dick * .45f << "' font-size='" << F.Dick * 1.33f << "' text-anchor='middle' fill='" << C << "'>" << F.Text << "</text>"; break;
		default: O << "<rect x='" << -F.X2 * .5f << "' y='" << -F.Y2 * .5f << "' width='" << F.X2 << "' height='" << F.Y2 << "' fill='" << C << "' transform='translate(" << F.X << ' ' << F.Y << ") rotate(" << F.Dreh << ")'/>";
		}
	}
	if (B.bKompass || B.Breite > 650.f) O << "<image href='" << (B.bKompass ? "Karte_Rahmen_Navi" : "Karte_Rahmen_Plan") << ".png' x='0' y='0' width='" << B.Breite << "' height='" << B.Hoehe << "'/>";
	O << "</svg>";
}
int main(int N, char** A)
{
	const std::string Was = N > 1 ? A[1] : "";
	if (Was == "ferne" && N > 2) { Fernsicht(A[2]); return 0; }
	if (Was == "welt")
	{
		const FWelt W = WeltMit(std::atof(A[2]), static_cast<EWetter>(std::atoi(A[3])));
		std::printf("{\"Tag\":%g,\"Wolken\":%g,\"Regen\":%g,\"Nebel\":%g,\"Nass\":%g,\"Fenster\":%g,\"Laternen\":%g,\"Sterne\":%g,\"Hoch\":%g,\"Seit\":%g,\"Stark\":%g,\"Licht\":[%g,%g,%g],\"Zenit\":[%g,%g,%g],\"Horizont\":[%g,%g,%g],\"SonneHoch\":%g,\"SonneSeit\":%g,\"MondHoch\":%g,\"MondSeit\":%g,\"Phase\":%g}\n", W.Tag, W.Wolken, W.Regen, W.Nebel, W.Nass, W.Fenster, W.Laternen, W.Sterne, W.Hoch, W.Seit, W.LichtStark, W.LichtTon.R, W.LichtTon.G, W.LichtTon.B, W.Zenit.R, W.Zenit.G, W.Zenit.B, W.Horizont.R, W.Horizont.G, W.Horizont.B, W.SonneHoch, W.SonneSeit, W.MondHoch, W.MondSeit, W.MondPhase);
		return 0;
	}
	if (Was == "haeuser")
	{
		std::vector<FTeil> T = Stadt(); const std::vector<FTeil> Weit = Ferne(); T.insert(T.end(), Weit.begin(), Weit.end()); std::printf("[");
		for (size_t I = 0; I < T.size(); ++I) std::printf("%s[%d,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%d,%.1f,%.2f]", I ? "," : "", static_cast<int>(T[I].Form), T[I].X, T[I].Y, T[I].Z, T[I].W, T[I].D, T[I].H, T[I].Art, T[I].Dreh, T[I].Neigung);
		std::printf("]\n"); return 0;
	}
	if (Was == "lage") { Lagedaten(); return 0; }
	if (Was == "karte") { Svg(Blick(A[2], {N > 4 ? static_cast<float>(std::atof(A[4])) : 163.f, N > 5 ? static_cast<float>(std::atof(A[5])) : 5.f}, N > 6 ? static_cast<float>(std::atof(A[6])) : 0.f), A[3]); return 0; }
	Wetterpruefung(); Lagepruefung(); Hauspruefung(); Kartenpruefung(); std::printf("OK (stadtbild): %d Pruefungen zu Wetter, Haeusern und Karte\n", GChecks);
}
