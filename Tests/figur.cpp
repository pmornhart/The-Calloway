// Prueft Haltungen und Bewegungsuebertragung an echten Skeletten (Tests/figur/*.knochen).
// Ohne Angabe: alle Pruefungen. Mit "zeige <figur> <haltung> <a> <b>" kommt die Haltung als Text heraus, um sie anzusehen.
#include "CallowaySzene.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
using namespace calloway::figur;

#define PRUEFE(X) do { if (!(X)) { std::cerr << "FEHLER Zeile " << __LINE__ << ": " << #X << '\n'; return 1; } } while (false)

static std::vector<FKnochen> Lies(const std::string& Datei)
{
	std::ifstream D(Datei); std::string Zeile, Name, Eltern; std::getline(D, Zeile); std::vector<FKnochen> R; std::map<std::string, int> Nr; FKnochen K;
	while (D >> K.Name >> Eltern >> K.Ort.X >> K.Ort.Y >> K.Ort.Z >> K.Dreh.X >> K.Dreh.Y >> K.Dreh.Z >> K.Dreh.W) { K.Eltern = Nr.count(Eltern) ? Nr[Eltern] : -1; Nr[K.Name] = static_cast<int>(R.size()); R.push_back(K); }
	return R;
}
/** Bewegt eine Puppe: jeder Knochen bekommt eine eigene Drehung, wie in einer Animation. */
static void Bewege(const std::vector<FKnochen>& P, double Zeit, std::vector<V>& O, std::vector<Q>& D)
{
	O.resize(P.size()); D.resize(P.size());
	for (size_t I = 0; I < P.size(); ++I)
	{
		const int E = P[I].Eltern; const std::string& N = P[I].Name; const bool bLinks = N.back() == 'l'; const double S = std::sin(Zeit + (bLinks ? 3.14159 : 0));
		Q R; if (N.rfind("thigh", 0) == 0) R = Um({1, 0, 0}, .5 * S); else if (N.rfind("calf", 0) == 0) R = Um({1, 0, 0}, -.5 * std::max(0., S)); else if (N.rfind("upperarm", 0) == 0) R = Um({1, 0, 0}, -.4 * S); else if (N.rfind("spine", 0) == 0) R = Um({0, 0, 1}, .05 * S);
		if (E < 0) { O[I] = P[I].Ort; D[I] = P[I].Dreh; continue; }
		const Q Mit = D[static_cast<size_t>(E)] * Zurueck(P[static_cast<size_t>(E)].Dreh); O[I] = O[static_cast<size_t>(E)] + Dreh(Mit, P[I].Ort - P[static_cast<size_t>(E)].Ort); D[I] = R * Mit * P[I].Dreh;
	}
}
static bool Laengen(const FUmzug& U, bool bHuefte = false)
{
	const auto& G = U.Grund();
	for (size_t I = 0; I < G.size(); ++I)
	{
		if (G[I].Eltern < 0 || (G[I].Name == "pelvis" && !bHuefte)) continue;
		const size_t E = static_cast<size_t>(G[I].Eltern);
		if (!(std::abs(Lang(U.Orte[I] - U.Orte[E]) - Lang(G[I].Ort - G[E].Ort)) < .02)) { std::cerr << "Knochenlaenge stimmt nicht: " << G[I].Name << '\n'; return false; }
	}
	return true;
}
static void Stehe(FUmzug& U, const std::vector<FKnochen>& P) { U.Rechne([&](int I) { return P[static_cast<size_t>(I)].Ort; }, [&](int I) { return P[static_cast<size_t>(I)].Dreh; }); }

