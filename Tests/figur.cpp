// Prueft Haltungen und Bewegungsuebertragung an echten Skeletten (Tests/figur/*.knochen).
// Ohne Angabe: alle Pruefungen. Mit "zeige <figur> <haltung> <a> <b>" kommt die Haltung als Text heraus, um sie anzusehen.
#include "CallowaySzene.h"
#include "CallowayGlas.h"
#include "CallowayUebergabe.h"
#include "CallowayVorgang.h"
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
/** Puppe wie die von Unreal: In der Grundhaltung stehen Beine und Zehen schon um Aus nach aussen gedreht. */
static std::vector<FKnochen> Puppe(std::vector<FKnochen> P, double Aus)
{
	for (const char* S : {"_l", "_r"})
	{
		std::vector<bool> Drin(P.size()); V M; const Q R = Um({0, 0, 1}, S[1] == 'l' ? -Aus : Aus);
		for (size_t I = 0; I < P.size(); ++I) { if (P[I].Name == std::string("thigh") + S) { Drin[I] = true; M = P[I].Ort; } else if (P[I].Eltern >= 0 && Drin[static_cast<size_t>(P[I].Eltern)]) Drin[I] = true; if (Drin[I]) { P[I].Ort = M + Dreh(R, P[I].Ort - M); P[I].Dreh = R * P[I].Dreh; } }
	}
	return P;
}
/** Die Puppe wartet: Beine breit, Knie weich, Zehen noch weiter aussen. Gang > 0: Sie geht oder rennt, die Beine schwingen gerade nach vorn. */
static void Warte(const std::vector<FKnochen>& P, double Aus, double Gang, double Zeit, std::vector<V>& O, std::vector<Q>& D)
{
	O.resize(P.size()); D.resize(P.size());
	for (size_t I = 0; I < P.size(); ++I)
	{
		const int E = P[I].Eltern; const std::string& N = P[I].Name; if (E < 0) { O[I] = P[I].Ort; D[I] = P[I].Dreh; continue; }
		const Q Mit = D[static_cast<size_t>(E)] * Zurueck(P[static_cast<size_t>(E)].Dreh); O[I] = O[static_cast<size_t>(E)] + Dreh(Mit, P[I].Ort - P[static_cast<size_t>(E)].Ort); Q R; const bool bL = N.back() == 'l'; const double S = std::sin(Zeit + (bL ? 3.14159 : 0)), W = bL ? -1. : 1.;
		if (Gang <= 0) { const V Achse = Dreh(Um({0, 0, 1}, (Aus + .15) * W), {1, 0, 0}); if (N.rfind("thigh", 0) == 0) R = Um(Achse, .16) * Um({0, 0, 1}, .15 * W); else if (N.rfind("calf", 0) == 0) R = Um(Achse, -.30); else if (N.rfind("foot", 0) == 0) R = Um(Achse, .14); if (N == "pelvis") O[I].Z -= 1.5; }
		else { if (N.rfind("thigh", 0) == 0) R = Um({1, 0, 0}, (.15 + .55 * S) * Gang) * Um({0, 0, 1}, -Aus * W); else if (N.rfind("calf", 0) == 0) R = Um({1, 0, 0}, -Gang * (.25 + .9 * std::max(0., std::cos(Zeit + (bL ? 3.14159 : 0))))); else if (N.rfind("upperarm", 0) == 0) R = Um({1, 0, 0}, -.4 * S * Gang); }
		D[I] = R * Mit * P[I].Dreh;
	}
}
/** Beine wie bei einem Menschen: Das Knie zeigt dorthin, wohin der Fuss zeigt, kein X-Bein, kein O-Bein, das Knie geht nie nach hinten durch. */
// Wie weit Telefon und Finger der rechten Hand vom Hut auf dem Kopf weg sind. Negativ: Etwas steckt im Filz.
static double Hutluft1(const FUmzug& U, const Telefon& T)
{
	const Q Lage = U.Seit(Kopf) * Um({0, 1, 0}, -.05) * Um({-1, 0, 0}, -.13), Heim = Zurueck(Lage); const V Ort = U.Ort(Kopf) + Dreh(U.Seit(Kopf), {0, 1.1, 7.6}), E = Kreuz(T.Oben, T.Schirm); double M = 99; const auto Zu = [&](V P) { return hut::Abstand(Dreh(Heim, P - Ort)); };
	for (int I = -4; I <= 4; ++I) for (int J = -8; J <= 8; ++J) for (const double K : {-.4, .4}) M = std::min(M, Zu(T.Mitte + E * (I * .9) + T.Oben * (J * .925) + T.Schirm * K));
	for (const EKnochen B : {Zeige2, Mittel2, Ring2, Klein2}) for (int K = 0; K <= 4; ++K) { const V A = U.Ort(B), C = U.Ort(static_cast<EKnochen>(B + 1)); M = std::min(M, Zu(Misch(A, C + (C - A) * .85, K / 4.)) - .7); }
	return M;
}
/** Der Platz in einem echten Wagen, umgerechnet wie Place in CallowayCar.cpp und SeatOf in CallowayFighter.cpp. */
static FSitz AusWagen(const calloway::glas::FWagenmass& M, bool bLinks)
{
	const double Seite = bLinks ? 1. : -1., HX = bLinks ? M.SitzX : M.BeiX, HY = bLinks ? M.SitzY : M.BeiY, HZ = bLinks ? M.SitzZ : M.BeiZ; const auto Zu = [&](double X, double Y, double Z) { return V{HY - Y, X - HX, Z}; };
	FSitz P; P.bLinks = P.bLenkt = bLinks; P.Huefte = Zu(HX, HY, HZ); P.Lenkrad = Zu(M.LenkX, M.LenkY * Seite, M.LenkZ); P.Angel = Zu(M.AngelX, M.AngelY * Seite, std::max(M.AngelZ, 80.)); P.Lehne = M.Lehne / 57.2958; P.Boden = M.Boden; P.Himmel = M.Himmel;
	for (const calloway::glas::FScheibe& S : M.Scheiben) if (S.bTuer) { P.Kante = S.MZ - S.HZ; P.Dach = S.MZ + S.HZ; P.Griff = Zu(S.MX - S.HX + 6., (M.AngelY - 3.) * Seite, P.Kante - 15.); }
	if (M.GriffZ > 0.) P.Griff = Zu(M.GriffX, M.GriffY * Seite, M.GriffZ);
	for (int I = 0; I < 7; ++I) P.Wand[I] = M.Wand[I] > 0. ? M.Wand[I] - std::abs(HY) : 0.;
	P.Auf = calloway::glas::Tuerwinkel(P.Angel.Y - P.Griff.Y) / 57.2958;
	return P;
}
static int Beine(const FUmzug& U, double AussenMin, double AussenMax, double BeugMax, double Seit = 2.2, double Rolle = 24)
{
	for (const bool bR : {true, false})
	{
		const auto K = [bR](EKnochen X) { return bR ? X : static_cast<EKnochen>(X - Schenkel + SchenkelL); }; const V H = U.Ort(K(Schenkel)), Kn = U.Ort(K(Wade)), F = U.Ort(K(Fuss)), Z = U.Ort(K(Zehen)); const double Aus = Fussaussen(U, bR) * 57.2958;
		const V Bein1 = Eins(F - H), Zeh = std::hypot(Z.X - F.X, Z.Y - F.Y) > .75 * Lang(Z - F) && std::abs(Punkt(Bein1, Eins(V{Z.X - F.X, Z.Y - F.Y, 0}))) > .70 ? Knierichtung(Bein1, Eins(V{Z.X - F.X, Z.Y - F.Y, 0})) : Quer({Z.X - F.X, Z.Y - F.Y, std::hypot(Z.X - F.X, Z.Y - F.Y) > .75 * Lang(Z - F) ? 0. : Z.Z - F.Z}, Bein1), Vor = Kn - H - Bein1 * Punkt(Kn - H, Bein1), Neben = Kreuz(Bein1, Zeh); const double Beug = 57.2958 * std::acos(std::clamp(Punkt(Eins(Kn - H), Eins(F - Kn)), -1., 1.));
		const auto Roll = [&](EKnochen X, V A) { A = Eins(A); return 57.2958 * std::acos(std::clamp(Punkt(Quer(Dreh(U.Seit(K(X)), {0, 1, 0}), A), Quer(Beug > 25 ? Vor : Z - F, A)), -1., 1.)); };
		if (Aus < AussenMin || Aus > AussenMax || Beug > BeugMax || Punkt(Vor, Zeh) < -.6 || std::abs(Punkt(Vor, Neben)) > std::max(Seit, .3 * Punkt(Vor, Zeh)) || Roll(Schenkel, Kn - H) > Rolle || Roll(Wade, F - Kn) > Rolle)
		{ std::cerr << (bR ? "rechtes" : "linkes") << " Bein krumm: Zehen " << Aus << " Grad aussen, Knie " << Beug << " Grad, vor " << Punkt(Vor, Zeh) << " cm, seitlich " << Punkt(Vor, Neben) << " cm, Rolle " << Roll(Schenkel, Kn - H) << " und " << Roll(Wade, F - Kn) << '\n'; return 1; }
	}
	return 0;
}

