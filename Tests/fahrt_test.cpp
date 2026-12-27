// Prueft Fahren, Unfaelle und Truemmer ohne Unreal.
#include "CallowayFahrt.h"
#include "CallowayNavi.h"
#include "CallowayAmpel.h"
#include <cstdio>
#include <cstdlib>
using namespace calloway::fahrt;
#define PRUEFE(X) do { if (!(X)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #X); std::exit(1); } } while (0)
static double Energie(const FWagen& W) { return .5 * W.Masse * Punkt(W.Tempo, W.Tempo) + .5 * W.Traege() * W.Drall * W.Drall; }
/** So fuhr es sich frueher. Nur zum Vergleich der Rennzeiten: Schwieriger darf es nie werden. */
static void FahreFrueher(FWagen& W, const FPedal& P, double DT)
{
	double Vor = W.Fahrt(); const double Anteil = std::min(1., std::abs(Vor) / P.Spitze); if (P.Gas * Vor < 0) Vor += P.Gas * 2400 * DT; else if (std::abs(P.Gas) > .01) Vor = std::clamp(Vor + P.Gas * P.Anzug * (1 - Anteil * .75) * DT, -700., P.Spitze); else Vor = Naeher(Vor, 0, 420 * DT);
	const double Seit = Naeher(W.Rutscht(), 0, 1750 * DT); W.Drall = Naeher(W.Drall, P.Lenk * P.Wende * 3.14159265358979 / 180 * std::min(1., std::abs(Vor) / 500) * (1 - .5 * Anteil) * (Vor < 0 ? -1 : 1), 9. * DT);
	W.Tempo = W.Vorn() * Vor + W.Rechts() * Seit; W.Yaw += W.Drall * DT; W.Ort = W.Ort + W.Tempo * DT;
}
/** Eine Runde durch neun Ecken wie im Strassennetz. Mut: Tempo in der Ecke. Form -1: wie frueher. Ergebnis: Sekunden, Raus: am weitesten neben der Linie. */
static double Runde(double Mut, bool bTasten, int Form, double Nass, double& Raus)
{
	static const V2 Weg[] = {{0, 0}, {9000, 0}, {9000, 6000}, {15000, 6000}, {15000, -6000}, {27000, -6000}, {27000, -3000}, {30000, -3000}, {33000, 3000}, {45000, 3000}}; std::vector<V2> Fein; for (int I = 0; I < 9; ++I) { const V2 D = Weg[I + 1] - Weg[I]; const int N = static_cast<int>(Lang(D) / 50); for (int K = 0; K < N; ++K) Fein.push_back(Weg[I] + D * (static_cast<double>(K) / N)); }
	const auto Winkel = [](V2 A) { return std::atan2(A.Y, A.X); }; constexpr double DT = 1. / 60; FWagen W; double Rad = 0, T = 0; int Hier = 0; const int Ende = static_cast<int>(Fein.size()) - 1; Raus = 0;
	while (Hier < Ende - 12 && T < 200)
	{
		double Nah = 1e9; for (int I = Hier, Bis = std::min(Ende, Hier + 40); I < Bis; ++I) if (const double D = Lang(Fein[static_cast<size_t>(I)] - W.Ort); D < Nah) { Nah = D; Hier = I; }
		Raus = std::max(Raus, Nah); const double V = W.Fahrt(), Quer = std::remainder(Winkel(Fein[static_cast<size_t>(std::min(Ende, Hier + static_cast<int>((250 + V * .45) / 50)))] - W.Ort) - W.Yaw, 6.28318530718); double Grenze = 1e9;
		for (int I = Hier; I + 12 < std::min(Ende, Hier + 120); ++I) { const size_t K = static_cast<size_t>(I); if (std::abs(std::remainder(Winkel(Fein[K + 3] - Fein[K + 2]) - Winkel(Fein[K + 1] - Fein[K]), 6.28318530718)) > .3) { Grenze = std::sqrt(Mut * Mut + 4000. * std::max(0., (I - Hier) * 50. - 300)); break; } }
		FPedal P; P.Gas = V > Grenze ? -1 : std::abs(Quer) > .5 && V > Mut ? 0 : 1; const double Hand = bTasten ? (std::abs(Quer) < .05 ? 0. : Quer > 0 ? 1. : -1.) : std::clamp(Quer * 2.6, -1., 1.);
		if (Form < 0) { Rad += (Hand - Rad) * 7 * DT; P.Lenk = Rad; FahreFrueher(W, P, DT); } else { Rad = Lenkrad(Rad, Hand, V, DT); P.Lenk = Rad; P.Nass = Nass; P.Heck = Art(Form).Heck; P.Traege = Art(Form).Traege; Fahre(W, P, DT); }
		T += DT;
	}
	return T;
}
int main()
{
	const double DT = 1. / 60; FPedal Voll; Voll.Gas = 1;
	{	// Anfahren, Spitze, Bremsen
		FWagen W; for (int I = 0; I < 60 * 12; ++I) Fahre(W, Voll, DT);
		PRUEFE(W.Fahrt() > 2100 && W.Fahrt() <= 2201 && std::abs(W.Ort.Y) < 1);
		FPedal B; B.bBremse = true; const double Von = W.Ort.X; int N = 0;
		while (W.Fahrt() > 1 && ++N < 600) Fahre(W, B, DT);
		PRUEFE(N < 60 * 2.2 && W.Ort.X - Von < 2300);
	}
	{	// Kurve: dreht in die richtige Richtung, rutscht wenig. Mit Handbremse bricht das Heck deutlich staerker aus.
		double Rutsch[2] = {0, 0}; for (const int H : {0, 1}) { FWagen W; W.Tempo = {1500, 0}; FPedal P; P.Gas = 1; P.Lenk = 1; P.bBremse = H; for (int I = 0; I < 40; ++I) { Fahre(W, P, DT); Rutsch[H] = std::max(Rutsch[H], std::abs(W.Rutscht())); } PRUEFE(W.Yaw > .3 && W.Ort.Y > 0); } PRUEFE(Rutsch[0] < 420 && Rutsch[1] > Rutsch[0] * 1.5);
	}
	{	// Dieselbe Runde ist mit jedem Wagen mindestens so gut zu schaffen wie frueher, auch bei Regen
		for (const double Mut : {700., 1000., 1300., 1600.}) for (const bool bTasten : {false, true})
		{
			double Frueher, Neu; const double Soll = Runde(Mut, bTasten, -1, 0, Frueher);
			for (int Form = 0; Form < 5; ++Form) for (const double Nass : {0., .5, 1.}) { const double Zeit = Runde(Mut, bTasten, Form, Nass, Neu); if (!(Zeit < Soll * (Mut > 1500 && Nass > .9 ? 1.025 : 1.012) && Neu < Frueher + 90 + (Mut > 1500 ? 420 : 0))) { std::printf("Mut %.0f Tasten %d Form %d Nass %.1f: %.2f statt %.2f s, daneben %.0f statt %.0f\n", Mut, bTasten, Form, Nass, Zeit, Soll, Neu, Frueher); PRUEFE(false); } }
		}
	}
	{	// Handbremse in der Kurve: Das Heck kommt, bei Naesse und leichtem Heck weiter. Loslassen und gegenlenken faengt ihn, niemand dreht sich im Kreis. Rueckwaerts genauso.
		double Vorher = 0; for (const double Nass : {0., 1.}) for (const int Form : {3, 0, 2}) for (const double Los : {1500., -650.})
		{
			FWagen W; W.Tempo = {Los, 0}; double Rad = 0, Weit = 0; const FArt A = Art(Form); for (int I = 0; I < 150; ++I) { const double Quer = std::atan2(W.Rutscht(), std::abs(W.Fahrt())); FPedal P; P.Nass = Nass; P.Heck = A.Heck; P.Traege = A.Traege; P.bBremse = I < 36 && Los > 0; P.Gas = Los > 0 ? 1 : -1; Rad = Lenkrad(Rad, I < 36 ? 1 : std::abs(Quer) > .15 ? (Quer > 0 ? 1 : -1) : 0, W.Fahrt(), DT); P.Lenk = Rad; Fahre(W, P, DT); Weit = std::max(Weit, std::abs(Quer)); }
			PRUEFE(std::abs(W.Rutscht()) < 20 && std::abs(W.Drall) < .08 && std::abs(W.Yaw) < 1.4); if (Los < 0) continue;
			PRUEFE(Weit > .45 && Weit < 1.05 && W.Yaw > .4 && W.Fahrt() > 1200 && (Form == 3 || Weit > Vorher)); Vorher = Weit;
		}
	}
	{	// Aufbau: taucht beim Bremsen vorn ein, geht beim Gasgeben hoch, legt sich nach aussen, weich mehr als hart
		PRUEFE(Nicken(-2400, 1) < -.03 && Nicken(1050, 1) > .015 && Neigen(1500, 1) < -.03 && Neigen(1500, Art(3).Weich) < Neigen(1500, Art(2).Weich) && std::abs(Nicken(-9999, 1.35)) < .08);
	}
	{	// Frontal gegen die Mauer: bleibt fast stehen, prallt etwas zurueck, dreht sich nicht. Schraeg: wird herumgerissen und faehrt weiter.
		FWagen W; W.Tempo = {1800, 0}; const double Wucht = Stoss(W, Kante(W, {-1, 0}), {-1, 0}); PRUEFE(Wucht > 1800 && W.Tempo.X < 0 && W.Tempo.X > -500 && std::abs(W.Drall) < .01);
		FWagen S; S.Yaw = .35; S.Tempo = S.Vorn() * 1800; const double Vorher = Energie(S), Leicht = Stoss(S, Kante(S, {0, -1}), {0, -1}); PRUEFE(Leicht < Wucht * .5 && S.Drall < -.3 && S.Tempo.X > 1200 && Energie(S) < Vorher);
	}
	{	// Seitlich gerammt: der andere wird weggeschoben und dreht sich, Schwung bleibt erhalten, Energie nimmt ab
		FWagen A, B; A.Tempo = {1600, 0}; B.Ort = {320, -120}; B.Yaw = 1.5707963; FKontakt K = Beruehrt(A, B); PRUEFE(K.bDa && K.Tief > 0 && K.N.X < -.9);
		const V2 P0 = A.Tempo * A.Masse + B.Tempo * B.Masse; const double E0 = Energie(A) + Energie(B); PRUEFE(Stoss(A, B, K.Wo, K.N) > 300); const V2 P1 = A.Tempo * A.Masse + B.Tempo * B.Masse;
		PRUEFE(Lang(P1 - P0) < 1 && Energie(A) + Energie(B) < E0 && B.Tempo.X > 400 && std::abs(B.Drall) > .3 && A.Tempo.X < 1200);
		for (int I = 0; I < 60 * 5; ++I) Rolle(B, DT);
		PRUEFE(Lang(B.Tempo) < 1 && std::abs(B.Drall) < .001 && B.Ort.X > 380);
	}
	{	// Laterne: haelt den Wagen nicht auf, bremst ihn aber spuerbar. Ein Mensch bremst kaum.
		FWagen W; W.Tempo = {1500, 0}; const FKontakt K = Beruehrt(W, {245, 60}, 15); PRUEFE(K.bDa && K.N.X < -.9); Stoss(W, K.Wo, K.N, 190); PRUEFE(W.Tempo.X > 1150 && W.Tempo.X < 1450);
		FWagen M; M.Tempo = {1500, 0}; Stoss(M, {236, 0}, {-1, 0}, 78); PRUEFE(M.Tempo.X > 1390); PRUEFE(!Beruehrt(W, {300, 0}, 15).bDa && Beruehrt(W, {0, 0}, 15).bDa);
	}
	{	// Bordstein: Der Wagen hebt sich, schwingt nach und beruhigt sich
		FFeder F; double Mehr = 0; for (int I = 0; I < 240; ++I) { const double H[4] = {16, I > 12 ? 16. : 0., I > 20 ? 16. : 0., 16}; F.Schritt(H, 312, 148, 0, 0, DT); Mehr = std::max(Mehr, F.Hoch); } PRUEFE(Mehr > 16.2 && Mehr < 24 && std::abs(F.Hoch - 16) < .1 && std::abs(F.Nick) < .001 && std::abs(F.Roll) < .001);
	}
	for (const auto& [Halb, Masse] : {std::pair<V3, double>{{14, 14, 290}, 190}, {{16, 16, 36}, 90}, {{30, 30, 45}, 25}, {{30, 85, 45}, 60}, {{3, 5, 1}, .2}}) for (int Fall = 0; Fall < 12; ++Fall)
	{	// Truemmer: fliegen, fallen um, sinken nie ein und bleiben flach liegen
		FKoerper K; K.Halb = Halb; K.Masse = Masse; K.Ort = {0, 0, Halb.Z}; const double W = Fall * .5236, Stark = 500 + 120 * Fall; K.Schlag({-std::cos(W) * Halb.X, -std::sin(W) * Halb.Y, std::min(50., Halb.Z)}, V3{std::cos(W), std::sin(W), .15} * (Stark * Masse));
		double Zeit = 0, Tiefst = 0; while (!K.bLiegt && Zeit < 20) { K.Schritt(DT); Zeit += DT; for (int E = 0; E < 8; ++E) Tiefst = std::min(Tiefst, (K.Ort + Dreh(K.Lage, {E & 1 ? Halb.X : -Halb.X, E & 2 ? Halb.Y : -Halb.Y, E & 4 ? Halb.Z : -Halb.Z})).Z); }
		const V3 O = Dreh(K.Lage, {0, 0, 1}), S = Dreh(K.Lage, {1, 0, 0}), T = Dreh(K.Lage, {0, 1, 0}); const double Flach = std::max({std::abs(O.Z), std::abs(S.Z), std::abs(T.Z)});
		if (!(K.bLiegt && Tiefst > -14 && Flach > .985)) std::printf("Halb %.0f/%.0f/%.0f Fall %d: liegt %d Zeit %.1f tief %.1f flach %.3f v %.1f w %.2f\n", Halb.X, Halb.Y, Halb.Z, Fall, K.bLiegt, Zeit, Tiefst, Flach, std::sqrt(Punkt(K.Tempo, K.Tempo)), std::sqrt(Punkt(K.Drall, K.Drall)));
		PRUEFE(K.bLiegt && Tiefst > -14 && Flach > .985);
		if (Halb.Z > 200) PRUEFE(std::abs(O.Z) < .2);
	}
	{	// Navi: Die Zahl springt nicht. Beim gleichmaessigen Fahren faellt sie nur, und nie oefter als alle paar Meter
		using namespace calloway::navi; int Zahl = -1, Wechsel = 0; for (float M = 1500; M > 0; M -= .3f) { const int Neu = Ruhig(M, Zahl); if (Zahl >= 0) { PRUEFE(Neu <= Zahl); Wechsel += Neu != Zahl; } Zahl = Neu; } PRUEFE(Zahl == 0 && Wechsel < 40);
		Zahl = Ruhig(200, -1); for (int I = 0; I < 50; ++I) PRUEFE(Ruhig(I % 2 ? 188.f : 209.f, Zahl) == Zahl); // Zittern aendert nichts
		PRUEFE(Text(1200) == "1,2 km" && Text(450) == "450 m" && Text(0).empty());
		// Karte: y nach unten. Nach Osten, dann nach Sueden = rechts. Sanfter Bogen = keine Kurve
		FAnsage A = Ansage({{0, 0}, {100, 0}, {100, 80}}); PRUEFE(A.Art == 1 && std::abs(A.Nach - 100) < 6); A = Ansage({{0, 0}, {60, 0}, {60, -80}}); PRUEFE(A.Art == -1 && std::abs(A.Nach - 60) < 6);
		std::vector<calloway::FPoint> Bogen; for (int I = 0; I < 60; ++I) { const float W = static_cast<float>(I) * .025f; Bogen.push_back({250.f * std::sin(W), 250.f - 250.f * std::cos(W)}); } PRUEFE(Ansage(Bogen).Art == 0 && Ansage({}).Art == 0);
		A = Ansage({{0, 0}, {40, 0}, {40, 80}, {120, 80}}); PRUEFE(A.Art == 1 && A.Nach < 50); // die erste Kurve zaehlt
	}
	{	// Ampel: nie beide Richtungen frei, jede kommt gleich lang dran, nach Gruen kommt immer Gelb. Der Verkehr steht bei Rot weich an der Linie.
		using namespace calloway::ampel; int Frei[2] = {0, 0}; EBild Alt = Bild(0, 0);
		for (int I = 0; I < 6000; ++I) { const double T = I * .01; const EBild A = Bild(T, 0), B = Bild(T, 1); PRUEFE(A == EBild::Rot || B == EBild::Rot); Frei[0] += A == EBild::Gruen; Frei[1] += B == EBild::Gruen; if (A != Alt) PRUEFE(static_cast<int>(A) == (static_cast<int>(Alt) + 1) % 4); Alt = A; }
		PRUEFE(std::abs(Frei[0] - Frei[1]) < 5 && Gruppe(4, 7, true) != Gruppe(4, 7, false) && Gruppe(4, 7, true) != Gruppe(5, 7, true));
		int Durch = 0, Steht = 0;
		for (int S = 0; S < 300; ++S)
		{
			double Rest = 6000, V = 1000, Zeit = S * .1, Hart = 0;
			for (int I = 0; I < 60 * 60 && Rest > -2500; ++I, Zeit += DT)
			{
				const EBild B = Bild(Zeit, 0); const bool bHalt = Haelt(B, Rest, V); const double Ziel = bHalt ? std::min(1000., Tempo(std::max(0., Rest))) : 1000., Neu = V > Ziel ? std::max(Ziel, V - 2200 * DT) : std::min(Ziel, V + 700 * DT), Weg = Neu * DT;
				Hart = std::max(Hart, (V - Neu) / DT); if (B == EBild::Rot) PRUEFE(!(Rest >= 0 && Rest - Weg < -20)); // niemand faehrt bei Rot ueber die Linie
				V = Neu; Rest -= Weg; Steht += V < 1;
			}
			PRUEFE(Rest <= -2500 && Hart <= 2201); ++Durch;
		}
		PRUEFE(Durch == 300 && Steht > 0);
	}
	{	// Motor: schaltet beim Beschleunigen genau viermal hoch, faellt dabei in der Drehzahl, jault nie und geht im Stand in den Leerlauf
		FMotor M; FWagen W; int Hoch = 0, Alt = 1; double Vor = 0, Sprung = 0; for (int I = 0; I < 60 * 14; ++I) { Fahre(W, Voll, DT); M.Weiter(DT, W.Fahrt() / 2200., 1); Hoch += M.Gang > Alt; PRUEFE(M.Gang >= Alt && M.Dreh <= 1.001 && M.Hoehe() < 1.65); if (I) Sprung = std::max(Sprung, std::abs(M.Dreh - Vor)); Vor = M.Dreh; Alt = M.Gang; }
		PRUEFE(Hoch == 4 && M.Gang == 5 && Sprung < .12); for (int I = 0; I < 60 * 6; ++I) M.Weiter(DT, std::max(0., 1. - I / 200.), 0); PRUEFE(M.Gang == 1 && M.Dreh < .02 && M.Laut(0) < .35);
		int Wechsel = 0; Alt = M.Gang; for (int I = 0; I < 60 * 20; ++I) { M.Weiter(DT, .45 + .02 * std::sin(I * .05), .4); Wechsel += M.Gang != Alt; Alt = M.Gang; } PRUEFE(Wechsel <= 4); // kein Hin und Her bei gleichem Tempo
		// Klang des eigenen Wagens: nie ein Loch zwischen den Schleifen, keine weit verstimmt, unter Gas deutlich lauter, Knall beim Hochschalten und beim Lupfen
		FMotor K; int Knall = 0; for (int I = 0; I < 60 * 12; ++I) { K.Weiter(DT, std::min(1., I / 400.), I < 60 * 10 ? 1. : 0.); Knall += K.bKnallt; } PRUEFE(Knall >= 3 && Knall <= 7);
		for (double Gas : {0., 1.}) { double War = 0; for (int I = 0; I <= 200; ++I) { FMotor Q; Q.Dreh = I / 200.; Q.Last = Gas; double Kraft = 0; for (int J = 0; J < FMotor::Spuren; ++J) { const auto S = Q.Spur(J); Kraft += S.Laut * S.Laut; if (S.Laut > .1 && J != FMotor::Schub) PRUEFE(S.Hoehe > .6 && S.Hoehe < 1.5); } Kraft = std::sqrt(Kraft); PRUEFE(Kraft > (Gas > 0 ? .55 : .3) && Kraft < 1.05 && (I == 0 || std::abs(Kraft - War) < .03)); War = Kraft; } }
	}
	{	// Reifen: Der Schuss trifft das vordere Rad der Reihe, geht ueber und zwischen den Raedern vorbei, und ein Reifen platzt nur einmal
		using F = FReifen; const auto T = [](V3 A, V3 B) { return F::Getroffen(A, B, 155, -148, 74); };
		PRUEFE(T({155, -600, 60}, {155, 600, 10}) == 0 && T({155, 600, 60}, {155, -600, 10}) == 1 && T({-148, -600, 40}, {-148, -80, 38}) == 2 && T({-148, 900, 140}, {-140, 30, 20}) == 3);
		PRUEFE(T({155, -600, 90}, {155, 600, 90}) == -1 && T({0, -600, 40}, {0, 600, 40}) == -1 && T({155, -600, 40}, {155, -200, 40}) == -1 && T({700, 74, 40}, {-700, 74, 40}) == 1 && T({700, 0, 40}, {-700, 0, 40}) == -1);
		F R; PRUEFE(R.Heil() && R.Stich(1) && !R.Stich(1) && !R.Heil() && !R.Stich(-1)); double Alt = 1; int N = 0; while (R.Luft[1] > 0 && ++N < 600) { R.Weiter(DT); PRUEFE(R.Luft[1] <= Alt && R.Luft[0] == 1); Alt = R.Luft[1]; } PRUEFE(N > 30 && N < 100);
		// Heil aendert sich am Fahren nichts
		FWagen A, B; for (int I = 0; I < 400; ++I) { FPedal P; P.Gas = 1; P.Lenk = std::sin(I * .02); Fahre(A, P, DT); F().Wirke(P, B.Fahrt()); Fahre(B, P, DT); } PRUEFE(A.Ort.X == B.Ort.X && A.Yaw == B.Yaw);
		// Rechts vorn platt: zieht nach rechts, ist langsamer, laesst sich aber halten und dreht sich nicht weg
		const auto Fahrt = [&](std::initializer_list<int> Welche, double Halten) { F P4; for (const int I : Welche) P4.Stich(I); FWagen W; W.Tempo = {1500, 0}; for (int I = 0; I < 60 * 10; ++I) { P4.Weiter(DT); FPedal P; P.Gas = 1; P.Lenk = std::clamp(-W.Yaw * 4 * Halten - W.Drall * Halten, -1., 1.); P4.Wirke(P, W.Fahrt()); Fahre(W, P, DT); PRUEFE(std::abs(W.Drall) < 2); } return W; };
		const FWagen Rechts = Fahrt({1}, 0), Links = Fahrt({0}, 0), Hinten = Fahrt({3}, 0), Gehalten = Fahrt({1}, 1), Alle = Fahrt({0, 1, 2, 3}, 0);
		PRUEFE(Rechts.Yaw > .8 && Links.Yaw < -.8 && Hinten.Yaw > .2 && Hinten.Yaw < Rechts.Yaw && std::abs(Gehalten.Yaw) < .15 && Gehalten.Fahrt() > 1450 && Gehalten.Fahrt() < 1700 && Alle.Fahrt() > 750 && Alle.Fahrt() < 1000 && std::abs(Alle.Yaw) < .01);
		// Die Ecke haengt, alle Raeder bleiben auf der Strasse: Federung plus Rest ergibt genau die platte Ecke
		FFeder S; double H[4]; for (int I = 0; I < 4; ++I) H[I] = -R.Sack(I); for (int I = 0; I < 400; ++I) S.Schritt(H, 303, 148, 0, 0, DT); PRUEFE(S.Roll > .015 && S.Nick < -.005);
		for (int I = 0; I < 4; ++I) { const double Aufbau = S.Hoch + (I < 2 ? 1 : -1) * 151.5 * std::tan(S.Nick) + (I % 2 ? -1 : 1) * 74 * std::tan(S.Roll); PRUEFE(std::abs(Aufbau - R.Rest(I) + R.Sack(I)) < .1); }
	}
	{	// Ohne Fahrer rollt der Wagen aus: viel weiter als mit Bremse, zieht zur Seite, dreht sich nicht im Kreis und steht am Ende wirklich
		for (const double Zieh : {-.0003, 0., .0003}) { FWagen W; W.Tempo = {1000, 0}; double Zeit = 0; while (Lang(W.Tempo) > 0 && Zeit < 20) { RolltAus(W, Zieh, DT); Zeit += DT; } PRUEFE(Zeit > 3 && Zeit < 5 && Lang(W.Ort) > 1500 && Lang(W.Ort) < 2200 && W.Drall == 0 && std::abs(W.Yaw) < 1 && (Zieh > 0 ? W.Ort.Y > 150 : Zieh < 0 ? W.Ort.Y < -150 : std::abs(W.Ort.Y) < 1)); }
		PRUEFE(Schwarz(0) <= 0 && Schwarz(1) >= 1 && Schwarz(SchwarzZeit) <= 0); for (double T = .2; T < 5; T += .01) PRUEFE(std::abs(Schwarz(T) - Schwarz(T + .01)) < .03);
		PRUEFE(Ohnmacht(800, 0) <= 0 && Ohnmacht(900, .9) <= 0 && Ohnmacht(1800, .85) > 15 && Ohnmacht(1800, .95) <= 0); for (int I = 0; I < 100; ++I) for (int K = 0; K < 100; ++K) { const double O = Ohnmacht(I * 25, K * .01); PRUEFE(O <= 0 || (O >= 7 && O <= 21)); }
	}
	std::puts("OK (fahrt): Fahren, Bremsen, Rutschen, Mauer, Zusammenstoss, Laterne, Bordstein, Truemmer und platte Reifen geprueft"); return 0;
}