int main(int Zahl, char** Arg)
{
	const std::string Ort = "Tests/figur/"; const auto Lucian = Lies(Ort + "Lucian.knochen"), Mann = Lies(Ort + "Mann1.knochen");
	if (Zahl > 3 && std::string(Arg[1]) == "zeige")
	{
		const auto F = Lies(Arg[2]); FUmzug U; U.Baue(F, F); Stehe(U, F); const std::string H = Arg[3]; const double A = Zahl > 4 ? std::atof(Arg[4]) : 1, B = Zahl > 5 ? std::atof(Arg[5]) : 0;
		// Arme wie im Stand haengen lassen
		for (const bool bR : {true, false}) { const Arm X{bR}; const V S = U.Ort(X.Knochen(Oberarm)); ArmZu(U, X, S + X.Aussen() * 9. + V{0, 6, -49}, {0, -1, 0}, {0, .1, -1}, {0, 1, 0}, 1.); Finger(U, X, .3, .22, 1.); }
		if (H == "ruhe" || H == "verletzt" || H == "treffer" || H == "schlag") Ruhestand(U, H == "schlag" ? 0. : 1.);
		if (H == "treffer") Getroffen(U, A, 1., B, 1.);
		if (H == "telefon") { const Telefon T = Greife(U, A, B); for (const V& W : {T.Mitte, T.Schirm, T.Oben}) std::cout << "ding " << W.X << ' ' << W.Y << ' ' << W.Z << '\n'; }
		if (H == "ziele") { const Waffe W = Ziele(U, 1., Eins({B, 1, 0}), static_cast<int>(A), 1.); for (const V& P : {W.Ort, W.Vorn, W.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		if (H == "schlag") Schlage(U, 1., A, B > 0, 1.);
		if (H == "winke") Winke(U, 1., A);
		if (H == "verletzt") Verletzt(U, 1., A);
		if (H == "szene")
		{	// zeige <knochen> szene <sekunden> <regie,regie,...> [kennung einer aufnahme] [ab welcher sekunde sie laeuft]
			namespace Sz = calloway::szene; Sz::FSpiel Spiel; std::string Wort; const char* Laut = Zahl > 6 ? Sz::Lippen(Arg[6]) : nullptr; const double Ab1 = Zahl > 7 ? std::atof(Arg[7]) : 0; std::vector<std::pair<double, std::string>> Plan;
			for (const char* C = Arg[5];; ++C) { if (*C && *C != ',') { Wort += *C; continue; } const size_t At = Wort.find('@'); Plan.push_back({At == std::string::npos ? 0. : std::atof(Wort.c_str() + At + 1), Wort.substr(0, At)}); Wort.clear(); if (!*C) break; }
			for (int I = 0; I < static_cast<int>(A * 50); ++I) { for (auto& X : Plan) if (!X.second.empty() && I >= X.first * 50) { if (!Spiel.Tue(X.second)) { std::cerr << "unbekannt: " << X.second << '\n'; return 1; } X.second.clear(); } Spiel.Weiter(.02, Laut && I * .02 >= Ab1 ? Sz::MundAus(Laut, I * .02 - Ab1).Offen : 0); }
			const Sz::FAuftritt E = Sz::Spiele(U, Spiel, {}, A, .3); Sz::FMimik M; M.Baue(U); Sz::FGesicht G; if (Laut && A >= Ab1) G.Mund = Sz::MundAus(Laut, A - Ab1); G.Laune = Spiel.Laune; G.Lidschlag = Sz::Blinzeln(A, .3); const V Bl = Sz::Augenspiel(A, .3); G.BlickX = Bl.X; G.BlickY = Bl.Y; M.Lege(U, G);
			std::cout << "hut " << E.Hut.Ort.X << ' ' << E.Hut.Ort.Y << ' ' << E.Hut.Ort.Z << ' ' << E.Hut.Lage.X << ' ' << E.Hut.Lage.Y << ' ' << E.Hut.Lage.Z << ' ' << E.Hut.Lage.W << '\n';
			std::cout << "stuhl " << E.Stuhl << "\nbarhaupt " << Spiel.Barhaupt() << '\n';
			if (E.bWaffeDa) for (const V& P : {E.Pistole.Ort, E.Pistole.Vorn, E.Pistole.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n';
		}
		for (size_t I = 0; I < F.size(); ++I) { const Q D = U.Drehs[I] * Zurueck(F[I].Dreh); std::cout << "knochen " << F[I].Name << ' ' << U.Orte[I].X << ' ' << U.Orte[I].Y << ' ' << U.Orte[I].Z << ' ' << D.X << ' ' << D.Y << ' ' << D.Z << ' ' << D.W << '\n'; }
		return 0;
	}
	PRUEFE(Lucian.size() > 50 && Mann.size() == Lucian.size());
	std::vector<V> O; std::vector<Q> D; const auto OV = [&](int I) { return O[static_cast<size_t>(I)]; }; const auto DV = [&](int I) { return D[static_cast<size_t>(I)]; };
	{	// Gleiche Figur auf sich selbst: muss genau dieselbe Haltung ergeben
		FUmzug U; PRUEFE(U.Baue(Lucian, Lucian) && U.Haltbar());
		for (int T = 0; T < 40; ++T) { Bewege(Lucian, T * .2, O, D); U.Rechne(OV, DV); for (size_t I = 0; I < O.size(); ++I) { const std::string& N = Lucian[I].Name; if (N.find("_03") == std::string::npos) PRUEFE(Lang(U.Orte[I] - O[I]) < .05); } }
	}
	for (const auto* F : {&Lucian, &Mann}) for (const double Ohr : {0., .5, 1.}) for (int Lauf = 0; Lauf < 12; ++Lauf)
	{	// Telefon: kein Finger steckt im Geraet, vor dem Gesicht liegt der Daumen auf der Seite des Bildschirms. Auch, wenn der Arm vorher in Bewegung war.
		FUmzug U; PRUEFE(U.Baue(*F, *F)); Bewege(*F, Lauf * .5, O, D); U.Rechne(OV, DV); const Telefon T = Greife(U, 1., Ohr);
		// Das Handgelenk knickt nicht ab: Unterarm und Hand laufen fast in einer Linie
		if (Ohr == 0. || Ohr == 1.) PRUEFE(Punkt(Eins(U.Ort(Hand) - U.Ort(Unterarm)), Eins(U.Ort(Mittel1) - U.Ort(Hand))) > .90);
		for (int I = 0; I < 4; ++I)
		{
			const auto B1 = static_cast<EKnochen>(Zeige1 + I * 3), B2 = static_cast<EKnochen>(B1 + 1), B3 = static_cast<EKnochen>(B1 + 2); const V Ende = U.Ort(B3) + U.Spitze(B2, B3) * (Lang(U.Ort(B3) - U.Ort(B2)) * .85);
			PRUEFE(Frei(T, U.Ort(B1), U.Ort(B2), .7, .2) && Frei(T, U.Ort(B2), U.Ort(B3), .7) && Frei(T, U.Ort(B3), Ende, .7));
		}
		if (Ohr > 0.) continue;
		const V Kuppe = U.Ort(Daumen3) + U.Spitze(Daumen2, Daumen3) * (Lang(U.Ort(Daumen3) - U.Ort(Daumen2)) * .8); PRUEFE(Frei(T, U.Ort(Daumen2), U.Ort(Daumen3), .55) && Frei(T, U.Ort(Daumen3), Kuppe, .5));
		PRUEFE(Punkt(Kuppe - T.Mitte, T.Schirm) > .8 && Abstand(T, Kuppe) < 1.8);
	}
	for (const auto* F : {&Lucian, &Mann})
	{	// Andere Figur: eigene Knochenlaengen, gleiche Richtung der Arme und Beine, Fuesse am Boden
		const auto& P = F == &Lucian ? Mann : Lucian; FUmzug U; PRUEFE(U.Baue(P, *F)); std::map<std::string, size_t> Nr; for (size_t I = 0; I < P.size(); ++I) Nr[P[I].Name] = I;
		for (int T = 0; T < 60; ++T)
		{
			Bewege(P, T * .13, O, D); U.Rechne(OV, DV); PRUEFE(Laengen(U));
			for (const char* X : {"upperarm_l lowerarm_l", "lowerarm_r hand_r", "thigh_l calf_l", "calf_r foot_r", "index_01_r index_02_r"}) { const std::string S = X; const size_t L = S.find(' '), A = Nr[S.substr(0, L)], B = Nr[S.substr(L + 1)]; PRUEFE(Punkt(Eins(U.Orte[B] - U.Orte[A]), Eins(O[B] - O[A])) > .9999); }
			double Tief = 1e9, TiefP = 1e9; for (const char* X : {"foot_l", "foot_r"}) { const size_t I = Nr[X]; Tief = std::min(Tief, U.Orte[I].Z - (*F)[I].Ort.Z); TiefP = std::min(TiefP, O[I].Z - P[I].Ort.Z); } PRUEFE(std::abs(Tief - TiefP) < 2.5);
		}
		// Telefon: am Ohr liegt es am Kopf an, davor ist es im Blick. Dazwischen springt nichts.
		V Vorher; for (int I = 0; I <= 40; ++I) { Stehe(U, P); const Telefon T = Greife(U, 1., I / 40.); PRUEFE(Laengen(U)); const V Kopf0 = U.Ort(Kopf); if (I == 0) PRUEFE(T.Mitte.Y - Kopf0.Y > 22 && T.Mitte.Y - Kopf0.Y < 45); if (I == 40) PRUEFE(Lang(T.Mitte - Kopf0) < 14 && T.Mitte.X < Kopf0.X - 6); if (I) PRUEFE(Lang(T.Mitte - Vorher) < 4); Vorher = T.Mitte; }
		for (int I = 0; I <= 40; ++I) { Stehe(U, P); Greife(U, I / 40., 0.); PRUEFE(Laengen(U)); }
		for (int Form = 0; Form < 6; ++Form) for (const double Stand : {0., 1.}) for (const double Seite : {-1.5, 0., 1.5})
		{
			Stehe(U, P); const V Hin = Eins({Seite, 1, .2}); const Waffe W = Ziele(U, 1., Hin, Form, Stand); PRUEFE(Laengen(U) && Lang(W.Ort - U.Ort(Hand)) < 13 && Punkt(W.Vorn, Hin) > .9 && W.Oben.Z > .8);
			// Die linke Hand muss wirklich am vorderen Griff sein, der Kolben an der Schulter
			const V Faust = (U.Ort(MittelL2) + U.Ort(HandL)) * .5; if (Form == 4) PRUEFE(Lang(Faust - (W.Ort + W.Vorn * 27. - W.Oben * 4.4)) < 9); else if (Form == 2 || Form == 3) PRUEFE(Lang(Faust - (W.Ort + W.Vorn * (Form == 2 ? 32. : 28.))) < 9);
		}
		for (const bool bR : {true, false}) for (const double Stand : {0., 1.})
		{	// Schlag: trifft weit vorn, Arm fast gestreckt, die schlagende Schulter ist vorn, die Fuesse bleiben am Boden, nichts springt
			double Weit = 0, Streck = 0, Vor = -99; V Alt; for (int I = 0; I <= 60; ++I)
			{
				Stehe(U, P); Schlage(U, 1., I / 60., bR, Stand); PRUEFE(Laengen(U, false)); const Arm A{bR}, B{!bR}; const V H = U.Ort(A.Knochen(Hand)), S = U.Ort(A.Knochen(Oberarm)), E = U.Ort(A.Knochen(Unterarm));
				if (H.Y - U.Ort(Kopf).Y > Weit) { Weit = H.Y - U.Ort(Kopf).Y; Streck = Punkt(Eins(E - S), Eins(H - E)); Vor = S.Y - U.Ort(B.Knochen(Oberarm)).Y; } if (I) PRUEFE(Lang(H - Alt) < 14); Alt = H;
				PRUEFE(Lang(U.Ort(B.Knochen(Hand)) - U.Ort(Kopf)) < 32); if (Stand > 0) PRUEFE(std::abs(U.Ort(FussL).Z - (*F)[Nr["foot_l"]].Ort.Z) < 2.6);
			}
			PRUEFE(Weit > 42 && Streck > .8 && Vor > 8);
		}
		{ Stehe(U, P); const V Ruhe = U.Ort(Hand); Schlage(U, 0., .4, true, 1.); PRUEFE(Lang(U.Ort(Hand) - Ruhe) < .1); V Alt = Ruhe; for (int I = 1; I <= 40; ++I) { Stehe(U, P); Schlage(U, I / 40., 1., true, 1.); PRUEFE(Laengen(U)); if (I > 1) PRUEFE(Lang(U.Ort(Hand) - Alt) < 6); Alt = U.Ort(Hand); } }
		for (int I = 0; I < 30; ++I) { Stehe(U, P); Winke(U, 1., I * .1); PRUEFE(Laengen(U) && U.Ort(Mittel3).Z > U.Ort(Oberarm).Z + 20); }
	}
	namespace Sz = calloway::szene;
	for (const auto* F : {&Lucian, &Mann})
	{	// Szene im Stehen: Hut ab und wieder auf. Die Waffe bleibt weg, auch wenn die Regie sie verlangt: Auf der Strasse bedroht er niemanden.
		FUmzug U; PRUEFE(U.Baue(*F, *F)); Sz::FMimik Mimik; Mimik.Baue(U); PRUEFE(Mimik.Da()); const double Takt = 1. / 60; V HutAlt, HandAlt, LinksAlt;
		{
			Sz::FSpiel A; for (int I = 0; I < 60 * 14; ++I)
			{
				if (I == 60) PRUEFE(A.Tue("hut_waffe"));
				if (I == 60 * 6) PRUEFE(A.Tue("hut_zeigt"));
				if (I == 60 * 9) { PRUEFE(!A.Ruhig() && A.Barhaupt()); A.Ende(); }
				A.Weiter(Takt, .4 + .4 * std::sin(I * Takt * 9)); Stehe(U, *F); const Sz::FAuftritt E = Sz::Spiele(U, A, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U) && !E.bWaffeDa && A.Sitz <= 0);
				if (I) PRUEFE(Lang(E.Hut.Ort - HutAlt) < 3.2 && Lang(U.Ort(Hand) - HandAlt) < 3.6 && Lang(U.Ort(HandL) - LinksAlt) < 3.6);
				HutAlt = E.Hut.Ort; HandAlt = U.Ort(Hand); LinksAlt = U.Ort(HandL); if (I == 30) PRUEFE(Lang(E.Hut.Ort - U.Ort(Kopf)) < 14); if (A.Hut > .4) PRUEFE(Lang(E.Hut.Ort - (U.Ort(MittelL1) + U.Ort(HandL)) * .5) < 24);
			}
			PRUEFE(A.Ruhig() && !A.Barhaupt() && !A.Tue("gibtesnicht"));
		}
		{	// Am Tisch: hinsetzen, Hut ab, Waffe hinlegen, Hut darueber, zeigen, wieder zudecken, alles zurueck, aufstehen
			Sz::FSpiel A; Sz::FAuftritt Alt; bool bLag = false, bGezeigt = false; Stehe(U, *F); const V FussVor = U.Ort(Fuss), FussVorL = U.Ort(FussL);
			for (int I = 0; I < 60 * 42; ++I)
			{
				if (I == 30) PRUEFE(A.Tue("setzen"));
				if (I == 60 * 3) PRUEFE(A.Tue("hut_waffe"));
				if (I == 60 * 15) PRUEFE(A.Tue("hut_zeigt"));
				if (I == 60 * 20) PRUEFE(A.Tue("hut_waffe"));
				if (I == 60 * 25) PRUEFE(A.Tue("waffe_weg"));
				if (I == 60 * 32) A.Ende();
				const Sz::FSpiel Vor1 = A; A.Weiter(Takt, .4); Stehe(U, *F); const Sz::FAuftritt E = Sz::Spiele(U, A, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U));
				if (I) PRUEFE(Lang(E.Hut.Ort - Alt.Hut.Ort) < 3.4 && Lang(U.Ort(Hand) - HandAlt) < 3.8 && Lang(U.Ort(HandL) - LinksAlt) < 3.8 && std::abs(E.Stuhl - Alt.Stuhl) < .5);
				if (E.bWaffeDa && Alt.bWaffeDa) PRUEFE(Lang(E.Pistole.Ort - Alt.Pistole.Ort) < 3.8);
				// Ohne Hand bewegt sich nichts, und nichts liegt im Tisch
				if (A.GriffL <= 0 && A.Ab >= 1) PRUEFE(Lang(E.Hut.Ort - Alt.Hut.Ort) < .02 || Vor1.GriffL > 0);
				if (A.Griff < 1 && A.Zug >= 1 && Vor1.Griff < 1) PRUEFE(Lang(E.Pistole.Ort - Alt.Pistole.Ort) < .02);
				if (A.Ab >= 1) PRUEFE(E.Hut.Ort.Z > Sz::tisch::Hoch + 1.5);
				if (E.bWaffeDa && A.Zug >= 1) PRUEFE(E.Pistole.Ort.Z > Sz::tisch::Hoch + 1);
				for (const EKnochen K : {Hand, HandL, Mittel1, MittelL1}) if (const V P = U.Ort(K); A.Sitz >= 1 && std::hypot(P.X, P.Y - Sz::tisch::Mitte) < Sz::tisch::Radius - 1 && P.Z > 66) PRUEFE(P.Z > Sz::tisch::Hoch);
				PRUEFE(std::abs(U.Ort(Fuss).Z - FussVor.Z) < 2. && std::abs(U.Ort(FussL).Z - FussVorL.Z) < 2.);
				if (I == 60 * 14) { bLag = E.bWaffeDa; PRUEFE(A.Barhaupt() && std::hypot(E.Hut.Ort.X - E.Pistole.Ort.X, E.Hut.Ort.Y - E.Pistole.Ort.Y) < 10 && E.Hut.Ort.Z > E.Pistole.Ort.Z + 1.5 && std::abs(U.Ort(Schenkel).Z - Sz::tisch::Sitzflaeche) < 14); }
				if (I == 60 * 19) { bGezeigt = E.bWaffeDa; PRUEFE(std::hypot(E.Hut.Ort.X - E.Pistole.Ort.X, E.Hut.Ort.Y - E.Pistole.Ort.Y) > 20); }
				if (I == 60 * 31) PRUEFE(!E.bWaffeDa && A.Sitz >= 1);
				Alt = E; HandAlt = U.Ort(Hand); LinksAlt = U.Ort(HandL);
			}
			PRUEFE(bLag && bGezeigt && A.Ruhig()); Sz::FSpiel B; B.Platz(); B.Weiter(Takt, 0); PRUEFE(B.Sitz >= 1 && !B.Ruhig());
		}
		// Jede Geste fuer sich und im Uebergang zur naechsten
		Sz::FSpiel B; V Vorher, VorherL; for (int G = 1; G <= Sz::GesteAnzahl; ++G) { PRUEFE(B.Tue(Sz::GestenNamen[G % Sz::GesteAnzahl])); for (int I = 0; I < 60; ++I) { B.Weiter(Takt, .5); Stehe(U, *F); Sz::Spiele(U, B, Sz::FHutsitz(), G + I * Takt, .7); PRUEFE(Laengen(U)); if (G > 1 || I) PRUEFE(Lang(U.Ort(Hand) - Vorher) < 6 && Lang(U.Ort(HandL) - VorherL) < 6); Vorher = U.Ort(Hand); VorherL = U.Ort(HandL); } }
		// Gesicht: der Kiefer geht beim Sprechen nach unten, die Lider beim Blinzeln auch, der Rest des Koerpers bleibt
		const auto Nr = [&U](const char* N) { const int I = U.Suche(N); return static_cast<size_t>(std::max(0, I)); }; PRUEFE(U.Suche("lip_low") > 0 && U.Suche("lid_l") > 0);
		Stehe(U, *F); const V Lippe = U.Orte[Nr("lip_low")], HandRuhe = U.Ort(Hand); const Q Lid = U.Drehs[Nr("lid_l")];
		Sz::FGesicht S; S.Mund.Offen = 1; Mimik.Lege(U, S); PRUEFE(U.Orte[Nr("lip_low")].Z < Lippe.Z - .5 && Lang(U.Orte[Nr("lip_low")] - Lippe) < 5 && Lang(U.Ort(Hand) - HandRuhe) < .01);
		Stehe(U, *F); Sz::FGesicht Zu; Zu.Lidschlag = 1; Mimik.Lege(U, Zu); const Q Jetzt = U.Drehs[Nr("lid_l")]; PRUEFE(std::abs(Lid.X * Jetzt.X + Lid.Y * Jetzt.Y + Lid.Z * Jetzt.Z + Lid.W * Jetzt.W) < .99);
	}
	// Ein Mensch aus Knochen: Bei jeder Bewegung und zu jeder Zeit bleiben die Arme vor dem Koerper, kein Gelenk knickt weiter als bei einem echten Menschen, keine Waffe geht durch einen Arm.
	const auto Mensch = [](const FUmzug& U, const Waffe* G, double Hutluft = 0) -> int
	{
		const Leib L = Miss(U); const auto Grad = [](V A, V B) { return 57.2958 * std::acos(std::clamp(Punkt(Eins(A), Eins(B)), -1., 1.)); };
		const auto Naehe = [](V A, V B, V C, V D1) { double M = 1e9; for (int I = 0; I <= 8; ++I) for (int J = 0; J <= 8; ++J) M = std::min(M, Lang(Misch(A, B, I / 8.) - Misch(C, D1, J / 8.))); return M; };
		for (const bool bR : {true, false})
		{
			const Arm A{bR}; const V S = U.Ort(A.Knochen(Oberarm)), E = U.Ort(A.Knochen(Unterarm)), H = U.Ort(A.Knochen(Hand)), K = U.Ort(A.Knochen(Mittel1));
			PRUEFE(Steckt(L, E, H, 3. * L.Mass) < 2.4 && Steckt(L, H, K, 1.5) < 2.4 + (bR ? 0 : Hutluft)); PRUEFE(Grad(H - E, K - H) < 72); PRUEFE(Grad(E - S, H - E) < 151);
			const V Un = Eins(H - E), Zurueck1 = S - E; if (Lang(Zurueck1 - Un * Punkt(Zurueck1, Un)) > .45 * Lang(Zurueck1)) PRUEFE(Grad(Quer(U.Ort(A.Knochen(Zeige1)) - U.Ort(A.Knochen(Klein1)), Un), Quer(Zurueck1, Un)) < 118);
			if (G && !bR) PRUEFE(Naehe(G->Ort, G->Ort + G->Vorn * 15., E, H) > 4.4 && Naehe(G->Ort, G->Ort + G->Vorn * 15., S, E) > 4.4);
		}
		PRUEFE(Naehe(U.Ort(Unterarm), U.Ort(Hand), U.Ort(UnterarmL), U.Ort(HandL)) > 2.4);
		return 0;
	};
	for (const auto* F : {&Lucian, &Mann})
	{
		FUmzug U; PRUEFE(U.Baue(*F, *F)); const double Takt = 1. / 60;
		for (int G = 0; G < Sz::GesteAnzahl; ++G) { Sz::FSpiel A; A.Tue(Sz::GestenNamen[G]); for (int I = 0; I < 300; ++I) { if (I == 200) A.Ende(); A.Weiter(Takt, .4 + .4 * std::sin(I * .15)); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr)) return 1; } }
		// Entspannter Stand und Treffer: Fuesse bleiben am Boden, nichts springt, die Beine stehen enger als vorher
		V Alt; for (int I = 0; I <= 60; ++I)
		{
			Stehe(U, *F); const double Breit = std::abs(U.Ort(Fuss).X - U.Ort(FussL).X), Hoch = U.Ort(FussL).Z; Ruhestand(U, 1.); PRUEFE(Laengen(U) && std::abs(U.Ort(FussL).Z - Hoch) < .6 && std::abs(U.Ort(Fuss).X - U.Ort(FussL).X) < std::max(16., Breit * .7)); if (Mensch(U, nullptr)) return 1;
			Getroffen(U, I * Takt, 1., 1., 1.); PRUEFE(Laengen(U) && std::abs(U.Ort(FussL).Z - Hoch) < 1.5); if (I) PRUEFE(Lang(U.Ort(Kopf) - Alt) < 5); Alt = U.Ort(Kopf); if (Mensch(U, nullptr)) return 1;
		}
		// Verletzt: der Arm wird im Stehen und Laufen angewinkelt geschont, kein Sprung beim Ein- und Ausblenden
		for (const bool bGeht : {false, true})
		{
			V Vorher; for (int I = 0; I <= 80; ++I)
			{
				const double M = std::min(1., I / 30.); if (bGeht) { Bewege(*F, I * .1, O, D); U.Rechne(OV, DV); } else Stehe(U, *F);
				Verletzt(U, M, I * Takt); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) return 1; const V H = U.Ort(HandL); if (I) PRUEFE(Lang(H - Vorher) < 9); Vorher = H;
				if (M >= 1) { const V Ober = Eins(U.Ort(OberarmL) - U.Ort(UnterarmL)), Unter = Eins(H - U.Ort(UnterarmL)); const double W = std::acos(Punkt(Ober, Unter)) * 57.3; PRUEFE(W > 60 && W < 125); }
			}
		}
		{ Stehe(U, *F); Schlage(U, 1, .4, true, 1, 0, 78.); PRUEFE(U.Ort(Mittel1).Y < 80 && U.Ort(Mittel1).Y > 60); }
		{ Sz::FSpiel A; for (int I = 0; I < 60 * 10; ++I) { if (I == 30) A.Tue("hut_ab"); if (I == 400) A.Ende(); A.Weiter(Takt, .4); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr)) return 1; } }
		{ Sz::FSpiel A; for (int I = 0; I < 60 * 30; ++I) { if (I == 5) A.Tue("setzen"); if (I == 120) A.Tue("hut_waffe"); if (I == 780) A.Tue("hut_zeigt"); if (I == 1080) A.Ende(); A.Weiter(Takt, .4); Stehe(U, *F); const auto E = Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, E.bWaffeDa && A.Griff >= 1 ? &E.Pistole : nullptr, A.GriffL > .5 && A.Ab < .3 ? 1.6 : 0)) return 1; } } // Hutluft: Die Hand liegt oben auf dem Hut, der gerechnete Kopf ist dort hoeher als der echte
		for (int G = 0; G < Sz::GesteAnzahl; ++G) { Sz::FSpiel A; A.Platz(); A.Tue(Sz::GestenNamen[G]); for (int I = 0; I < 160; ++I) { A.Weiter(Takt, .4 + .4 * std::sin(I * .15)); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr)) return 1; } }
		for (int I = 0; I <= 40; ++I)
		{
			const double M = I / 40.; Stehe(U, *F); Greife(U, M, 0); if (Mensch(U, nullptr)) return 1; Stehe(U, *F); Greife(U, 1, M); if (Mensch(U, nullptr)) return 1; Stehe(U, *F); Winke(U, M, M * 3); if (Mensch(U, nullptr)) return 1;
			for (const bool bR : {true, false}) { Stehe(U, *F); Schlage(U, 1, M, bR, 1); if (Mensch(U, nullptr)) return 1; } for (int Form = 0; Form < 6; ++Form) { Stehe(U, *F); Ziele(U, M, {0, 1, 0}, Form, 1); if (Mensch(U, nullptr)) return 1; }
		}
	}
	{	// Lippen und Regie
		int Offen1 = 0, Zu1 = 0; for (double Zeit = 0; Zeit < 30; Zeit += .01) { const double L = Sz::Blinzeln(Zeit, .4); PRUEFE(L >= 0 && L <= 1); if (L > .9) ++Zu1; if (L < .1) ++Offen1; } PRUEFE(Zu1 > 5 && Offen1 > 2500);
		static const Sz::FRegie Alle[] = {
#include "SzenenData.inl"
		};
		const Sz::FSpiel Leer1; int Mit = 0; for (const Sz::FRegie& R : Alle)
		{
			PRUEFE(Sz::Regie(R.Kennung) == nullptr || std::string(Sz::Regie(R.Kennung)->Worte) == R.Worte); PRUEFE(Sz::Regie(R.Kennung)); const auto W = Sz::Worte(R.Worte); PRUEFE(!W.empty() || !*R.Worte); for (const auto& X : W) { Sz::FSpiel T = Leer1; PRUEFE(T.Tue(X.Was) && X.Wann >= 0 && X.Wann < 20); }
			if (const char* L = Sz::Lippen(R.Kennung)) { ++Mit; double Max = 0; for (double Zeit = 0; Zeit < 25; Zeit += .04) { const Sz::FMund M = Sz::MundAus(L, Zeit); PRUEFE(M.Offen >= 0 && M.Offen <= 1.01); Max = std::max(Max, M.Offen); } PRUEFE(Max > .3 && Sz::MundAus(L, 1e4).Offen < .01); }
		}
		PRUEFE(Mit > 100 && !Sz::Regie("VO_gibtesnicht") && !Sz::Lippen("VO_gibtesnicht"));
		double Max = 0; for (double Zeit = 0; Zeit < 3; Zeit += .02) Max = std::max(Max, Sz::MundAusText("Das ist mein Hafen.", Zeit, 3).Offen); PRUEFE(Max > .3 && Sz::MundAusText("Aha.", 9, 3).Offen < .01);
		for (const char* Satz : {"Wer sind Sie?", "Raus hier!", "Ja.", "Port Halden gehört niemandem, und genau deshalb werde ich es mir jetzt nehmen."}) for (const std::string& W : Sz::VonSelbst(Satz)) { Sz::FSpiel T; PRUEFE(T.Tue(W)); }
	}
	PRUEFE(Sz::Raum("kraehennest", "Rocco Krahl") && Sz::Raum("kraehennest", "Rocco Krahl")->Art == 1 && !Sz::Raum("schatten", "Isaak Brandt"));
	FUmzug Leer; PRUEFE(!Leer.Baue({}, Lucian));
	std::cout << "OK (figur): Laufen, Telefon, Waffen, Schlag, Winken, Szenen am Tisch mit Hut und Waffe, Mund und Regie an zwei Skeletten geprueft\n"; return 0;
}