/** Wie gestreckt ein Arm ist: 1 = ganz durchgedrueckt. Darueber wirkt er laenger, als er ist. */
template <class T> static double Streckung(const T& U, bool bR) { const Arm A{bR}; const V S = U.Ort(A.Knochen(Oberarm)), E = U.Ort(A.Knochen(Unterarm)), H = U.Ort(A.Knochen(Hand)); return Lang(H - S) / (Lang(E - S) + Lang(H - E)); }
/** Regieworte, die nicht die Haltung aendern, sondern etwas in die Hand geben oder das Gespraech unterwegs steuern (CallowayFighter::Act, CallowayMode::PlayCues) */
static bool Anders(const std::string& W) { return W == "liest" || W == "leer" || W == "erst_dort" || W == "wind" || ((W.rfind("gibt_", 0) == 0 || W.rfind("traegt_", 0) == 0) && calloway::vorgang::Heisst(W) != calloway::vorgang::EDing::Nichts); }
/** Nichts springt: Gehen und Rennen bleiben unveraendert, ein Aussetzer fuer ein Bild ist kaum zu sehen, ein Haltungswechsel klingt weich ein. */
static int Ruhig(const std::vector<FKnochen>& P, const std::vector<FKnochen>& F)
{
	std::vector<V> O; std::vector<Q> D; const auto Lauf = [&](FUmzug& U, double Gang, double Zeit) { Warte(P, .2, Gang, Zeit, O, D); U.Rechne([&](int I) { return O[static_cast<size_t>(I)]; }, [&](int I) { return D[static_cast<size_t>(I)]; }); };
	const auto Weit = [](const FUmzug& A, const FUmzug& B) { double M = 0; for (size_t I = 0; I < A.Orte.size(); ++I) M = std::max(M, Lang(A.Orte[I] - B.Orte[I])); return M; };
	for (const double Bilder : {30., 60., 144.})
	{
		const double Dt = 1 / Bilder; FUmzug U, W, Vor1; PRUEFE(U.Baue(P, F) && W.Baue(P, F)); FRuhe R; double Zeit = 0;
		for (int I = 0; I < 3 * static_cast<int>(Bilder); ++I) { Zeit += Dt; Lauf(U, 1., Zeit * 9.); W = U; U.Beruhige(R, Dt); PRUEFE(Weit(U, W) < .01); } // Rennen: kein einziger Eingriff
		PRUEFE(R.Spruenge == 0); PRUEFE(Laengen(U));
		// Ein einzelnes Bild mit falscher Haltung
		Vor1 = U; Lauf(U, -1., 0.); W = U; const double Roh = Weit(W, Vor1); U.Beruhige(R, Dt); PRUEFE(Roh > 15.); PRUEFE(Weit(U, Vor1) < Roh * .12 + 100. * Dt); PRUEFE(Laengen(U));
		for (int I = 0; I < 3; ++I) { Zeit += Dt; Lauf(U, 1., Zeit * 9.); W = U; U.Beruhige(R, Dt); } PRUEFE(Weit(U, W) < Roh * .75);
		// Bleibt es bei der neuen Haltung, kommt er nach und nach dort an
		Vor1 = U; for (int I = 0; I < static_cast<int>(Bilder); ++I) { Lauf(U, -1., 0.); W = U; U.Beruhige(R, Dt); PRUEFE(Weit(U, Vor1) < Roh * .55 + 130. * Dt); Vor1 = U; } PRUEFE(Weit(U, W) < .05);
		// Nur ein Arm: Der Rest bleibt genau, wo er war
		std::vector<bool> Arm1; U.Ast(Schluessel, Arm1); FRuhe A; Lauf(U, -1., 0.); U.Beruhige(A, Dt, 1., Arm1); Lauf(U, 1., 1.); W = U; U.Beruhige(A, Dt, 1., Arm1); PRUEFE(Lang(U.Ort(Kopf) - W.Ort(Kopf)) < 1e-6); PRUEFE(Lang(U.Ort(Fuss) - W.Ort(Fuss)) < 1e-6); PRUEFE(Laengen(U));
	}
	for (double X = -7; X < 7; X += .01) PRUEFE(std::abs(Halb(X + .01) - Halb(X)) < .03); // der Unterarm springt nirgends
	return 0;
}
/** Wie weit ein Oberarm zur Seite absteht, in Grad. */
static double Absteht(const FUmzug& U, bool bR) { const Arm A{bR}; return 57.2958 * std::asin(std::clamp(Punkt(Eins(U.Ort(A.Knochen(Unterarm)) - U.Ort(A.Knochen(Oberarm))), A.Aussen()), -1., 1.)); }
/** Arme haengen am Koerper, egal wie weit die Puppe sie abspreizt. Und ohne die Bewegungen der Puppe geht und rennt die Figur aus eigener Kraft, ohne dass ein Schuh rutscht. */
static int Gang(const std::vector<FKnochen>& F)
{
	const auto Frei = [](const FUmzug& U, double Tief) { const Leib L = Miss(U); for (const bool bR : {true, false}) { const Arm A{bR}; const V E = U.Ort(A.Knochen(Unterarm)), H = U.Ort(A.Knochen(Hand)); if (Steckt(L, E, H, 3.2 * L.Mass) > Tief || Steckt(L, H, U.Ort(A.Knochen(Mittel2)), 1.6) > Tief) { std::cerr << "Arm steckt im Koerper: " << Steckt(L, E, H, 3.2 * L.Mass) << ' ' << Steckt(L, H, U.Ort(A.Knochen(Mittel2)), 1.6) << '\n'; return false; } } return true; };
	const auto Dreh1 = [&F](int I) { return F[static_cast<size_t>(I)].Dreh; }; FUmzug U; PRUEFE(U.Baue(F, F)); PRUEFE(U.Starr(Dreh1));
	// Die Grundhaltung mit weit abgespreizten Armen und eine Puppe, die geht
	std::vector<V> O0; std::vector<Q> D0;
	Stehe(U, F); PRUEFE(!Verrenkt(U)); { FUmzug W; PRUEFE(W.Baue(F, F)); Bewege(F, 1.5, O0, D0); W.Rechne([&](int I) { return O0[static_cast<size_t>(I)]; }, [&](int I) { return D0[static_cast<size_t>(I)]; }); W.Grundstellung(); for (size_t I = 0; I < F.size(); ++I) PRUEFE(Lang(W.Orte[I] - U.Orte[I]) < .01); }
	PRUEFE(Absteht(U, true) > 25); Ruhestand(U, 1.); Aufrecht(U, .9); Anlegen(U, 1.); PRUEFE(Laengen(U)); PRUEFE(Frei(U, .3)); for (const bool bR : {true, false}) { std::cout << "Arm steht ab: " << Absteht(U, bR) << " Grad\n"; PRUEFE(Absteht(U, bR) < 17); }
	std::vector<V> O; std::vector<Q> D; for (double Zeit = 0; Zeit < 6.3; Zeit += .1)
	{
		Bewege(F, Zeit, O, D); if (Zeit > .2 && std::abs(std::sin(Zeit)) > .1) PRUEFE(!U.Starr([&](int I) { return D[static_cast<size_t>(I)]; })); U.Rechne([&](int I) { return O[static_cast<size_t>(I)]; }, [&](int I) { return D[static_cast<size_t>(I)]; });
		const double Vor = (U.Ort(Unterarm) - U.Ort(Oberarm)).Y; Anlegen(U, 1.); PRUEFE(Laengen(U)); PRUEFE(Frei(U, .3)); PRUEFE(Absteht(U, true) < 19 && Absteht(U, false) < 19); PRUEFE(std::abs((U.Ort(Unterarm) - U.Ort(Oberarm)).Y - Vor) < 6.5); // der Schwung bleibt
	}
	for (const double Tempo : {0., 60., 130., 230., 400., 560., 800.}) for (const V Weg : {V{0, 1, 0}, V{0, -1, 0}, V{1, 0, 0}, V{-.7, .7, 0}})
	{
		Stehe(U, F); const double Bein = Beinlang(U), Geht = std::min(1., Tempo / 60.); const FSchritt P = Schritt(Tempo, Bein); double Tief = 99, Hoch = 0; V Alt[2]; double Rutscht = 0, Sprung = 0; std::vector<V> Vor1;
		for (int I = 0; I <= 200; ++I)
		{
			const double T = I / 200.; Stehe(U, F); Eigengang(U, Weg, Tempo, T, T, Geht); if (Tempo <= 0) Ruhestand(U, 1.); PRUEFE(Laengen(U)); PRUEFE(Frei(U, .6)); PRUEFE(Absteht(U, true) < 24 && Absteht(U, false) < 24); PRUEFE(Streckung(U, true) < .985);
			if (Weg.Y > .9) PRUEFE(Beine(U, -3, 16, 155, 3.2, 30) == 0);
			for (int B = 0; B < 2; ++B)
			{
				const V Z = U.Ort(B ? ZehenL : Zehen) + Weg * (P.Weite * T); double TB = T + (B ? .5 : 0); TB -= std::floor(TB); Tief = std::min(Tief, U.Ort(B ? ZehenL : Zehen).Z); Hoch = std::max(Hoch, U.Ort(B ? FussL : Fuss).Z);
				if (Tempo > 0 && I && TB > .02 && TB < P.Stand - .02) Rutscht = std::max(Rutscht, Lang(V{Z.X - Alt[B].X, Z.Y - Alt[B].Y, 0}) * 200 / P.Weite);
				Alt[B] = Z;
			}
			if (!Vor1.empty()) for (size_t K = 0; K < Vor1.size(); ++K) Sprung = std::max(Sprung, Lang(Vor1[K] - U.Orte[K]));
			Vor1 = U.Orte;
		}
		if (Weg.Y > .9 || Rutscht >= .45 || Sprung >= 6.) std::cout << Weg.X << "/" << Weg.Y << " Gang " << Tempo << ": Schritt " << P.Weite << " cm, " << (P.Weite > 0 ? Tempo / P.Weite : 0) << " je Sekunde, Zehen tiefst " << Tief << ", Fuss hoechst " << Hoch << ", rutscht " << Rutscht << ", Sprung " << Sprung << '\n';
		PRUEFE(Tief > F[static_cast<size_t>(U.Knochen(Zehen))].Ort.Z - 1.2); PRUEFE(Rutscht < .45); PRUEFE(Sprung < 6.);
	}
	// Der Ausgleich gegen Spruenge darf den Lauf nicht anfassen: Sonst haengt der Unterschenkel zur Seite weg. Links und rechts laufen gleich, die Spur bleibt schmal.
	for (const double Bilder : {30., 48., 60., 90.}) for (const double Tempo : {130., 400., 800.})
	{
		Stehe(U, F); const double Weite = Schritt(Tempo, Beinlang(U)).Weite; FRuhe R; FUmzug W; PRUEFE(W.Baue(F, F)); double Daneben = 0, Breit = 0;
		for (int I = 0; I < 3 * static_cast<int>(Bilder); ++I)
		{
			const double T = I / Bilder; Stehe(U, F); Eigengang(U, V{0, 1, 0}, Tempo, T * Tempo / Weite, T, 1.); W = U; U.Beruhige(R, 1 / Bilder, 1., {}, I > Bilder * .25); if (I < Bilder) continue;
			for (const EKnochen K : {Fuss, FussL, Wade, WadeL}) Daneben = std::max(Daneben, Lang(U.Ort(K) - W.Ort(K)));
			for (const EKnochen K : {Fuss, FussL}) Breit = std::max(Breit, std::abs(U.Ort(K).X));
		}
		if (Daneben > 1.) std::cout << "Lauf " << Tempo << " bei " << Bilder << " Bildern: daneben " << Daneben << " cm, breit " << Breit << " cm\n";
		PRUEFE(Daneben < 1. && Breit < 13.);
	}
	return 0;
}
/** Blicke und Nicken: Der Kopf dreht sich in die richtige Richtung, ohne Ruck, und die Hand liegt auf der Brust, nicht darin. */
static int Blicke(const std::vector<FKnochen>& F)
{ using namespace calloway::szene;
	for (const double Seit : {-1.05, -.5, .5, 1.05}) for (const char* Wort : {"", "nickt", "schuettelt", "umsehen", "denkt", "senkt", "herz"})
	{
		FSpiel A; const std::string W = Wort; if (!W.empty()) PRUEFE(A.Tue(W)); A.ZielSeit = W == "umsehen" ? 0. : Seit; A.ZielHoch = .2; FUmzug U, V0; PRUEFE(U.Baue(F, F) && V0.Baue(F, F)); V Vor1; double Weit = 0;
		for (int I = 0; I < 300; ++I)
		{
			A.Weiter(1 / 60., 0.); Stehe(U, F); Spiele(U, A, {}, I / 60., .3); const V Nase = Dreh(U.Seit(Kopf), {0, 1, 0}); if (I) Weit = std::max(Weit, Lang(Nase - Vor1)); Vor1 = Nase;
		}
		Stehe(V0, F); PRUEFE(Weit < .075); PRUEFE(Laengen(U)); PRUEFE(std::abs(A.Seit - A.ZielSeit) < .02);
		if (W != "umsehen") PRUEFE(Seit < 0 ? Vor1.X > .3 * -Seit : Vor1.X < -.3 * Seit); // X zeigt nach links
		if (W != "senkt") PRUEFE(Vor1.Z > .02);
	}
	{ FSpiel A; A.Tue("herz"); FUmzug U; U.Baue(F, F); for (int I = 0; I < 90; ++I) A.Weiter(1 / 60., 0.); Stehe(U, F); Spiele(U, A, {}, 1., .3); const V H = U.Ort(Hand), B = (U.Ort(Oberarm) + U.Ort(OberarmL)) * .5; std::cout << "Hand am Herzen: rechts " << -(H - B).X << ", vor " << (H - B).Y << ", hoch " << (H - B).Z << " Streckung " << Streckung(U, true) << '\n'; PRUEFE((H - B).Y > 14 && (H - B).Y < 24 && std::abs((H - B).X) < 10 && Laengen(U)); }
	return 0;
}
int main(int Zahl, char** Arg)
{
	const std::string Ort = "Tests/figur/"; const auto Lucian = Lies(Ort + "Lucian.knochen"), Mann = Lies(Ort + "Mann1.knochen"), Mara = Lies(Ort + "Frau4.knochen");
	if (Zahl > 1 && std::string(Arg[1]) == "nurgang") { PRUEFE(Gang(Lucian) == 0); PRUEFE(Gang(Mann) == 0); return 0; }
	if (Zahl > 3 && std::string(Arg[1]) == "zeige")
	{
		const auto F = Lies(Arg[2]); FUmzug U; const std::string H = Arg[3]; const double A = Zahl > 4 ? std::atof(Arg[4]) : 1, B = Zahl > 5 ? std::atof(Arg[5]) : 0; U.Baue(F, F); if (std::string(Arg[2]).find("Frau4") != std::string::npos && !std::getenv("FLACH")) U.Busen = Brustmass("Frau4"); Stehe(U, F);
		if (H == "warte" || H == "gang") { const auto P = Puppe(F, .2); std::vector<V> O1; std::vector<Q> D1; Warte(P, .2, H == "gang" ? A : 0., B, O1, D1); U.Baue(P, F); U.Rechne([&](int I) { return O1[static_cast<size_t>(I)]; }, [&](int I) { return D1[static_cast<size_t>(I)]; }); if (H == "warte") Ruhestand(U, A); }
		// Arme wie im Stand haengen lassen
		for (const bool bR : {true, false}) { const Arm X{bR}; const V S = U.Ort(X.Knochen(Oberarm)); ArmZu(U, X, S + X.Aussen() * 9. + V{0, 6, -49}, {0, -1, 0}, {0, .1, -1}, {0, 1, 0}, 1.); Finger(U, X, .3, .22, 1.); }
		if (H == "ruhe" || H == "verletzt" || H == "treffer" || H == "schlag") Ruhestand(U, H == "schlag" ? 0. : 1.);
		if (H == "eigen") { Stehe(U, F); Eigengang(U, {0, 1, 0}, A, B, B, std::min(1., A / 60)); if (A <= 0) Ruhestand(U, 1.); } // zeige <knochen> eigen <tempo> <takt>
		if (H == "anlegen") { Stehe(U, F); Ruhestand(U, 1.); Aufrecht(U, .9); Anlegen(U, A); }
		if (H == "treffer") Getroffen(U, A, 1., B, 1.);
		if (H == "telefon") { const Telefon T = Greife(U, A, B); for (const V& W : {T.Mitte, T.Schirm, T.Oben}) std::cout << "ding " << W.X << ' ' << W.Y << ' ' << W.Z << '\n'; }
		if (H == "ziele") { const Waffe W = Ziele(U, 1., Eins({B, 1, 0}), static_cast<int>(A), 1.); for (const V& P : {W.Ort, W.Vorn, W.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		if (H == "schlag") Schlage(U, 1., A, B > 0, 1.);
		if (H == "winke") Winke(U, 1., A);
		if (H == "andacht") { Ruhestand(U, 1.); Andacht(U, 1.); }
		if (H == "schirm") { Ruhestand(U, 1.); const FStock K = Beschirmt(U, 1., A); const V X = Quer({0, 1, 0}, K.Oben); for (const V& P : {K.Ort, X, K.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		const auto Ding = [](const char* Wort, V O1, V V1, V H1) { for (const V& P : {O1, V1, H1}) std::cout << Wort << ' ' << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; };
		if (H == "lade")
		{	// zeige <knochen> lade <form> <ablauf 0 bis 1>
			Ruhestand(U, 1.); const FLaden W = Lade(U, 1., {0, 1, 0}, static_cast<int>(A), B, 1.); std::cout << "form " << A << "\nmagmass " << W.Mass.X << ' ' << W.Mass.Y << ' ' << W.Mass.Z << '\n'; Ding("waffe", W.W.Ort, W.W.Vorn, W.W.Oben); if (W.bNeu) Ding("magazin", W.Neu.Ort, W.Neu.Vorn, W.Neu.Oben); if (W.bAlt) Ding("altes", W.Alt.Ort, W.Alt.Vorn, W.Alt.Oben);
		}
		if (H == "luft") InDerLuft(U, 1., A, 0., B); // zeige <knochen> luft <steig 1 bis -1> <lauf 0 oder 1>
		if (H == "absprung") { Ruhestand(U, 1.); Absprung(U, A); }
		if (H == "druecke") { Ruhestand(U, 1.); Druecke(U, true, {-10, A > 0 ? A : 45, 112}, {std::sin(B), std::cos(B), 0}, 1.); }
		if (H == "trage" || H == "koffer" || H == "reiche" || H == "notiere") { Ruhestand(U, 1.); const FLast L = H == "trage" ? Trage(U, 1.) : H == "notiere" ? Notiere(U, 1., A) : Halte(U, 1., H == "reiche" ? 1. : 0., H == "koffer"); for (const V& P : {L.Ort, L.Vorn, L.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		if (H == "gibt" || H == "nimmt" || H == "gibtschirm" || H == "nimmtschirm") { Ruhestand(U, 1.); const bool bG = H[0] == 'g', bS = H.size() > 6; if (bG == (A < kWechsel)) { if (bS) Beschirmt(U, 1., 0.); else Halte(U, 1., 0., false); } const FLast L = Uebergib(U, {{0, 58, bS ? 124. : 112.}, {0, bG ? 1. : -1., 0}, bG, bS, bS ? 11. : B > 0 ? B : 11.}, A); for (const V& P : {L.Ort, L.Vorn, L.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		if (H == "mantel" || H == "buchzug") { Ruhestand(U, 1.); FLast L; if (H == "buchzug") L = Notizbuch(U, A, 0., false).Lage; else { Halte(U, Glatt((A - .5) / .4), 0., false); Mantel(U, A); L = InHand(U); } for (const V& P : {L.Ort, L.Vorn, L.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n'; }
		if (H == "geduckt") { Ruhestand(U, 1.); Geduckt(U, 1., A, 1.); }
		if (H == "gefesselt") { Ruhestand(U, 1.); Gefesselt(U, A); }
		if (H == "deckt") { Geduckt(U, 1., A, 1.); const Waffe W = Ziele(U, 1., {0, 1, 0}, static_cast<int>(B), 0.); Ding("waffe", W.Ort, W.Vorn, W.Oben); }
		if (H == "schwimm") Schwimmen(U, 1., A, B); // zeige <knochen> schwimm <0 tritt Wasser, 1 krault> <takt>
		if (H == "leiter") calloway::griff::Leiter(U, 1., A);
		if (H == "lande") { Ruhestand(U, 1.); Landung(U, A, 1.); }
		if (H == "steig" || H == "steuer" || H == "mitfahrt" || H == "schlaff" || H == "kabel")
		{	// steig <ablauf 0 bis 1> <1 = rechte Tuer>, steuer <lenk> <telefon 0, 1 vor dem gesicht, 2 am ohr>, mitfahrt <0>, schlaff <wie weit gesunken 0 bis 1> <-1 kopf nach rechts, 1 nach links>
			FSitz P; if ((H == "steig" && B > 0) || H == "mitfahrt") { P.bLinks = P.bLenkt = false; P.Griff.X *= -1; P.Angel.X *= -1; } if (const char* W = std::getenv("WAGEN")) if (const auto* M = calloway::glas::Finde(W)) P = AusWagen(*M, P.bLinks); /* WAGEN=SM_Coupe: echter Wagen */ Ruhestand(U, 1.); const double Offen = H == "steig" ? Tuer(A) : 0; if (H == "steig") Einsteigen(U, A, P); else if (H == "schlaff") Schlaff(U, P, A, B < 0 ? -1. : 1.); else if (H == "kabel") Kurzschluss(U, P, A, B);
			else { const Telefon T = AmSteuer(U, P, A, B > 0 ? 1. : 0., B > 1 ? 1. : 0.); if (B > 0) Ding("handy", T.Mitte, T.Schirm, T.Oben); }
			const V Mi = Tuerpunkt(P, Offen, .5, 0., -20.); Ding("tuer", Mi, Eins(P.Angel - P.Griff).Y > 0 ? Eins(Tuerpunkt(P, Offen, 0., 0., 0.) - Tuerpunkt(P, Offen, 1., 0., 0.)) : V{0, 1, 0}, {0, 0, 1}); if (P.bLenkt) Ding("lenkrad", P.Lenkrad, P.Neig, {0, .4, .9}); std::cout << "sitz " << P.Huefte.X << ' ' << P.Huefte.Y << ' ' << P.Huefte.Z - 10 << '\n';
		}
		if (H == "schuss" || H == "beischuss")
		{	// schuss <winkel in grad, links positiv> <heben 0 bis 1>[.f = form], beischuss: der Mitfahrer rechts
			FSitz P; if (H == "beischuss") { P.bLinks = P.bLenkt = false; P.Griff.X *= -1; P.Angel.X *= -1; } if (const char* W1 = std::getenv("WAGEN")) if (const auto* M = calloway::glas::Finde(W1)) P = AusWagen(*M, P.bLinks); Ruhestand(U, 1.); const V Ri{std::sin(A / 57.2958), std::cos(A / 57.2958), 0}; const int Form = B > 1 ? 4 : 0;
			const Waffe W = AmSteuerZiele(U, P, 0., Ri, SchussHand(P, Ri), std::min(1., B), Form); std::cout << "form " << Form << '\n'; Ding("waffe", W.Ort, W.Vorn, W.Oben);
			const double s = P.bLinks ? 1 : -1; Ding("tuer", {P.Angel.X, P.Griff.Y + 40, P.Kante - 45}, {0, 1, 0}, {0, 0, 1}); (void)s; if (P.bLenkt) Ding("lenkrad", P.Lenkrad, P.Neig, {0, .4, .9}); std::cout << "sitz " << P.Huefte.X << ' ' << P.Huefte.Y << ' ' << P.Huefte.Z - 10 << '\n';
		}
		if (H == "verletzt") Verletzt(U, 1., A);
		if (H == "schub")
		{	// zeige <knochen> schub <1 steht, 0 geht> <takt des schritts>
			if (A < 1) { const auto P = Puppe(F, .2); std::vector<V> O1; std::vector<Q> D1; Warte(P, .2, 1. - A, B, O1, D1); U.Baue(P, F); U.Rechne([&](int I) { return O1[static_cast<size_t>(I)]; }, [&](int I) { return D1[static_cast<size_t>(I)]; }); } else Ruhestand(U, 1.);
			Anschieben(U, 1., 1., A, B); std::cout << "hut 0 0 0 0 0 0 1\nstuhl -900\nbarhaupt 1\n";
		}
		if (H == "szene")
		{	// zeige <knochen> szene <sekunden> <regie,regie,...> [kennung einer aufnahme] [ab welcher sekunde sie laeuft]
			namespace Sz = calloway::szene; Sz::FSpiel Spiel; if (const char* Tafel = std::getenv("TAFEL")) std::sscanf(Tafel, "%lf,%lf,%lf", &Spiel.Tafel.Mitte, &Spiel.Tafel.Radius, &Spiel.Tafel.Hoch); if (const char* N = std::getenv("NEBEN")) { Spiel.Neben = std::atof(N); Spiel.Tafel.Radius = -100; } std::string Wort; const char* Laut = Zahl > 6 ? Sz::Lippen(Arg[6]) : nullptr; const double Ab1 = Zahl > 7 ? std::atof(Arg[7]) : 0; std::vector<std::pair<double, std::string>> Plan;
			for (const char* C = Arg[5];; ++C) { if (*C && *C != ',') { Wort += *C; continue; } const size_t At = Wort.find('@'); Plan.push_back({At == std::string::npos ? 0. : std::atof(Wort.c_str() + At + 1), Wort.substr(0, At)}); Wort.clear(); if (!*C) break; }
			for (int I = 0; I < static_cast<int>(A * 50); ++I) { for (auto& X : Plan) if (!X.second.empty() && I >= X.first * 50) { if (!Spiel.Tue(X.second)) { std::cerr << "unbekannt: " << X.second << '\n'; return 1; } X.second.clear(); } Spiel.Weiter(.02, Laut && I * .02 >= Ab1 ? Sz::MundAus(Laut, I * .02 - Ab1).Offen : 0); }
			const Sz::FAuftritt E = Sz::Spiele(U, Spiel, {}, A, .3); Sz::FMimik M; M.Baue(U); Sz::FGesicht G; if (Laut && A >= Ab1) G.Mund = Sz::MundAus(Laut, A - Ab1); G.Laune = Spiel.Laune; G.Lidschlag = std::max(Spiel.Lider(), Sz::Blinzeln(A, .3)); const V Bl = Sz::Augenspiel(A, .3); G.BlickX = Bl.X; G.BlickY = Bl.Y; M.Lege(U, G);
			std::cout << "hut " << E.Hut.Ort.X << ' ' << E.Hut.Ort.Y << ' ' << E.Hut.Ort.Z << ' ' << E.Hut.Lage.X << ' ' << E.Hut.Lage.Y << ' ' << E.Hut.Lage.Z << ' ' << E.Hut.Lage.W << '\n';
			std::cout << "stuhl " << E.Stuhl << "\nbarhaupt " << Spiel.Barhaupt() << '\n';
			if (E.bWaffeDa) for (const V& P : {E.Pistole.Ort, E.Pistole.Vorn, E.Pistole.Oben}) std::cout << "ding " << P.X << ' ' << P.Y << ' ' << P.Z << '\n';
		}
		for (size_t I = 0; I < F.size(); ++I) { const Q D = U.Drehs[I] * Zurueck(F[I].Dreh); std::cout << "knochen " << F[I].Name << ' ' << U.Orte[I].X << ' ' << U.Orte[I].Y << ' ' << U.Orte[I].Z << ' ' << D.X << ' ' << D.Y << ' ' << D.Z << ' ' << D.W << '\n'; }
		return 0;
	}
	PRUEFE(Lucian.size() > 50 && Mann.size() == Lucian.size());
	// Jeder passt in jeden Wagen: Auch der groesste Mitfahrer stoesst weder beim Einsteigen noch im Sitzen durch das Dach
	for (const double Mal : {1., 1.10, 1.17}) for (const calloway::glas::FWagenmass& M : calloway::glas::Wagen()) for (const bool bLinks : {false, true})
	{
		if (bLinks && Mal > 1.) continue; // am Steuer sitzt nur Lucian
		auto F = Lucian; for (auto& B : F) B.Ort = B.Ort * Mal; FUmzug U; PRUEFE(U.Baue(F, F)); const FSitz P = AusWagen(M, bLinks); V Alt;
		for (int I = 0; I <= 100; ++I)
		{
			Stehe(U, F); Ruhestand(U, 1.); Einsteigen(U, I * .01, P); PRUEFE(Laengen(U)); const V K = U.Ort(Kopf); if (I) PRUEFE(Lang(K - Alt) < 16. * Mal * Dauer(P)); Alt = K;
			const double Innen = std::abs(P.Griff.X) - std::abs(K.X); if (Innen < 18.) continue; // noch neben dem Wagen
			double Oben1 = -99; for (int J = -6; J <= 6; ++J) Oben1 = std::max(Oben1, (K + Dreh(U.Seit(Kopf), V{0, 3. + 10. * std::sin(J * .15), 6.5 + 11.5 * std::cos(J * .15)} * Mal)).Z);
			if (Oben1 > P.Dach + (P.Himmel - P.Dach) * std::min(1., (Innen - 18.) / 18.) + 2.2) // das Dach steigt von der Fensterkante zur Mitte an
			 { std::cerr << "Kopf durchs Dach: " << M.Name << ", Groesse " << Mal << ", T " << I * .01 << ", " << Oben1 - P.Himmel << " cm\n"; return 1; }
		}
	}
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
	// Hand am Hut: Kein Finger und kein Daumen geht durch den Filz, im Griff liegen sie wirklich an, und sie bewegen sich dabei
	struct FHand { double Tief = 99, Fern = 0, Weg = 0; };
	const auto Pruefhand = [](FUmzug& U, const Sz::FAuftritt& E) { FHand H; const Q Heim = Zurueck(E.Hut.Lage); for (int I = 0; I < 5; ++I) { const EKnochen B = static_cast<EKnochen>(I < 4 ? ZeigeL1 + 3 * I : DaumenL1), B2 = static_cast<EKnochen>(B + 1), B3 = static_cast<EKnochen>(B + 2); const V P1 = U.Ort(B), P2 = U.Ort(B2), P3 = U.Ort(B3), P4 = P3 + U.Spitze(B2, B3) * (Lang(P3 - P2) * .88); double M = 99; for (int K = 0; K <= 6; ++K) for (const V& P : {Misch(P1, P2, K / 6.), Misch(P2, P3, K / 6.), Misch(P3, P4, K / 6.)}) M = std::min(M, hut::Abstand(Dreh(Heim, P - E.Hut.Ort))); H.Tief = std::min(H.Tief, M); if (I != 3) H.Fern = std::max(H.Fern, M); H.Weg += Punkt(Eins(P2 - P1), Eins(P4 - P3)); } return H; };
	for (const auto* F : {&Lucian, &Mann})
	{	// Szene im Stehen: Hut ab und wieder auf. Die Waffe bleibt weg, auch wenn die Regie sie verlangt: Auf der Strasse bedroht er niemanden.
		FUmzug U; PRUEFE(U.Baue(*F, *F)); Sz::FMimik Mimik; Mimik.Baue(U); PRUEFE(Mimik.Da()); const double Takt = 1. / 60; V HutAlt, HandAlt, LinksAlt;
		{
			Sz::FSpiel A; double Eng = 99, Weit1 = -99; for (int I = 0; I < 60 * 14; ++I)
			{
				if (I == 60) PRUEFE(A.Tue("hut_waffe"));
				if (I == 60 * 6) PRUEFE(A.Tue("hut_zeigt"));
				if (I == 60 * 9) { PRUEFE(!A.Ruhig() && A.Barhaupt()); A.Ende(); }
				A.Weiter(Takt, .4 + .4 * std::sin(I * Takt * 9)); Stehe(U, *F); const Sz::FAuftritt E = Sz::Spiele(U, A, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U) && !E.bWaffeDa && A.Sitz <= 0);
				if (I) PRUEFE(Lang(E.Hut.Ort - HutAlt) < 3.2 && Lang(U.Ort(Hand) - HandAlt) < 3.6 && Lang(U.Ort(HandL) - LinksAlt) < 3.6);
				{ const FHand H = Pruefhand(U, E); if (A.Hut > 0) PRUEFE(H.Tief > .25); if (A.Hut > .36) PRUEFE(H.Fern < 1.5); if (A.Hut > .2 && A.Hut < .36) { Eng = std::min(Eng, H.Weg); Weit1 = std::max(Weit1, H.Weg); } }
				HutAlt = E.Hut.Ort; HandAlt = U.Ort(Hand); LinksAlt = U.Ort(HandL); if (I == 30) PRUEFE(Lang(E.Hut.Ort - U.Ort(Kopf)) < 14); if (A.Hut > .4) PRUEFE(Lang(E.Hut.Ort - (U.Ort(MittelL1) + U.Ort(HandL)) * .5) < 24);
			}
			PRUEFE(A.Ruhig() && !A.Barhaupt() && !A.Tue("gibtesnicht")); PRUEFE(Weit1 - Eng > .5); // die Finger schliessen sich sichtbar
		}
		{	// Auf der Bank am Grab: hinsetzen, Hut ab, er bleibt in der Hand auf dem Schoss. Nichts springt, nichts greift durch.
			Sz::FSpiel A; Sz::FAuftritt Alt; V H1{}, H2{};
			for (int I = 0; I < 60 * 22; ++I)
			{
				if (I == 10) PRUEFE(A.Tue("setzen"));
				if (I == 60 * 2) PRUEFE(A.Tue("hut_schoss"));
				if (I == 60 * 14) A.Ende();
				A.Weiter(Takt, .4); Stehe(U, *F); Aufrecht(U, 1.); const Sz::FAuftritt E = Sz::Spiele(U, A, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U));
				if (I) PRUEFE(Lang(E.Hut.Ort - Alt.Hut.Ort) < 3.6 && Lang(U.Ort(Hand) - H1) < 3.8 && Lang(U.Ort(HandL) - H2) < 3.8);
				if (A.GriffL > 0) { const FHand H = Pruefhand(U, E); PRUEFE(H.Tief > -.32); if (A.GriffL >= 1 && A.Ab > 0) PRUEFE(H.Fern < 1.7); }
				if (I == 60 * 12)
				{	// Der Hut liegt mitten auf beiden Beinen, beide Haende halten hinten die Krempe, spiegelbildlich und mit geradem Gelenk
					const V Bein = (Misch(U.Ort(SchenkelL), U.Ort(WadeL), .8) + Misch(U.Ort(Schenkel), U.Ort(Wade), .8)) * .5; PRUEFE(A.Barhaupt() && A.GriffL >= 1 && A.GriffR >= 1 && Lang(E.Hut.Ort - Bein) < 16 && E.Hut.Ort.Z > Bein.Z + 10);
					const V LH = U.Ort(HandL), RH = U.Ort(Hand); PRUEFE(std::abs(LH.X + RH.X) < 6 && std::abs(LH.Y - RH.Y) < 5 && Lang(LH - E.Hut.Ort) < 32 && Lang(RH - E.Hut.Ort) < 32); PRUEFE(Punkt(Eins(LH - U.Ort(UnterarmL)), Eins(U.Ort(MittelL1) - LH)) > .7 && Punkt(Eins(RH - U.Ort(Unterarm)), Eins(U.Ort(Mittel1) - RH)) > .7);
					for (const EKnochen B : {Zeige3, Mittel3, Ring3}) { const double M = hut::Abstand(Dreh(Zurueck(E.Hut.Lage), U.Ort(B) - E.Hut.Ort)); PRUEFE(M > .3 && M < 3.); }
				}
				if (I == 60 * 12) A.bRechteVoll = true; // jetzt klingelt es: Die Rechte laesst los und nimmt das Telefon ans Ohr, die Linke haelt den Hut
				if (I == 60 * 13 + 30) { PRUEFE(A.GriffR <= 0 && A.GriffL >= 1); FUmzug Vor = U; const Telefon T = Greife(U, 1., 1.); PRUEFE(Laengen(U) && Lang(T.Mitte - U.Ort(Kopf)) < 14.5 && Lang(U.Ort(Hand) - T.Mitte) < 18.5 && Lang(U.Ort(HandL) - E.Hut.Ort) < 32); U = Vor; }
				Alt = E; H1 = U.Ort(Hand); H2 = U.Ort(HandL);
			}
			PRUEFE(!A.Barhaupt() && A.Ruhig());
		}
		{	// Gerade Haltung: aus einem runden Ruecken wird ein gerader, die Blickrichtung bleibt, die Arme haengen weiter
			Stehe(U, *F); const double Krumm = .30; U.Drehe(Bauch, Um({-1, 0, 0}, Krumm)); U.Drehe(Hals, Um({-1, 0, 0}, .25) * Um({0, 0, 1}, .5)); const V Arm1 = Eins(U.Ort(Unterarm) - U.Ort(Oberarm)), Blick0 = Dreh(U.Seit(Kopf), {0, 1, 0}); const auto Vorbeuge = [&U]() { const V A = Eins(U.Ort(Kopf) - U.Ort(Bauch)); return std::atan2(A.Y, A.Z) * 57.2958; }; const double Vor1 = Vorbeuge();
			Aufrecht(U, 1.); const V Blick1 = Dreh(U.Seit(Kopf), {0, 1, 0}); PRUEFE(Laengen(U) && Vorbeuge() < Vor1 - 12 && Vorbeuge() > -9 && std::abs(Dreh(U.Seit(Kopf), {0, 0, 1}).Z - 1) < .01 && Punkt(Eins(U.Ort(Unterarm) - U.Ort(Oberarm)), Arm1) > .995);
			PRUEFE(std::abs(std::atan2(Blick0.X, Blick0.Y) - std::atan2(Blick1.X, Blick1.Y)) < .06);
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
				if (A.GriffL > 0) { const FHand H = Pruefhand(U, E); PRUEFE(H.Tief > -.2); /* die Haut gibt in einzelnen Bildern bis 2 mm nach */ if (A.GriffL >= 1 && A.Ab > 0 && A.Ab < 1) PRUEFE(H.Fern < 1.7); }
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
			{	// Im Sitzen reden: Kopf und Haende leben, nichts springt, und danach liegt wieder alles still
				Sz::FSpiel C; C.Platz(); V H1{}, H2{}, K1{}; double Hoch1 = -1e9, Hoch2 = -1e9, Tief1 = 1e9, Weit = 0;
				for (int I = 0; I < 60 * 30; ++I)
				{
					const double T = I * Takt; C.Weiter(Takt, T < 24 && std::fmod(T, 5.) < 4.1 ? .45 + .45 * std::sin(T * 9) : 0.); Stehe(U, *F); Sz::Spiele(U, C, Sz::FHutsitz(), T, .3); PRUEFE(Laengen(U));
					const V N1 = U.Ort(Hand), N2 = U.Ort(HandL), N3 = U.Ort(Kopf); if (I) PRUEFE(Lang(N1 - H1) < 1.6 && Lang(N2 - H2) < 1.6 && Lang(N3 - K1) < .8); if (I > 60 * 28) Weit = std::max(Weit, Lang(N1 - H1)); H1 = N1; H2 = N2; K1 = N3;
					Hoch1 = std::max(Hoch1, N1.Z); Tief1 = std::min(Tief1, N1.Z); Hoch2 = std::max(Hoch2, N2.Z);
				}
				PRUEFE(Hoch1 - Tief1 > 10 && Hoch2 - Tief1 > 10 && Weit < .1);
			}
			PRUEFE(bLag && bGezeigt && A.Ruhig()); Sz::FSpiel B; B.Platz(); B.Weiter(Takt, 0); PRUEFE(B.Sitz >= 1 && !B.Ruhig());
		}
		for (const Sz::FTafel& Tafel : {Sz::FTafel{44, 37.5, 76}})
		{	// Den Hut verschenken: Elias nimmt ihn ab und schiebt ihn hinueber, Lucian nimmt ihn, schaut ihn an und setzt ihn auf. Bei der Uebergabe liegt er fuer beide am selben Fleck.
			Sz::FSpiel A, B; A.Tafel = B.Tafel = Tafel; A.Platz(); B.Platz(); PRUEFE(A.Tue("hut_gibt")); Sz::FAuftritt Alt; V H1{}, H2{};
			const auto Schritt = [&](Sz::FSpiel& X, int I, bool bErst) -> int
			{
				X.Weiter(Takt, .3); Stehe(U, *F); const Sz::FAuftritt E = Sz::Spiele(U, X, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U)); if (!bErst) PRUEFE(Lang(E.Hut.Ort - Alt.Hut.Ort) < 3.4 && Lang(U.Ort(Hand) - H1) < 3.8 && Lang(U.Ort(HandL) - H2) < 3.8);
				if (X.GriffL > 0) { const FHand H = Pruefhand(U, E); PRUEFE(H.Tief > -.32); if (X.GriffL >= 1 && X.Ab > 0) PRUEFE(H.Fern < (X.Wend > 0 && X.Wend < 1 ? 5. : 1.8)); } // beim Drehen gleitet die Krempe locker durch die Finger
				if (X.Ab >= 1 && std::hypot(E.Hut.Ort.X, E.Hut.Ort.Y - Tafel.Mitte) < Tafel.Radius) PRUEFE(E.Hut.Ort.Z > Tafel.Hoch + 1.5);
				if (!X.bNimmt && X.Ab <= 0) PRUEFE(Lang(E.Hut.Ort - U.Ort(Kopf)) < 16);
				Alt = E; H1 = U.Ort(Hand); H2 = U.Ort(HandL); return 0;
			};
			{	// Aus der Schachtel: Beide Haende heben den Deckel, dann nimmt er den Hut heraus und setzt ihn auf
				Sz::FSpiel S1; S1.Tafel = Tafel; S1.Platz(); S1.Weiter(2., 0); PRUEFE(S1.Tue("deckel_ab")); double Nah = 99, Fern1 = 0, Hoch0 = 0, Hoch1 = 0;
				for (int I = 0; I < 60 * 3; ++I)
				{
					S1.Weiter(Takt, 0); Stehe(U, *F); Sz::Spiele(U, S1, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U)); if (I) PRUEFE(Lang(U.Ort(Hand) - H1) < 3.8 && Lang(U.Ort(HandL) - H2) < 3.8);
					H1 = U.Ort(Hand); H2 = U.Ort(HandL); if (I == 62) Hoch0 = H1.Z;
					if (I >= 62) for (const EKnochen K : {Hand, HandL, Mittel1, MittelL1, Mittel3, MittelL3}) { const V P = U.Ort(K); const double Weg = std::hypot(P.X, P.Y - Tafel.Mitte) - Sz::schachtel::Radius; Nah = std::min(Nah, Weg); if (K == Mittel1 || K == MittelL1) Fern1 = std::max(Fern1, Weg); }
					Hoch1 = H1.Z;
				}
				std::cout << "Deckel: Hand " << Nah << " bis " << Fern1 << " cm davon, Hub " << Hoch1 - Hoch0 << '\n'; PRUEFE(Nah > .6 && Fern1 < 6. && std::abs(Hoch1 - Hoch0 - Sz::schachtel::Hub) < 2.6);
				Sz::FSpiel N; N.Tafel = Tafel; PRUEFE(N.Tue("hut_schachtel")); if (Schritt(N, 0, true)) return 1; PRUEFE(std::abs(Alt.Hut.Ort.Z - Tafel.Hoch - Sz::schachtel::Krempe) < .1);
				for (int I = 1; I < 60 * 9; ++I) if (Schritt(N, I, false)) return 1;
				PRUEFE(N.Heb >= 1 && N.Wend >= 1 && N.GriffR >= 1 && N.Tue("hut_auf")); for (int I = 60 * 9; I < 60 * 15; ++I) if (Schritt(N, I, false)) return 1;
				PRUEFE(!N.Barhaupt() && !N.bNimmt);
			}
			for (int I = 0; I < 60 * 9; ++I) if (Schritt(A, I, I == 0)) return 1;
			PRUEFE(A.Fern >= 1 && A.GriffL <= 0 && A.Barhaupt()); const Sz::FHutlage Da = Alt.Hut; const V Drueben{-Da.Ort.X, 2 * Tafel.Mitte - Da.Ort.Y, Da.Ort.Z}; const Q Lage1 = Um({0, 0, 1}, 3.14159265358979) * Da.Lage;
			PRUEFE(B.Tue("hut_nimmt")); if (Schritt(B, 0, true)) return 1; PRUEFE(Lang(Alt.Hut.Ort - Drueben) < .1 && std::abs(Lage1.X * Alt.Hut.Lage.X + Lage1.Y * Alt.Hut.Lage.Y + Lage1.Z * Alt.Hut.Lage.Z + Lage1.W * Alt.Hut.Lage.W) > .999);
			for (int I = 1; I < 60 * 9; ++I) if (Schritt(B, I, false)) return 1;
			PRUEFE(B.Heb >= 1 && B.Wend >= 1 && B.GriffR >= 1 && Alt.Hut.Ort.Z > Tafel.Hoch + 14 && Lang(Alt.Hut.Ort - U.Ort(Kopf)) < 55); PRUEFE(B.Tue("hut_auf"));
			for (int I = 60 * 9; I < 60 * 15; ++I) if (Schritt(B, I, false)) return 1;
			PRUEFE(!B.Barhaupt() && !B.bNimmt && B.GriffL <= 0 && B.GriffR <= 0);
		}
		{	// Einen Wagen schieben: Beide Haende liegen fest auf der Heckkante, die Fuesse arbeiten darunter. Danach laesst er los und steht gerade.
			Sz::FSpiel A; V H1{}, H2{}, Fest{}, FestL{}; for (int I = 0; I < 60 * 9; ++I)
			{
				if (I == 20) PRUEFE(A.Tue("schieben"));
				if (I == 60 * 6) PRUEFE(A.Tue("loslassen"));
				A.Stand = I < 60 * 2 ? 1 : I < 60 * 2 + 20 ? 1 - (I - 120) / 20. : I < 60 * 5 ? 0 : I < 60 * 5 + 20 ? (I - 300) / 20. : 1;
				A.Weiter(Takt, 0); const double Geht = 1 - A.Stand; Warte(Puppe(*F, .2), .2, Geht, I * Takt * 1.2, O, D); FUmzug W; PRUEFE(W.Baue(Puppe(*F, .2), *F)); W.Rechne(OV, DV); Sz::Spiele(W, A, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(W));
				if (I > 1) PRUEFE(Lang(W.Ort(Hand) - H1) < 5 && Lang(W.Ort(HandL) - H2) < 5);
				H1 = W.Ort(Hand); H2 = W.Ort(HandL);
				if (A.Schub >= 1) { if (Lang(Fest) == 0) { Fest = H1; FestL = H2; } PRUEFE(Lang(H1 - Fest) < 2.5 && Lang(H2 - FestL) < 2.5 && std::abs(H1.Y - kSchubWeit) < 3 && std::abs(H1.Z - kSchubHoch) < 3); const V Rumpf1 = W.Ort(Kopf) - W.Ort(Bauch); PRUEFE(Rumpf1.Y > .3 * Rumpf1.Z); }
			}
			PRUEFE(Lang(Fest) > 1 && A.Ruhig());
		}
		{	// Einnicken und aufwachen: Die Lider fallen zu, der Kopf sinkt, nichts springt
			Sz::FSpiel A; A.Platz(); V K1{}; double Wach = 0; for (int I = 0; I < 60 * 20; ++I)
			{
				if (I == 60) { Wach = K1.Z; PRUEFE(A.Tue("muede")); } if (I == 60 * 5) PRUEFE(A.Lider() > .1 && A.Lider() < .95 && A.Tue("schlaeft")); if (I == 60 * 12) { PRUEFE(A.Lider() > .95 && K1.Z < Wach - 1); A.Tue("wacht"); }
				A.Weiter(Takt, 0); Stehe(U, *F); Sz::Spiele(U, A, Sz::FHutsitz(), I * Takt, .3); PRUEFE(Laengen(U)); if (I) PRUEFE(Lang(U.Ort(Kopf) - K1) < 1.2); K1 = U.Ort(Kopf);
			}
			PRUEFE(A.Lider() <= 0);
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
			PRUEFE(Steckt(L, E, H, 3. * L.Mass) < 2.6 && Steckt(L, H, K, 1.5) < 2.4 + (bR ? 0 : Hutluft)); /* 2,6 cm: Stoff und Haut geben nach, Lucians Arme sind einen Hauch laenger */ PRUEFE(Grad(H - E, K - H) < 72); PRUEFE(Grad(E - S, H - E) < 151);
			const V Un = Eins(H - E), Zurueck1 = S - E; if (Lang(Zurueck1 - Un * Punkt(Zurueck1, Un)) > .45 * Lang(Zurueck1)) PRUEFE(Grad(Quer(U.Ort(A.Knochen(Zeige1)) - U.Ort(A.Knochen(Klein1)), Un), Quer(Zurueck1, Un)) < 118);
			if (G && !bR) PRUEFE(Naehe(G->Ort, G->Ort + G->Vorn * 15., E, H) > 4.4 && Naehe(G->Ort, G->Ort + G->Vorn * 15., S, E) > 4.4);
		}
		PRUEFE(Naehe(U.Ort(Unterarm), U.Ort(Hand), U.Ort(UnterarmL), U.Ort(HandL)) > 2.4);
		return 0;
	};
	for (const auto* F : {&Lucian, &Mann, &Mara})
	{
		FUmzug U; PRUEFE(U.Baue(*F, *F)); if (F == &Mara) U.Busen = Brustmass("Frau4"); const double Takt = 1. / 60;
		{	// Hand aufs Herz: Kein Finger steckt in der Brust, auch bei Damen nicht
			Sz::FSpiel A; A.Tue("herz"); for (int I = 0; I < 150; ++I) { A.Weiter(Takt, .3); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); const Leib L = Miss(U); for (const EKnochen K : {Hand, Zeige2, Mittel2, Ring2, Klein2}) if (L.Tiefe(U.Ort(K)) < .2) { std::cerr << "Hand in der Brust, Knochen " << K << " Tiefe " << L.Tiefe(U.Ort(K)) << " bei " << I * Takt << '\n'; return 1; } }
		}
		// Die Handflaeche ist kein Brett: Bei freien Gesten arbeitet das Gelenk sichtbar mit, ohne Ruck und in den Grenzen eines Menschen. Greift die Hand, bleibt sie ruhig.
		for (int G = 0; G < Sz::GesteAnzahl; ++G) for (const double Bild : {1. / 30, 1. / 60, 1. / 120})
		{
			Sz::FSpiel A; FHandleben L; double Klein = 9, Viel = -9, Ruck = 0; V Vorher; const int N = static_cast<int>(7 / Bild);
			for (int I = 0; I < N; ++I)
			{
				const double T = I * Bild; if (I == static_cast<int>(.5 / Bild)) A.Tue(Sz::GestenNamen[G]); if (I == static_cast<int>(5 / Bild)) A.Ende(); A.Weiter(Bild, .4 + .4 * std::sin(T * 9)); Stehe(U, *F); Sz::Spiele(U, A, {}, T, .3); Lebe(U, L, Bild, T, .3, A.Handfrei(true), A.Handfrei(false)); if (Mensch(U, nullptr)) return 1; PRUEFE(Laengen(U));
				const V H1 = Eins(U.Ort(Mittel1) - U.Ort(Hand)), U1 = Eins(U.Ort(Hand) - U.Ort(Unterarm)), D1 = Quer(U.Ort(Zeige1) - U.Ort(Klein1), H1); const double W = std::asin(std::clamp(Punkt(U1, Arm{true}.Flaeche(H1, D1)), -1., 1.)); Klein = std::min(Klein, W); Viel = std::max(Viel, W); if (I) Ruck = std::max(Ruck, Lang(H1 - Vorher) / Bild); Vorher = H1;
			}
			PRUEFE(Ruck < 16); if (G == Sz::OffeneHand || G == Sz::BeideHaende || G == Sz::Zeigen) PRUEFE(Viel - Klein > .35);
		}
		for (int G = 0; G < Sz::GesteAnzahl; ++G) { Sz::FSpiel A; A.Tue(Sz::GestenNamen[G]); for (int I = 0; I < 300; ++I) { if (I == 200) A.Ende(); A.Weiter(Takt, .4 + .4 * std::sin(I * .15)); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr)) return 1; } }
		if (F == &Mara) continue; // hier geht es um Haende und Brust, Beine und Waffen pruefen die beiden anderen
		// Entspannter Stand und Treffer: Fuesse bleiben am Boden, nichts springt, die Beine stehen enger als vorher
		V Alt; for (int I = 0; I <= 60; ++I)
		{
			Stehe(U, *F); const double Breit = std::abs(U.Ort(Fuss).X - U.Ort(FussL).X), Hoch = U.Ort(FussL).Z; Ruhestand(U, 1.); PRUEFE(Laengen(U) && std::abs(U.Ort(FussL).Z - Hoch) < .6 && std::abs(U.Ort(Fuss).X - U.Ort(FussL).X) < std::max(16., Breit * .7)); if (Mensch(U, nullptr)) return 1;
			Getroffen(U, I * Takt, 1., 1., 1.); PRUEFE(Laengen(U) && std::abs(U.Ort(FussL).Z - Hoch) < 1.5); if (I) PRUEFE(Lang(U.Ort(Kopf) - Alt) < 5); Alt = U.Ort(Kopf); if (Mensch(U, nullptr)) return 1;
		}
		{	// Beine: aus einer breiten Puppe mit Zehen nach aussen wird ein gerader Stand. Auch im Uebergang, im Laufen, im Anschlag, beim Boxen und beim Treffer wird kein Bein krumm.
			const auto P = Puppe(*F, .2); FUmzug W; PRUEFE(W.Baue(P, *F)); V KnieAlt; const auto Stand1 = [&] { Warte(P, .2, 0, 0, O, D); W.Rechne(OV, DV); };
			for (int I = 0; I <= 40; ++I) { Stand1(); Ruhestand(W, I / 40.); PRUEFE(Laengen(W)); if (Beine(W, 3, 25, 30)) return 1; if (I) PRUEFE(Lang(W.Ort(Wade) - KnieAlt) < .8); KnieAlt = W.Ort(Wade); }
			if (Beine(W, 5, 16, 14)) return 1;
			{ const V H = W.Ort(SchenkelL), K = W.Ort(WadeL), T = W.Ort(FussL); PRUEFE(57.3 * std::acos(Punkt(Eins(K - H), Eins(T - K))) < 9); PRUEFE(std::abs(T.Z - (*F)[static_cast<size_t>(W.Knochen(FussL))].Ort.Z) < 1.); }
			for (const double Gang : {.6, 1., 1.3}) for (int I = 0; I < 60; ++I) { Warte(P, .2, Gang, I * .11, O, D); W.Rechne(OV, DV); if (Beine(W, -181, 181, 125, 9.)) return 1; }
			for (int I = 0; I <= 40; ++I)
			{
				const double M = I / 40.; for (int Form = 0; Form < 6; ++Form) { Stand1(); Ruhestand(W, 1.); Ziele(W, M, {0, 1, 0}, Form, 1.); if (Beine(W, -4, 40, 45)) return 1; }
				for (const bool bR : {true, false}) { Stand1(); Ruhestand(W, 1.); Schlage(W, 1., M, bR, 1.); if (Beine(W, -4, 40, 62)) return 1; }
				Stand1(); Ruhestand(W, 1.); Getroffen(W, M * .9, 1., 1., 1.); if (Beine(W, 3, 18, 40)) return 1;
				Stand1(); Ruhestand(W, 1.); Sz::Setze(W, M); PRUEFE(Laengen(W)); if (Beine(W, 3, 25, 115)) return 1;
				if (M >= 1) for (const bool bR : {true, false})
				{	// Sitzen wie ein Mensch: Oberschenkel fast waagerecht, Fuesse weit genug vorn, nie die Knie vor der Brust
					const V H1 = W.Ort(bR ? Schenkel : SchenkelL), K1 = W.Ort(bR ? Wade : WadeL), F1 = W.Ort(bR ? Fuss : FussL);
					if (K1.Z > H1.Z + 6 || K1.Z < H1.Z - 16 || F1.Y - H1.Y < 24 || F1.Y - H1.Y > 52) { std::cerr << "sitzt falsch: Knie " << K1.Z - H1.Z << " cm ueber der Huefte, Fuss " << F1.Y - H1.Y << " cm davor\n"; return 1; }
				}
			}
		}
		// Nachladen: jede Waffe, im Stehen und im Laufen. Nichts springt, die linke Hand war wirklich an der Huefte, das neue Magazin sitzt am Ende in der Waffe, die Finger bewegen sich.
		for (int Form = 0; Form < 6; ++Form) for (const bool bGeht : {false, true})
		{
			V LinksAlt, RechtsAlt, OrtAlt; double Hueft = 99, Zu = -9, Auf1 = 9, Passt = 99; bool bNeu = false, bAlt = false; constexpr int Bilder = 90; for (int I = 0; I <= Bilder; ++I)
			{
				const double T = I / double(Bilder); if (bGeht) { Bewege(*F, I * .05, O, D); U.Rechne(OV, DV); } else { Stehe(U, *F); Ruhestand(U, 1.); }
				const FLaden X = Lade(U, 1., {0, 1, 0}, Form, T, bGeht ? 0. : 1.); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) { std::cerr << "beim Nachladen, Form " << Form << ", T " << T << '\n'; return 1; } if (!bGeht && Beine(U, -4, 40, 45)) return 1;
				if (I && !(Lang(U.Ort(HandL) - LinksAlt) < 10 && Lang(U.Ort(Hand) - RechtsAlt) < 5 && Lang(X.W.Ort - OrtAlt) < 5.5)) { std::cerr << "Sprung beim Nachladen, Form " << Form << ", T " << T << ": " << Lang(U.Ort(HandL) - LinksAlt) << ' ' << Lang(U.Ort(Hand) - RechtsAlt) << ' ' << Lang(X.W.Ort - OrtAlt) << '\n'; return 1; }
				LinksAlt = U.Ort(HandL); RechtsAlt = U.Ort(Hand); OrtAlt = X.W.Ort; Hueft = std::min(Hueft, Lang(U.Ort(HandL) - U.Ort(SchenkelL))); const double Z = Punkt(Eins(U.Ort(MittelL2) - U.Ort(MittelL1)), Eins(U.Ort(MittelL3) - U.Ort(MittelL2))); Zu = std::max(Zu, Z); Auf1 = std::min(Auf1, Z);
				bNeu |= X.bNeu; bAlt |= X.bAlt; if (X.bNeu) { PRUEFE(Lang(X.Neu.Ort - U.Ort(HandL)) < 26); if (T > .68 && T < .70) Passt = Lang(X.Neu.Ort - U.Ort(HandL)); }
				if (X.bAlt) PRUEFE(X.Alt.Ort.Z > 1.);
			}
			if (!(bNeu && Passt < 24 && Hueft < 24 && Zu - Auf1 > .25 && bAlt == (Form == 0 || Form == 4 || Form == 5))) { std::cerr << "Nachladen Form " << Form << ": Huefte " << Hueft << " cm, Finger " << Zu - Auf1 << ", Magazin " << Passt << '\n'; return 1; }
		}
		// Vor einer Mauer: Im Stehen und in jedem Bild des Gehens bleibt der Schuh davor, das Bein so lang wie es ist, und das Knie knickt nach vorn
		for (const double Dreh1 : {0., .5, -.5}) for (int I = -1; I <= 60; ++I)
		{
			if (I < 0) { Stehe(U, *F); Ruhestand(U, 1.); } else { Bewege(*F, I * .02, O, D); U.Rechne(OV, DV); }
			const V Weg{std::sin(Dreh1), -std::cos(Dreh1), 0}, Punkt1 = Weg * -38.; VorWand(U, Punkt1, Weg, 48.);
			const auto Tief = [&](EKnochen K) { return Punkt(Punkt1 - U.Ort(K), Weg); }; const double Am = std::max({Tief(Zehen), Tief(ZehenL), Tief(Fuss), Tief(FussL)});
			if (!Laengen(U) || Am > -3.) { std::cerr << "Bein in der Mauer, Bild " << I << ", Winkel " << Dreh1 << ", " << Am << " cm\n"; return 1; }
			for (const bool bR : {true, false}) { const V H = U.Ort(bR ? Schenkel : SchenkelL), K = U.Ort(bR ? Wade : WadeL), Fu = U.Ort(bR ? Fuss : FussL); if (K.Y < (H.Y + Fu.Y) * .5 - 3.) { std::cerr << "Knie falsch herum vor der Mauer, Bild " << I << '\n'; return 1; } }
		}
		// Von Hand zu Hand (nur im Stehen, im Sitzen wird nichts uebergeben): Beide kommen an, niemand reisst, der Arm bleibt ein Arm. Dazu der Griff in den Mantel und das Notizbuch.
		for (const bool bSitzt : {false}) for (const double Halb : bSitzt ? std::vector<double>{58., 66.} : std::vector<double>{54., 58., 64.}) for (const bool bGeber : {true, false}) for (const double Weit : bSitzt ? std::vector<double>{11.} : std::vector<double>{-11., 11., 20.})
		{
			V Vor; const FTreff X{{0, Halb, bSitzt ? 94. : Weit < 0 ? 124. : 112.}, {0, bGeber ? 1. : -1., 0}, bGeber, Weit < 0, std::abs(Weit)}; Sz::FSpiel A; if (bSitzt) A.Platz();
			for (int I = 0; I <= 170; ++I)
			{
				const double T = I * Takt; Stehe(U, *F); Ruhestand(U, 1.); if (bSitzt) { A.Weiter(Takt, 0.); Sz::Spiele(U, A, {}, T, .3); }
				const bool bHat = bGeber == (T < kWechsel); if (Weit < 0) { if (bHat) Beschirmt(U, 1., T); } else if (bHat) Halte(U, 1., 0., false);
				Uebergib(U, X, T); const auto Sag = [&] { std::cerr << "Uebergabe " << (bGeber ? "gibt" : "nimmt") << ", Weite " << Weit << ", Abstand " << Halb << (bSitzt ? ", sitzt" : "") << ", Zeit " << T << '\n'; return 1; };
				if (!Laengen(U) || Mensch(U, nullptr) || Streckung(U, true) > .985) return Sag();
				const V H = U.Ort(Hand); if (I > 0 && Lang(H - Vor) > 6.5) { std::cerr << "Ruck " << Lang(H - Vor) << '\n'; return Sag(); } Vor = H;
				if (T > 1.25 && T < 1.55) { V F1, N1; const V M1 = Handmitte(U, {true}, F1, N1), P = M1 + F1 * (Weit < 0 ? 0. : 4.), Z = Weit < 0 ? X.Ort + V{0, 0, 1} * (bGeber ? 0. : 11.) : X.Ort + V{0, 1, 0} * (-.5 * Weit); if (Lang(P - Z) > 4.) { std::cerr << "Hand daneben " << Lang(P - Z) << '\n'; return Sag(); } }
			}
		}
		for (const bool bSitzt : {false, true}) for (const bool bBuch : {false, true})
		{
			V Vor, Vor1; Sz::FSpiel A; if (bSitzt) A.Platz();
			for (int I = 0; I <= 125; ++I)
			{
				const double T = I * Takt; Stehe(U, *F); Ruhestand(U, 1.); if (bSitzt) { A.Weiter(Takt, 0.); Sz::Spiele(U, A, {}, 0., .3); } FLast L;
				if (bBuch) L = Notizbuch(U, std::min(T, kBuchZeit), 0., false, bSitzt ? 7. : 0.).Lage; else { Halte(U, Glatt((T - .5) / .4), 0., false); Mantel(U, T); L = InHand(U); }
				if (!Laengen(U) || Mensch(U, nullptr) || Streckung(U, true) > .985) { std::cerr << (bBuch ? "Notizbuch" : "Mantel") << (bSitzt ? ", sitzt" : "") << ", Zeit " << T << '\n'; return 1; }
				if (I > 0 && (Lang(U.Ort(Hand) - Vor) > 6.5 || (T > kMantelSicht && Lang(L.Ort - Vor1) > 7.5))) { std::cerr << "Ruck am Mantel " << bBuch << bSitzt << ' ' << T << ": " << Lang(U.Ort(Hand) - Vor) << ' ' << Lang(L.Ort - Vor1) << '\n'; return 1; } Vor = U.Ort(Hand); Vor1 = L.Ort;
			}
		}
		// Springen, fallen, landen: Beine und Arme bleiben menschlich, beim Aufsetzen bleiben die Fuesse am Boden
		for (int I = 0; I <= 60; ++I)
		{
			for (const double Lauf : {0., .5, 1.}) for (const bool bL : {true, false})
			{
				Bewege(*F, I * .1, O, D); U.Rechne(OV, DV); InDerLuft(U, std::min(1., I / 12.), 1. - I / 30., I * Takt, Lauf, bL); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) { std::cerr << "Sprung " << I << ", Lauf " << Lauf << '\n'; return 1; } if (I >= 12 && Beine(U, 3, 40, 95)) { std::cerr << "Sprung " << I << ", Lauf " << Lauf << '\n'; return 1; }
				PRUEFE(Streckung(U, true) < .975 && Streckung(U, false) < .975);
			}
			Stehe(U, *F); Ruhestand(U, 1.); { const V L1 = U.Ort(FussL), R1 = U.Ort(Fuss); Absprung(U, I / 60.); PRUEFE(Laengen(U) && Lang(U.Ort(FussL) - L1) < .5 && Lang(U.Ort(Fuss) - R1) < .5 && Streckung(U, true) < .975); if (Mensch(U, nullptr) || Beine(U, 3, 18, 90)) { std::cerr << "Absprung " << I << '\n'; return 1; } }
			for (int K = 0; K < 5; ++K) for (const double Menge : {.3, .7, 1.}) for (const bool bGeht : {false, true})
			{	// Tragen, hinhalten, schreiben
				if (bGeht) { Bewege(*F, I * .1, O, D); U.Rechne(OV, DV); } else Stehe(U, *F); if (!bGeht) Ruhestand(U, 1.); if (bGeht && K == 4) continue; FLast X;
				if (K == 0) X = Trage(U, Menge); else if (K == 4) X = Notiere(U, Menge, I * .21); else X = Halte(U, Menge, K == 3 ? I / 60. : 0., K == 1);
				PRUEFE(Laengen(U) && Streckung(U, true) < .985 && Streckung(U, false) < .985 && std::abs(Lang(X.Vorn) - 1) < 1e-6 && std::abs(Lang(X.Oben) - 1) < 1e-6 && std::abs(Punkt(X.Vorn, X.Oben)) < 1e-6);
				if (Mensch(U, nullptr)) { std::cerr << "Tragen " << K << ", Menge " << Menge << ", Bild " << I << (bGeht ? ", geht" : "") << '\n'; return 1; }
				if (K == 0 && Menge == 1.) { const double B = std::abs(U.Ort(Mittel1).X - U.Ort(MittelL1).X); if (B < 40. || B > 58.) { std::cerr << "Haende nicht an der Kiste: " << B << '\n'; return 1; } }
			}
			// Tuer aufdruecken: Die Hand kommt an, der Arm wird nicht laenger
			for (const bool bR : {true, false}) for (const double Seit : {-6., 8., 24.}) for (const double Weit : {30., 42., 55., 75.})
			{
				Stehe(U, *F); Ruhestand(U, 1.); const double W = (bR ? 1 : -1) * (I - 30) * .012; const V P{(bR ? -1 : 1) * Seit, Weit, 112}, Rein{std::sin(W), std::cos(W), 0}; Druecke(U, bR, P, Rein, 1.); PRUEFE(Laengen(U) && Streckung(U, bR) < .975);
				if (Mensch(U, nullptr)) { std::cerr << "Tuer: Seite " << Seit << ", weit " << Weit << ", Winkel " << W << '\n'; return 1; } if (Weit < 50.) { const V Teller1 = (U.Ort(bR ? Mittel1 : MittelL1) + U.Ort(bR ? Hand : HandL)) * .5; if (Lang(Teller1 - P) > 9.) { std::cerr << "Hand nicht an der Tuer: " << Lang(Teller1 - P) << " cm, Seite " << Seit << ", weit " << Weit << '\n'; return 1; } }
			}
			Stehe(U, *F); Ruhestand(U, 1.); const V L0 = U.Ort(FussL), R0 = U.Ort(Fuss); Landung(U, I * .01, 1.); PRUEFE(Laengen(U) && Lang(U.Ort(FussL) - L0) < .5 && Lang(U.Ort(Fuss) - R0) < .5); if (Mensch(U, nullptr) || Beine(U, 3, 18, 90)) return 1;
		}
		// Ducken und Deckung: im Stehen bleibt der Boden unter den Fuessen, beim Schleichen laufen die Beine mit, beim Zielen aus der Hocke auch
		for (int I = 0; I <= 60; ++I)
		{
			const double M = std::min(1., I / 30.), Tief = I / 60.; Stehe(U, *F); Ruhestand(U, 1.); const double Boden = std::min(U.Ort(FussL).Z, U.Ort(Fuss).Z), Kopf0 = U.Ort(Kopf).Z; Geduckt(U, M, Tief, 1.); PRUEFE(Laengen(U) && U.Ort(FussL).Z > Boden - .5 && U.Ort(Fuss).Z > Boden - .5); if (Mensch(U, nullptr) || Beine(U, 2, 20, 125)) return 1; if (I == 60) PRUEFE(Kopf0 - U.Ort(Kopf).Z > 42);
			Bewege(*F, I * .1, O, D); U.Rechne(OV, DV); Geduckt(U, M, Tief * .5, 0.); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) return 1;
			Stehe(U, *F); Ruhestand(U, 1.); Geduckt(U, 1., Tief, 1.); Ziele(U, M, {0, 1, 0}, I % 6, 0.); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) return 1;
		}
		// Handschellen: kein Sprung, nichts geht durch den Bauch, am Ende liegen beide Handgelenke hinter dem Ruecken
		{ V V1, V2; for (int I = 0; I <= 60; ++I) { Stehe(U, *F); Ruhestand(U, 1.); Gefesselt(U, I / 60.); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) return 1; const V H1 = U.Ort(Hand), H2 = U.Ort(HandL); if (I) PRUEFE(Lang(H1 - V1) < 9 && Lang(H2 - V2) < 9); V1 = H1; V2 = H2; } PRUEFE(V1.Y < U.Ort(Becken).Y - 9 && V2.Y < U.Ort(Becken).Y - 9 && Lang(V1 - V2) < 16); }
		// Schwimmen und die Leiter hinauf: Die Glieder behalten ihre Laenge und bleiben menschlich, beim Kraulen liegt er flach und der Kopf schaut heraus
		for (int I = 0; I <= 120; ++I)
		{
			const double Zug = std::min(1., I / 40.); Stehe(U, *F); Schwimmen(U, 1., Zug, I * .16); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) return 1;
			const V Becken1 = U.Ort(Becken), Kopf1 = U.Ort(Kopf), Fuss1 = U.Ort(Fuss); PRUEFE(Kopf1.Z > Becken1.Z + 8); if (Zug >= 1) PRUEFE(Kopf1.Y > Becken1.Y + 35 && Fuss1.Y < Becken1.Y - 45 && Kopf1.Z - Becken1.Z < 45); else if (I == 0) PRUEFE(Kopf1.Z > Becken1.Z + 45);
			Stehe(U, *F); calloway::griff::Leiter(U, 1., I / 120.); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) return 1; PRUEFE(U.Ort(Hand).Y > U.Ort(Becken).Y + 15 && U.Ort(HandL).Y > U.Ort(Becken).Y + 15);
		}
		// Wagen: einsteigen links und rechts, am Steuer lenken, dabei telefonieren. Die Hand ist am Griff, wenn die Tuer aufgeht, und innen an der Tuer, wenn sie zugeht.
		// Dazu jeder echte Wagen aus WagenData.inl, umgerechnet wie Place in CallowayCar.cpp und SeatOf in CallowayFighter.cpp.
		struct FProbe { FSitz P; double Hoch; const calloway::glas::FWagenmass* M; }; std::vector<FProbe> Proben;
		for (const bool bLinks : {true, false}) for (const double Hoch : {52., 62., 72.}) { FSitz P; P.bLinks = P.bLenkt = bLinks; P.Huefte.Z = Hoch; P.Lenkrad.Z = Hoch + 32; P.Boden = Hoch - 34; if (!bLinks) { P.Griff.X *= -1; P.Angel.X *= -1; } Proben.push_back({P, Hoch, nullptr}); }
		for (const calloway::glas::FWagenmass& M : calloway::glas::Wagen()) for (const bool bLinks : {true, false})
		{
			Proben.push_back({AusWagen(M, bLinks), bLinks ? M.SitzZ : M.BeiZ, &M});
		}
		for (const FProbe& Probe : Proben)
		{
			const FSitz P = Probe.P; const double Hoch = Probe.Hoch; const bool bLinks = P.bLinks; if (Probe.M && F == &Lucian) { Stehe(U, *F); Ruhestand(U, 1.); AmSteuer(U, P, 0.); std::cout << Probe.M->Name << (bLinks ? " links" : " rechts") << ": Kopfgelenk " << U.Ort(Kopf).Z << ", Himmel " << Probe.M->Himmel << ", Knie " << std::max(U.Ort(Wade).Z, U.Ort(WadeL).Z) << ", Lenkrad unten " << P.Lenkrad.Z - P.Kranz * .9 << '\n'; } double Tiefst = -99; const double Grenze = std::getenv("LOCKER") ? 99 : .5; V Alt1[6]; const EKnochen Teile[6] = {Hand, HandL, Kopf, Fuss, FussL, Becken}; double TuerAlt = 0;
			for (int I = 0; I <= 150; ++I)
			{
				const double T = I / 150.; Stehe(U, *F); Ruhestand(U, 1.); Einsteigen(U, T, P); PRUEFE(Laengen(U)); if (Mensch(U, nullptr) || Beine(U, -181, 181, 140, 11., 38.)) { std::cerr << "beim Einsteigen " << (bLinks ? "links" : "rechts") << ", Sitz " << Hoch << ", T " << T << '\n'; return 1; }
				for (int K = 0; K < 6; ++K) { const V X = U.Ort(Teile[K]); if (I && Lang(X - Alt1[K]) > (K == 3 || K == 4 ? 10. : 7.5) * Dauer(P)) { std::cerr << "Sprung beim Einsteigen " << T << ' ' << Namen[Teile[K]] << ' ' << Lang(X - Alt1[K]) << " cm\n"; return 1; } Alt1[K] = X; }
				const double Auf1 = Tuer(T); PRUEFE(std::abs(Auf1 - TuerAlt) < .12); TuerAlt = Auf1; const V Faust = (U.Ort(bLinks ? HandL : Hand) + U.Ort(bLinks ? MittelL2 : Mittel2)) * .5;
				// Finger bleiben innen: Punkt in die geschlossene Tuer zurueckdrehen und mit der Innenseite vergleichen
				if (Probe.M && ((T > .46 && T < .54) || (T > .77 && T < .89))) for (const EKnochen K : {Zeige2, Zeige3, Mittel2, Mittel3, Ring2, Ring3, Klein3, ZeigeL2, ZeigeL3, MittelL2, MittelL3, RingL2, RingL3, KleinL3})
				{
					if ((K >= ZeigeL2 || K == KleinL3) != bLinks) continue;
					const double Sinn = bLinks ? 1. : -1.; const V X = P.Angel + Dreh(Um({0, 0, 1}, -Sinn * P.Auf * Auf1), U.Ort(K) - P.Angel); const double Teil = (X.Y - P.Angel.Y) / (P.Griff.Y - P.Angel.Y); if (Teil < .5 || Teil > 1.05) continue;
					const V W = P.Angel + (P.Griff - P.Angel) * Teil; const double Durch = std::abs(X.X) - (std::abs(W.X) - Innenwand(P, Teil, X.Z - W.Z, 0.)); Tiefst = std::max(Tiefst, Durch); if (Durch > Grenze) { std::cerr << "Finger durch die Tuer: " << Probe.M->Name << (bLinks ? " links" : " rechts") << ", T " << T << ' ' << Namen[K] << ' ' << Durch << " cm\n"; return 1; }
				}
				const double Ab = Lang(Faust - Tuerpunkt(P, Auf1, 1., 0., 0.)), An = Lang(Faust - Tuerpunkt(P, Auf1, .78, Innenwand(P, .78, Innengriff(P), 2.) + 5., Innengriff(P))); if ((T > .11 && T < .222 - .02 * Tiefe(P) && Ab > 13) || (T > .78 && T < .885 && An > 17.)) { std::cerr << "Hand nicht an der Tuer: T " << T << ", aussen " << Ab << " cm, innen " << An << " cm, Sitz " << Hoch << '\n'; return 1; }
			}
			V Ende = U.Ort(HandL); Stehe(U, *F); Ruhestand(U, 1.); AmSteuer(U, P, 0.); PRUEFE(Lang(U.Ort(HandL) - Ende) < 1.);
			for (int I = 0; I <= 40; ++I) for (const double Ohr : {0., 1.})
			{
				const double L = I / 20. - 1.; Stehe(U, *F); Ruhestand(U, 1.); AmSteuer(U, P, L, 0., 0.); if (Mensch(U, nullptr) || Beine(U, 3, 12, 100)) { std::cerr << "am Steuer, Lenk " << L << ", Sitz " << Hoch << '\n'; return 1; }
				if (bLinks) for (const bool bR : {true, false}) { const Arm A{bR}; const V M = (U.Ort(A.Knochen(Mittel2)) + U.Ort(A.Knochen(Mittel1))) * .5; const double Weg1 = std::abs(Lang(M - P.Lenkrad) - P.Kranz); if (Weg1 > 6) { std::cerr << "Hand nicht am Lenkrad: " << Weg1 << " cm bei Lenk " << L << '\n'; return 1; } }
				const double M = std::min(1., I / 20.); Stehe(U, *F); Ruhestand(U, 1.); const Telefon X = AmSteuer(U, P, L, M, Ohr); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) { std::cerr << "am Steuer mit Telefon " << M << ", Ohr " << Ohr << ", Lenk " << L << ", Sitz " << Hoch << '\n'; return 1; } if (M >= 1 && P.Himmel - P.Huefte.Z >= 100.) PRUEFE(Hutluft1(U, X) > .3); /* darunter liegt der Hut auf der Rueckbank, siehe StowHat */ if (M >= 1 && Ohr > 0) PRUEFE(Lang(X.Mitte - U.Ort(Kopf)) < 14.5 && (!bLinks || std::abs(Lang((U.Ort(MittelL2) + U.Ort(MittelL1)) * .5 - P.Lenkrad) - P.Kranz) < 6));
			}
			// Bewusstlos am Steuer: Kopf und Rumpf liegen am Lenkrad und stecken nicht darin, der Kopf ist wirklich gesunken, nichts springt und nichts greift durch
			if (bLinks) for (const double Seite : {-1., 1.})
			{
				V Alt2[4]; const EKnochen Teil2[4] = {Kopf, Hand, HandL, Unterarm}; double Nah = 99, Oben1 = 0, Bogen1 = -99; V Kopf0; double Kopf1 = 0;
				for (int I = 0; I <= 60; ++I)
				{
					Stehe(U, *F); Ruhestand(U, 1.); Schlaff(U, P, I / 60., Seite, 1., I * .05); PRUEFE(Laengen(U)); if (Mensch(U, nullptr) || Beine(U, 3, 12, 100)) { std::cerr << "bewusstlos am Steuer: " << (Probe.M ? Probe.M->Name : "Probe") << ", gesunken " << I / 60. << ", Seite " << Seite << '\n'; return 1; }
					if (I == 0) Kopf0 = U.Ort(Kopf);
					for (int K = 0; K < 4; ++K) { const V X = U.Ort(Teil2[K]); if (I && Lang(X - Alt2[K]) > 3.) { std::cerr << "Sprung beim Zusammensacken: " << Namen[Teil2[K]] << ' ' << Lang(X - Alt2[K]) << " cm\n"; return 1; } Alt2[K] = X; }
					// Kranz rundherum gegen Schaedel und Brust
					const V N = Eins(P.Neig), Q1 = Quer({0, 0, 1}, N), Q2 = Kreuz(N, Q1), Sch = U.Ort(Kopf) + Dreh(U.Seit(Kopf), {0, 2.5, 8.}), Br = U.Ort(Brust) + Dreh(U.Seit(Brust), {0, 1., 9.}); if (I == 0) Kopf1 = Sch.Z + 11.; Oben1 = std::max(Oben1, Sch.Z + 11.); { const V E = U.Ort(UnterarmL); const int W1 = std::clamp(static_cast<int>((E.Z - 60.) / 10.), 0, 6); if (P.Wand[W1] > 0.) Bogen1 = std::max(Bogen1, E.X + 4. - P.Wand[W1]); } for (int K = 0; K < 48; ++K) { const double W = K * .1309; const V X = P.Lenkrad + (Q1 * std::cos(W) + Q2 * std::sin(W)) * P.Kranz; Nah = std::min({Nah, Lang(X - Sch) - 10.5, Lang(X - Br) - 12.5}); }
				}
				if (std::getenv("SCHLAFF")) std::cerr << (Probe.M ? Probe.M->Name : "Probe") << ' ' << Seite << ": Kranz " << Nah << " cm frei, Kopf " << Kopf0.Z - U.Ort(Kopf).Z << " cm tiefer, " << U.Ort(Kopf).Y - Kopf0.Y << " vorn, Scheitel " << P.Himmel - Oben1 << " unter dem Himmel, Ellbogen " << Bogen1 << "\n";
				if (Nah < .3 || (Nah > 6. && P.Himmel - P.Huefte.Z > 88.) || (P.Himmel - P.Huefte.Z > 88. ? U.Ort(Kopf).Y - Kopf0.Y < 22. : Dreh(U.Seit(Kopf), {0, 1, 0}).Z > -.30) || Kopf0.Z - U.Ort(Kopf).Z < 0. || Oben1 > std::max(P.Himmel + 1., Kopf1 + .5) || Bogen1 > 0.) { std::cerr << "bewusstlos: Scheitel " << Oben1 << " bei Himmel " << P.Himmel << ", Ellbogen " << Bogen1 << " cm in der Tuer, Kranz " << Nah << " cm frei, Kopf " << Kopf0.Z - U.Ort(Kopf).Z << " cm tiefer (" << (Probe.M ? Probe.M->Name : "Probe") << ")\n"; if (!std::getenv("SCHLAFF")) return 1; }
			}
			// Kurzschliessen: beide Haende unter dem Lenkrad, nichts springt, nichts greift durch
			if (bLinks) { V Alt3[4]; const EKnochen Teil3[4] = {Kopf, Hand, HandL, Unterarm}; for (int I = 0; I <= 240; ++I)
			{
				Stehe(U, *F); Ruhestand(U, 1.); Kurzschluss(U, P, I / 50., I * .02); PRUEFE(Laengen(U)); if (Mensch(U, nullptr) || Beine(U, 3, 12, 100)) { std::cerr << "kurzschliessen: " << (Probe.M ? Probe.M->Name : "Probe") << ", Bild " << I << '\n'; return 1; }
				for (int K = 0; K < 4; ++K) { const V X = U.Ort(Teil3[K]); if (I && Lang(X - Alt3[K]) > 3.) { std::cerr << "Sprung beim Kurzschliessen: " << Namen[Teil3[K]] << ' ' << Lang(X - Alt3[K]) << " cm\n"; return 1; } Alt3[K] = X; }
				if (I > 60 && (U.Ort(Hand).Z > P.Lenkrad.Z - 8. || U.Ort(HandL).Z > P.Lenkrad.Z - 8.)) { std::cerr << "kurzschliessen: Hand nicht unter dem Lenkrad " << U.Ort(Hand).Z << '\n'; return 1; }
			} }
			// Unterhaltung im Wagen: Kopf geht zum anderen hinueber, die Hand redet mit, nichts greift durch, nichts springt
			V AltH; for (int I = 0; I <= 600; ++I)
			{
				const double T = I / 60., M = std::min(1., T); Stehe(U, *F); Ruhestand(U, 1.); AmSteuer(U, P, 0.); const V Vorher = Dreh(U.Seit(Kopf), {0, 1, 0}); RedeImWagen(U, P, M, M, T); PRUEFE(Laengen(U));
				if (Mensch(U, nullptr) || Beine(U, 3, 12, 100)) { std::cerr << "redet im Wagen: T " << T << (bLinks ? " links" : " rechts") << ", Sitz " << Hoch << '\n'; return 1; }
				const auto Innen = Arm{bLinks}.Knochen(Hand); const double Zu = (Dreh(U.Seit(Kopf), {0, 1, 0}).X - Vorher.X) * (U.Ort(Innen).X - U.Ort(Kopf).X > 0 ? 1. : -1.); if (M >= 1 && Zu < .2) { std::cerr << "schaut im Wagen vom anderen weg: " << Zu << (bLinks ? " links" : " rechts") << '\n'; return 1; }
				const V H1 = U.Ort(Innen); if (I && Lang(H1 - AltH) > 1.2) { std::cerr << "Hand springt beim Reden: " << Lang(H1 - AltH) << " cm\n"; return 1; } AltH = H1;
				if (!bLinks) for (const auto K : {Mittel2, MittelL2}) if (U.Ort(K).Z > U.Ort(calloway::figur::Kopf).Z - 12.) { std::cerr << "Hand zu hoch beim Reden\n"; return 1; }
			}
		}
		// Hut ab und wieder auf: Die ganze Hand arbeitet mit. Das Gelenk beugt und streckt sich deutlich, der Unterarm dreht mit, die Hand geht einen Bogen, nichts springt.
		for (const bool bTisch : {false, true})
		{
			namespace Sz = calloway::szene; Sz::FSpiel A; if (bTisch) A.Platz(); double Min[2] = {999, 999}, Max[2] = {-999, -999}, Alt1[2] = {}, Weg1 = 0, Rolle1 = 999, Rolle2 = -999; V Von1, Alt2, Lage0; bool bKahl = false;
			for (int I = 0; I < 480; ++I)
			{
				if (I % 240 == 0) A.Tue(I ? "hut_auf" : "hut_ab");
				A.Weiter(1 / 60., 0); Stehe(U, *F); const Sz::FAuftritt E1 = Sz::Spiele(U, A, {}, I / 60., .3); const int T = I / 240;
				// Der Schopf erscheint genau dann, wenn der Hut sich hebt: vorher steckt er im Filz, spaeter fehlt der halbe Kopf
				const V Lage1 = Dreh(Zurueck(U.Seit(Kopf)), E1.Hut.Ort - U.Ort(Kopf)); if (I == 0) { Lage0 = Lage1; bKahl = false; }
				if (const double Tief = Sz::Hutimkopf(E1.Hut, U.Ort(Kopf), U.Seit(Kopf)); Tief > .15) { std::cerr << "Hut, " << (bTisch ? "Tisch" : "stehend") << ": steckt bei " << I / 60. << " s " << Tief << " cm tief im Kopf\n"; return 1; }
				if (A.Barhaupt() != bKahl) { bKahl = !bKahl; const double Hub = Lang(Lage1 - Lage0); if (std::getenv("HUTWERTE")) std::cerr << "Schopf " << bKahl << " bei " << I / 60. << " s, Hut " << Hub << " cm gehoben\n"; if (Hub < .8 || Hub > 5.) { std::cerr << "Hut, " << (bTisch ? "Tisch" : "stehend") << ": Schopf wechselt bei " << Hub << " cm\n"; return 1; } }
				const V S1 = U.Ort(OberarmL), E = U.Ort(UnterarmL), H = U.Ort(HandL), Un = Eins(H - E), Fi = Eins(U.Ort(MittelL1) - H), Da = Quer(U.Ort(ZeigeL1) - U.Ort(KleinL1), Fi), N = Kreuz(Da, Fi), Beuge = Quer(S1 - E, Un), Da1 = Quer(Da, Un);
				const double Beug = 57.2958 * std::atan2(-Punkt(Un, N), Punkt(Un, Fi)), Roll = 57.2958 * std::atan2(Punkt(Kreuz(Beuge, Da1), Un), Punkt(Beuge, Da1)); Min[T] = std::min(Min[T], Beug); Max[T] = std::max(Max[T], Beug); Rolle1 = std::min(Rolle1, Roll); Rolle2 = std::max(Rolle2, Roll);
				if (I && (std::abs(Beug - Alt1[0]) > 9 || Lang(H - Alt2) > 6.)) { std::cerr << "Hut, " << (bTisch ? "Tisch" : "stehend") << ": Sprung bei " << I / 60. << " s, Gelenk " << Beug - Alt1[0] << " Grad, Hand " << Lang(H - Alt2) << " cm\n"; return 1; }
				if (I == 0) Von1 = H;
				Weg1 = std::max(Weg1, Lang(H - Von1)); Alt1[0] = Beug; Alt2 = H;
			}
			for (const int T : {0, 1}) if (Max[T] - Min[T] < 35 || Rolle2 - Rolle1 < 35) { std::cerr << "Hut, " << (bTisch ? "Tisch" : "stehend") << ": steifes Gelenk, nur " << Max[T] - Min[T] << " Grad, Unterarm " << Rolle2 - Rolle1 << '\n'; return 1; }
			if (std::getenv("HUTWERTE")) std::cerr << (bTisch ? "Tisch" : "stehend") << ": Gelenk " << Min[0] << " bis " << Max[0] << ", zurueck " << Min[1] << " bis " << Max[1] << ", Unterarm " << Rolle1 << " bis " << Rolle2 << ", Weg " << Weg1 << '\n';
		}
		// Schiessen aus dem Wagen: Die Waffe zeigt ins Ziel, der Arm bleibt im Fenster ueber der Tuer und unter dem Dach, die andere Hand am Lenkrad. Kein Sprung beim Heben und Schwenken.
		for (const bool bLenkt : {true, false}) for (const bool bLinks : {true, false}) for (const double Hoch : {52., 62.}) for (const int Form : {0, 4})
		{
			if (bLenkt && Form == 4) continue;
			FSitz P; P.bLinks = bLinks; P.bLenkt = bLenkt; const double s = bLinks ? 1. : -1., Tief = 62. - Hoch; P.Huefte.Z = Hoch; P.Lenkrad.Z -= Tief; P.Kante -= Tief; P.Dach -= Tief; if (!bLinks) { P.Griff.X *= -1; P.Angel.X *= -1; }
			for (const double Neig : {-.25, 0., .3}) for (int Seite : {1, -1})
			{
				const auto Richt = [&](double W) { return V{std::sin(W) * s * std::cos(Neig), std::cos(W) * std::cos(Neig), std::sin(Neig)}; };
				const auto Pruef = [&](double W, double An, V* Alt1, bool bErst) -> int
				{
					Stehe(U, *F); Ruhestand(U, 1.); const Waffe G = AmSteuerZiele(U, P, .3 * std::sin(W * 3), Richt(W), Seite, An, Form); const auto Wo = [&](const char* Was, double X) { std::cerr << "Schuss aus dem Wagen: " << Was << ' ' << X << ", Winkel " << W * 57.2958 << ", An " << An << ", Hand " << Seite << ", links " << bLinks << ", lenkt " << bLenkt << ", Form " << Form << ", Neigung " << Neig << ", Sitz " << Hoch << '\n'; return 1; };
					PRUEFE(Laengen(U)); if (Mensch(U, bLenkt || Form == 4 ? nullptr : &G)) return Wo("Koerper", 0); const Arm A{Seite < 0}, B{Seite >= 0};
					if (An >= 1 && W < 1.8) { const double Ab = 57.2958 * std::acos(std::clamp(Punkt(G.Vorn, Richt(W)), -1., 1.)); if (Ab > 9) return Wo("zielt daneben, Grad", Ab); }
					const V SH = U.Ort(A.Knochen(Oberarm)), EL = U.Ort(A.Knochen(Unterarm)), HA = U.Ort(A.Knochen(Hand)); const V Von2[4] = {SH, EL, HA, G.Ort}, Bis2[4] = {EL, HA, G.Ort, G.Ort + G.Vorn * 16.};
					for (int T = 0; T < 4; ++T) for (int K = 0; K <= 8; ++K) { const V X = Misch(Von2[T], Bis2[T], K / 8.); if (X.X * s > 51 && (X.Z < P.Kante + 3.5 || X.Z > P.Dach - 4)) return Wo("durch Tuer oder Dach, Hoehe", X.Z); }
					if (!bLenkt && An >= 1) { const double Ab = Lang((U.Ort(B.Knochen(Mittel1)) + U.Ort(B.Knochen(Mittel2))) * .5 - (Form == 4 ? G.Ort + G.Vorn * std::clamp(Punkt(U.Ort(B.Knochen(Mittel1)) - G.Ort, G.Vorn), 15., 29.) - G.Oben * 4.4 : G.Ort - G.Oben * 4.5)); if (Ab > (Form == 4 ? 12 : 9)) return Wo("zweite Hand nicht an der Waffe, cm", Ab); }
					if (bLenkt) { const V M = (U.Ort(B.Knochen(Mittel2)) + U.Ort(B.Knochen(Mittel1))) * .5; const double Weg1 = std::abs(Lang(M - P.Lenkrad) - P.Kranz); if (Weg1 > 6) return Wo("Hand nicht am Lenkrad", Weg1); }
					const V Orte1[3] = {EL, HA, G.Ort + G.Vorn * 12.}; for (int K = 0; K < 3; ++K) { if (!bErst && Lang(Orte1[K] - Alt1[K]) > (K == 2 ? 12. : 10.)) return Wo(K == 0 ? "Sprung Ellbogen" : K == 1 ? "Sprung Hand" : "Sprung Muendung", Lang(Orte1[K] - Alt1[K])); Alt1[K] = Orte1[K]; }
					return 0;
				};
				V Alt1[3]; bool bErst = true; for (int I = -30; I <= 38; ++I) { const double W = I * .05; if (SchussHand(P, Richt(W), Seite) != Seite) { bErst = true; continue; } if (Pruef(W, 1., Alt1, bErst)) return 1; bErst = false; if (I % 6 == 0) { V Alt2[3]; for (int K = 0; K <= 30; ++K) if (Pruef(W, K / 30., Alt2, K == 0)) return 1; } }
			}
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
		{ Sz::FSpiel A; for (int I = 0; I < 60 * 18; ++I) { if (I == 5) A.Tue("setzen"); if (I == 120) A.Tue("hut_schoss"); if (I == 700) A.Ende(); A.Weiter(Takt, .4); Stehe(U, *F); Aufrecht(U, 1.); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr, A.GriffL > .5 && A.Ab < .3 ? 1.6 : 0)) return 1; } } // auf der Bank am Grab
		{	// Verbeugen auf der Buehne
			Sz::FSpiel A; V Kopf1; double Tief = 0; const double Steht = (Stehe(U, *F), U.Ort(Kopf).Z); for (int I = 0; I < 60 * 7; ++I)
			{
				for (const auto& [Wann, Was] : {std::pair{20, "gefaltet"}, std::pair{90, "verbeugt"}, std::pair{270, "aufrecht"}}) if (I == Wann) PRUEFE(A.Tue(Was));
				A.Weiter(Takt, 0); Stehe(U, *F); Aufrecht(U, 1.); Sz::Spiele(U, A, {}, I * Takt, .3); PRUEFE(Laengen(U)); if (Mensch(U, nullptr)) { std::cerr << "Verbeugung, Bild " << I << '\n'; return 1; }
				PRUEFE(I == 0 || Lang(U.Ort(Kopf) - Kopf1) < 3);
				Kopf1 = U.Ort(Kopf); Tief = std::max(Tief, Steht - Kopf1.Z);
			}
			PRUEFE(Tief > 9 && Tief < 40);
		}
		for (const double Seite : {1., -1.})
		{	// Nebeneinander in der Sitzreihe: zieht, droht, schaut hinueber, steckt weg. Nichts springt, die Waffe zeigt auf den Nachbarn und geht durch keinen Arm und kein Bein.
			Sz::FSpiel A; A.Neben = Seite; A.Tafel.Radius = -100; Waffe Vor1; bool bWar = false, bAuf = false; V Hand1; for (int I = 0; I < 60 * 16; ++I)
			{
				for (const auto& [Bild, Wort] : {std::pair{5, "setzen"}, std::pair{60, "schaut_zu"}, std::pair{150, "waffe_droht"}, std::pair{420, "schaut_vor"}, std::pair{540, "schaut_kurz"}, std::pair{660, "waffe_weg"}}) if (I == Bild) PRUEFE(A.Tue(Wort));
				if (I == 840) A.Ende();
				A.Weiter(Takt, .4 + .4 * std::sin(I * .15)); Stehe(U, *F); Aufrecht(U, 1.); const auto E = Sz::Spiele(U, A, {}, I * Takt, .3); PRUEFE(Laengen(U)); if (Mensch(U, E.bWaffeDa ? &E.Pistole : nullptr)) { std::cerr << "Sitzreihe, Bild " << I << '\n'; return 1; }
				if (I) PRUEFE(Lang(U.Ort(Hand) - Hand1) < 3.4);
				if (E.bWaffeDa && bWar) PRUEFE(Lang(E.Pistole.Ort - Vor1.Ort) < 3.8);
				Hand1 = U.Ort(Hand); Vor1 = E.Pistole; bWar = E.bWaffeDa;
				if (A.Droh >= 1) { bAuf = true; const V M = E.Pistole.Ort + E.Pistole.Vorn * 15.; if (E.Pistole.Vorn.X < .82 || M.Z < U.Ort(SchenkelL).Z + 8 || M.X > 22) { std::cerr << "Waffe in der Reihe: " << E.Pistole.Vorn.X << ' ' << M.X << ' ' << M.Z - U.Ort(SchenkelL).Z << '\n'; return 1; } }
			}
			PRUEFE(bAuf == (Seite > 0) && !bWar);
		}
		{ Stehe(U, *F); U.Drehe(Bauch, Um({-1, 0, 0}, .3)); U.Drehe(Hals, Um({-1, 0, 0}, .25)); Aufrecht(U, 1.); if (Mensch(U, nullptr)) return 1; }
		{ Sz::FSpiel A; for (int I = 0; I < 60 * 10; ++I) { if (I == 30) A.Tue("hut_ab"); if (I == 400) A.Ende(); A.Weiter(Takt, .4); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr)) return 1; } }
		{ Sz::FSpiel A; for (int I = 0; I < 60 * 30; ++I) { if (I == 5) A.Tue("setzen"); if (I == 120) A.Tue("hut_waffe"); if (I == 780) A.Tue("hut_zeigt"); if (I == 1080) A.Ende(); A.Weiter(Takt, .4); Stehe(U, *F); const auto E = Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, E.bWaffeDa && A.Griff >= 1 ? &E.Pistole : nullptr, A.GriffL > .5 && A.Ab < .3 ? 1.6 : 0)) return 1; } } // Hutluft: Die Hand liegt oben auf dem Hut, der gerechnete Kopf ist dort hoeher als der echte
		for (int G = 0; G < Sz::GesteAnzahl; ++G) { Sz::FSpiel A; A.Platz(); A.Tue(Sz::GestenNamen[G]); for (int I = 0; I < 160; ++I) { A.Weiter(Takt, .4 + .4 * std::sin(I * .15)); Stehe(U, *F); Sz::Spiele(U, A, {}, I * Takt, .3); if (Mensch(U, nullptr)) return 1;
			if (G == Sz::Kinn && I > 100) for (const auto K : {Hand, Zeige1, Zeige2, Zeige3, Mittel1, Mittel2, Mittel3}) { const V Mund = U.Ort(Kopf) + Dreh(U.Seit(Kopf), {0, 10.5, -3.}); if (Lang(U.Ort(K) - Mund) < 3.8) { std::cerr << "Hand vor dem Mund: " << Lang(U.Ort(K) - Mund) << " cm\n"; return 1; } } } }
		for (int I = 0; I <= 40; ++I)
		{
			const double M = I / 40.; Stehe(U, *F); { const FStock K = Beschirmt(U, M, I * .3); if (Mensch(U, nullptr)) return 1; if (M == 1.) PRUEFE(K.Ort.Y > U.Ort(Brust).Y + 14 && K.Oben.Z > .95 && std::hypot(K.Ort.X + K.Oben.X * 70 - U.Ort(Kopf).X, K.Ort.Y + K.Oben.Y * 70 - U.Ort(Kopf).Y) < 26 && K.Ort.Z + 63 > U.Ort(Kopf).Z + 18); }
			Stehe(U, *F); Andacht(U, M); if (Mensch(U, nullptr)) return 1;
			Stehe(U, *F); Greife(U, M, 0); if (Mensch(U, nullptr)) return 1; Stehe(U, *F); { const Telefon T1 = Greife(U, 1, M); if (Mensch(U, nullptr)) return 1; if (!(Hutluft1(U, T1) > .3)) { std::cerr << "Telefon steckt im Hut: " << Hutluft1(U, T1) << " cm bei " << M << '\n'; return 1; } } Stehe(U, *F); Winke(U, M, M * 3); if (Mensch(U, nullptr)) return 1;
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
			PRUEFE(Sz::Regie(R.Kennung) == nullptr || std::string(Sz::Regie(R.Kennung)->Worte) == R.Worte); PRUEFE(Sz::Regie(R.Kennung)); const auto W = Sz::Worte(R.Worte); PRUEFE(!W.empty() || !*R.Worte); for (const auto& X : W) { Sz::FSpiel T = Leer1; PRUEFE((T.Tue(X.Was) || Anders(X.Was)) && X.Wann >= 0 && X.Wann < 20); }
			if (const char* L = Sz::Lippen(R.Kennung)) { ++Mit; double Max = 0; for (double Zeit = 0; Zeit < 25; Zeit += .04) { const Sz::FMund M = Sz::MundAus(L, Zeit); PRUEFE(M.Offen >= 0 && M.Offen <= 1.01); Max = std::max(Max, M.Offen); } PRUEFE(Max > .3 && Sz::MundAus(L, 1e4).Offen < .01); }
		}
		PRUEFE(Mit > 100 && !Sz::Regie("VO_gibtesnicht") && !Sz::Lippen("VO_gibtesnicht"));
		static const Sz::FLippen Toene[] = {
#include "LippenData.inl"
		};
		PRUEFE(Sz::Tonfaktor("VO_gibtesnicht") == 1.f); for (const Sz::FLippen& L : Toene) PRUEFE(L.Laut >= .45f && L.Laut <= 3.2f && Sz::Tonfaktor(L.Kennung) == L.Laut);
		double Max = 0; for (double Zeit = 0; Zeit < 3; Zeit += .02) Max = std::max(Max, Sz::MundAusText("Das ist mein Hafen.", Zeit, 3).Offen); PRUEFE(Max > .3 && Sz::MundAusText("Aha.", 9, 3).Offen < .01);
		for (const char* Satz : {"Wer sind Sie?", "Raus hier!", "Ja.", "Port Halden gehört niemandem, und genau deshalb werde ich es mir jetzt nehmen."}) for (const std::string& W : Sz::VonSelbst(Satz)) { Sz::FSpiel T; PRUEFE(T.Tue(W)); }
	}
	{	// Gespraeche leben: Pausen, Regungen und Gegenschnitte bleiben im Satz und stoeren die Regie nicht
		const std::string Lang = "Elias hat dir die Schuhe gekauft. Danach hat er mir erzaehlt, dass du eines Tages die ganze Stadt haben wirst."; int Nicken = 0, Denken = 0;
		for (const double Laenge : {1.2, 2.5, 4., 5.7, 8., 13.}) for (const bool bL : {true, false}) for (int I = 0; I < 40; ++I)
		{
			const std::string T = Lang.substr(0, 20 + static_cast<size_t>(I) * 2); const auto G = Sz::Gegenschuss(Laenge, I % 2 ? .8 : .2); PRUEFE(G.Von >= 0 && G.Bis - G.Von < 2.8 && (G.Bis <= G.Von || G.Von > 2.)); if (Laenge >= 5.6) PRUEFE(Laenge - G.Bis > .9);
			std::vector<Sz::FWort> E; Sz::Beleben(E, T, bL, Laenge, G); for (const auto& W : E) { Sz::FSpiel P; PRUEFE(P.Tue(W.Was) && W.bNeben && W.Wann >= 0 && W.Wann < Laenge + .01); Nicken += W.Was == "nickt"; Denken += W.Was == "denkt"; }
		}
		PRUEFE(Nicken > 60 && Denken > 20); std::vector<Sz::FWort> R1 = Sz::Worte("L:hut_ab P:angst"); Sz::Beleben(R1, "Ja. Das ist alles, was ich dazu sagen will.", true, 6., {}); PRUEFE(R1.size() == 2);
		PRUEFE(Sz::Beginnt("Ja.", "Ja") && !Sz::Beginnt("Jahre", "Ja") && Sz::Nachhall("Er ist tot.", Sz::Worte("P:traurig"), false) > .7 && Sz::Nachhall("Ja.", {}, false) < .2 && Sz::Nachhall("Und er war …", {}, false) > .7);
	}
	PRUEFE(Sz::Raum("kraehennest", "Rocco Krahl") && Sz::Raum("kraehennest", "Rocco Krahl")->Art == 3 && !Sz::Raum("schatten", "Isaak Brandt"));
	FUmzug Leer; PRUEFE(!Leer.Baue({}, Lucian));
	PRUEFE(Ruhig(Puppe(Lucian, .2), Lucian) == 0);
	PRUEFE(Gang(Lucian) == 0); PRUEFE(Gang(Mann) == 0);
	PRUEFE(Blicke(Lucian) == 0); PRUEFE(Blicke(Mann) == 0);
	std::cout << "OK (figur): Laufen, Telefon, Waffen, Schlag, Winken, Szenen am Tisch mit Hut und Waffe, Mund und Regie an zwei Skeletten geprueft\n"; return 0;
}
