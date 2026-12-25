// Prueft Haltungen und Bewegungsuebertragung an echten Skeletten (Tests/figur/*.knochen).
// Ohne Angabe: alle Pruefungen. Mit "zeige <figur> <haltung> <a> <b>" kommt die Haltung als Text heraus, um sie anzusehen.
#include "CallowayFigur.h"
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
		if (H == "telefon") { const Telefon T = Greife(U, A, B); for (const V& W : {T.Mitte, T.Schirm, T.Oben}) std::cout << "ding " << W.X << ' ' << W.Y << ' ' << W.Z << '\n'; }
		if (H == "ziele") { const Waffe W = Ziele(U, 1., Eins({B, 1, 0}), static_cast<int>(A), 1.); for (const V& P : {W.Ort, W.Vorn, W.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		if (H == "schlag") Schlage(U, 1., A, B > 0, 1.);
		if (H == "winke") Winke(U, 1., A);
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
			const V Faust = (U.Ort(MittelL2) + U.Ort(HandL)) * .5; if (Form == 4) PRUEFE(Lang(Faust - (W.Ort + W.Vorn * 27. - W.Oben * 4.4)) < 9); else if (Form == 2 || Form == 3) PRUEFE(Lang(Faust - (W.Ort + W.Vorn * (Form == 2 ? 36. : 31.))) < 9);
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
	FUmzug Leer; PRUEFE(!Leer.Baue({}, Lucian));
	std::cout << "OK (figur): Laufen, Telefon, Waffen, Schlag und Winken an zwei Skeletten geprueft\n"; return 0;
}
