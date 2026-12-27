// Laesst den Verkehr minutenlang im echten Strassennetz fahren, mit denselben Regeln wie ACallowayCar::Roam und ACallowayMode::UpdateTraffic.
// Geprueft: Niemand faehrt in den anderen hinein, und kein Knaeuel bleibt fuer immer stehen.
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#include "../Source/TheCalloway/Core/CallowayAmpel.h"
#include "../Source/TheCalloway/Core/CallowayFluss.h"
#include "../Source/TheCalloway/Core/CallowayVerkehr.h"
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <set>
using namespace calloway; using verkehr::V2; namespace F = fluss; namespace V = verkehr;
struct FAuto
{
	int Nr = 0; V2 P, Vorn{1, 0}, Rechts{0, 1}; std::deque<V2> Weg; std::vector<V2> Danach; int Bogen = 0; F::FFahrt Auf, Dann; int Wende = 0; bool bKreuzt = false; V2 AusOrt, AusWeg;
	double Tempo = 0, Reise = 900, Soll = 0, Ist = 0, Rest = 0, Luecke = 1e9, Vor = 0, Fuss = 0, Steckt = 0, Zurueck = 0, Haelt = 0, Lass = 0, Raeumt = 0, Steht = 0, L = 255, B = 95; bool bGibt = false, bRein = false, bRot = false, bReihe = false, bPanne = false, bZu = false;
};
static std::mt19937 Z(7);
static double Wuerfel() { return std::uniform_real_distribution<double>(0, 1)(Z); }
static void Lege(FAuto& C, const std::vector<FPoint>& W) { for (FPoint P : W) C.Weg.push_back({P.X * 100., P.Y * 100.}); }
static void Waehle(FAuto& C)
{
	const auto W = F::Weiter(C.Auf); C.Dann = W[0]; double Best = -1; for (auto& X : W) { const int T = F::Wende(C.Auf, X); const double G = Wuerfel() * (F::Sackgasse(X) ? .01 : 1.) * (T == 0 ? 1.7 : 1.) * (1. + .12 * F::Auf(X).Rang); if (G > Best) { Best = G; C.Dann = X; } }
	C.Wende = F::Wende(C.Auf, C.Dann); C.bKreuzt = C.Wende != 0 || W.size() > 1; FPoint O, D; F::Ausfahrt(C.Auf, C.Dann, O, D); C.AusOrt = {O.X * 100., O.Y * 100.}; C.AusWeg = {D.X, D.Y};
	C.Danach.clear(); for (FPoint P : F::Bogen(C.Auf, C.Dann)) C.Danach.push_back({P.X * 100., P.Y * 100.}); double Weit = 0; for (FPoint P : F::Spurweg(C.Dann)) { const V2 Q{P.X * 100., P.Y * 100.}; if (!C.Danach.empty()) Weit += Lang(Q - C.Danach.back()); C.Danach.push_back(Q); if (Weit > 1500) break; }
}
static void Miss(FAuto& C) { C.Rest = 0; V2 P = C.P - C.Rechts * C.Ist; for (V2 Q : C.Weg) { C.Rest += Lang(Q - P); P = Q; } }
static double Trifft(const FAuto& C, const FAuto& O, double Weit, double Spaeter = 0) { return V::Streift(C.P - C.Rechts * C.Ist, static_cast<int>(C.Weg.size() + C.Danach.size()), [&](int I) { const size_t J = static_cast<size_t>(I); return J < C.Weg.size() ? C.Weg[J] : C.Danach[J - C.Weg.size()]; }, C.L, C.B, C.Soll, C.Ist, {O.P + O.Vorn * (O.Tempo * Spaeter), O.Vorn, O.L, O.B}, Weit); }
static bool AufWeg(const FAuto& C, V2 At, double Weit, double& Vor, double& Quer)
{
	V2 P = C.P - C.Rechts * C.Ist; double G = 0, Best = 1e12; for (size_t I = 0; I < C.Weg.size() && G < Weit; ++I) { const V2 D = C.Weg[I] - P, To = At - P; const double L = Lang(D); if (L < 1) continue; const V2 E = D * (1 / L); const double S = Punkt(To, E), Q = Kreuz(E, To), O = std::clamp(S, 0., L), Ab = std::abs(Q) + std::abs(S - O); if (Ab < Best && (S > 0 || I > 0)) { Best = Ab; Vor = G + (I + 1 == C.Weg.size() ? std::max(S, 0.) : O); Quer = Q; } G += L; P = C.Weg[I]; }
	return Best < 1e11 && Vor < Weit;
}
static V::FKasten Kasten(const FAuto& C) { return {C.P, C.Vorn, C.L, C.B}; }
static double Ueberdeckt(const FAuto& A, const FAuto& C) { return V::Ueberdeckt(Kasten(A), Kasten(C)); }
static void Denke(std::vector<FAuto>& Alle, double Jetzt)
{
	for (FAuto& C : Alle)
	{
		if (C.bPanne) continue; const V2 R{-C.Vorn.Y, C.Vorn.X}; const double Sicht = 900. + C.Tempo * 2.8; const bool bBogen = C.Bogen > 0; const netz::FStrasse& G = F::Auf(C.Auf); const double Platz = std::clamp((G.Halb - F::Spur(G)) * 100. - 285., 0., 240.);
		double Gap = 1e9, Lead = 0, Wish = 0, Stau = 1e9; bool bReihe = false, bWeg = false, bGegen = false, bDaneben = false, bGibt = false, bWeich = false, bLinksZu = false, bRechtsZu = false; FAuto* Block = nullptr; int Drin = 0; const bool bUeber = C.bKreuzt && !bBogen && C.Rest > 60 && C.Rest < 2600;
		for (FAuto& O : Alle)
		{
			if (&O == &C) continue; const V2 To = O.P - C.P; if (Lang(To) > 9000) continue;
			if (bUeber) { const V2 Off = O.P - C.AusOrt; const double Aus = Punkt(Off, C.AusWeg), Q = std::abs(Kreuz(Off, C.AusWeg)); const bool bGleich = !O.bPanne && O.Auf == C.Dann; if (bGleich && O.Bogen > 0) ++Drin; else if (Aus > -350 && Aus < 4200 && Q < 230 && O.Tempo < 330 && (bGleich || O.bPanne)) Stau = std::min(Stau, Aus); }
			double W = Punkt(To, C.Vorn), Lane = Punkt(To, R) + C.Ist; V2 Dir = C.Vorn; if (double A, Q; W > -200 && AufWeg(C, O.P, 7000, A, Q)) { W = A; Lane = Q; if (!O.bPanne && O.Auf == C.Auf) Dir = O.Vorn; }
			const double Gleich = Punkt(O.Vorn, Dir), Pace = O.Tempo * Gleich; if (W < -2500 || W > 9000) continue;
			if (Gleich < -.6 && O.Tempo > 60 && Lane < -200 && Lane > -780 && W > -300 && W < 1800 + 7 * (O.Tempo + 300)) bGegen = true;
			if (C.Rest > -60 && C.Rest < 1500 && !bBogen && !O.bPanne) { const bool bIdle = O.bRot || O.bGibt || O.bReihe || O.bRein || (O.Tempo < 40 && O.Rest > 700); if (!bIdle && O.Bogen == 0 && O.Rest < 500 + O.Tempo * 2.6 && F::Wartet(C.Auf, C.Wende, O.Auf, O.Wende)) bGibt = true; }
			if (const double Neben = Lane - C.Ist; std::abs(W) < C.L + O.L + 60 && std::abs(Neben) < 340 && std::abs(Neben) > 60) (Neben > 0 ? bRechtsZu : bLinksZu) = true;
			const bool bFest = std::abs(O.Tempo) < 20 && (O.bPanne || O.Steckt > 7), bQuer = std::abs(Gleich) < .6; const double Breit = bQuer ? 365. : 215.;
			if (bFest && (!bBogen || C.Steckt > 2.5) && W > -620 && std::abs(Lane) < Breit - 5 && W < 2400) { const double Go = V::Vorbei(Lane, Breit, Platz); bDaneben |= W < 1000; if ((W + 700 < C.Rest || C.Steckt > 4) && std::abs(Go) > std::abs(Wish)) { Wish = Go; bWeg = true; } }
			if (Lang(To) > Sicht + 600 || (W < -300 && !bBogen)) continue;
			double Nase = Trifft(C, O, Sicht); if (std::abs(Gleich) < .9 && O.Tempo > 60 && C.Nr > O.Nr) Nase = std::min(Nase, Trifft(C, O, Sicht, .8)); if (Nase > 1e8) continue;
			const double Space = Nase - C.L; if (Space < Gap) { bWeich = !O.bPanne && Gleich < .5; Block = bWeich ? &O : nullptr; Gap = Space; Lead = std::max(0., Pace); bReihe = !O.bPanne && Gleich > .5 && (O.bRot || O.bReihe || O.bGibt || O.bRein); }
		}
		if (bWeg && std::abs(Wish - C.Soll) > 60 && (Wish > -330 || !bGegen)) C.Soll = Wish; else if (!bWeg && !bDaneben) C.Soll = 0;
		if ((C.Soll > C.Ist + 5 && bRechtsZu) || (C.Soll < C.Ist - 5 && bLinksZu)) C.Soll = C.Ist;
		C.Luecke = std::max(1., Gap); C.Vor = Lead; C.bReihe = bReihe; C.bGibt = bGibt; C.bRein = bUeber && Stau < 1e8 && !V::Ausfahrtfrei(Stau, Drin);
		const bool bEng = (bWeg && Gap < 140) || C.bZu;
		if (C.Zurueck > 0) for (const FAuto& O : Alle) if (&O != &C && V::Dahinter(O.P - C.P, C.Vorn, C.L, C.B, O.Vorn, O.L, O.B) < 40.) C.Zurueck = 0;
		if (C.Steckt > 3.5 && C.Zurueck <= 0 && (bEng || (bWeich && Block && Block->Zurueck <= 0 && Jetzt > Block->Haelt)))
		{
			const bool bAus = std::abs(C.Ist) > 110, bSeins = Block && std::abs(Block->Ist) > 110, bMeins = bEng || !Block || (bAus != bSeins ? bAus : C.Nr > Block->Nr);
			if (bMeins || C.Steckt > 11) { double Frei = 620; for (FAuto& O : Alle) if (&O != &C) Frei = std::min(Frei, V::Dahinter(O.P - C.P, C.Vorn, C.L, C.B, O.Vorn, O.L, O.B) - 50.); if (Frei > 130) { C.Zurueck = Frei; C.Steckt = 0; } }
		}
	}
}
static void Fahre(FAuto& C, const std::vector<FAuto>& Alle, double Jetzt, double DT)
{
	if (C.bPanne) return; Miss(C); const bool bBogen = C.Bogen > 0; double Rot = -1; const int K = F::Ziel(C.Auf); const double Linie = C.Rest - F::kLinie * 100 - 280;
	if (F::Ampel(K) && ampel::Haelt(ampel::Bild(Jetzt, F::Gruppe(K, F::Zielarm(C.Auf))), Linie, C.Tempo)) Rot = std::max(0., Linie);
	C.bRot = Rot >= 0 && Rot < 60; double Wish = C.Reise * (F::Ampel(K) || C.Rest > 1500 || C.Wende != 0 ? 1. : .72) * (F::Auf(C.Auf).Klasse == netz::EKlasse::Neben ? .78 : 1.);
	{ V2 A = C.P - C.Rechts * C.Ist; double Weit = 0, War = 0, Lg = 0; bool bHat = false; for (V2 Q : C.Weg) { const V2 D = Q - A; const double L = Lang(D); if (L < 1) continue; const double Y = std::atan2(D.Y, D.X); if (bHat) { const double Kn = std::remainder(Y - War, 2 * 3.14159265358979), Fast = F::Kurventempo(static_cast<float>(Kn), static_cast<float>((L + Lg) * .005)); Wish = std::min(Wish, std::sqrt(Fast * Fast + 600. * Weit)); } bHat = true; War = Y; Lg = L; Weit += L; A = Q; if (Weit > 8000) break; } if (Weit < 6000 && C.Wende != 0 && C.Rest < 6000) Wish = std::min(Wish, V::TempoVorBogen(C.Rest, C.Wende)); }
	if (std::abs(C.Soll - C.Ist) > 40) Wish = std::min(Wish, 330.);
	C.Lass = C.bGibt && C.Tempo < 30 ? C.Lass + DT : C.bGibt ? C.Lass : 0; C.Raeumt = !C.bRein ? 0 : C.Tempo < 30 ? C.Raeumt + DT : C.Raeumt;
	const bool bLinie = Linie > -20, bG = (C.bGibt && C.Lass < 7) || (C.bRein && C.Raeumt < 25 && bLinie); const double Warte = bG && !bBogen && C.Rest > 60 ? std::max(0., bLinie ? Linie : C.Rest - 300) : -1; double Grenze = Rot >= 0 ? ampel::Tempo(Rot) : 1e6; if (Warte >= 0) Grenze = std::min(Grenze, ampel::Tempo(Warte));
	if (C.Zurueck > 0) { const double S = std::min(C.Zurueck, 170 * DT * std::clamp(C.Zurueck / 90, .25, 1.)); C.Zurueck = C.Zurueck - S < 2 ? 0 : C.Zurueck - S; C.Tempo = C.Fuss = C.Steckt = 0; C.Haelt = Jetzt + 4; C.P = C.P - C.Vorn * S; return; }
	const double Schub = V::Folge(C.Tempo, std::max(80., Wish), Jetzt < C.Haelt ? 1. : C.Luecke, Jetzt < C.Haelt ? 0. : C.Vor); C.Fuss = V::Fuss(C.Fuss, Schub, DT); if (C.Tempo < 5 && C.Fuss < 0) C.Fuss = 0; C.Tempo = std::max(0., C.Tempo + C.Fuss * DT);
	if (C.Tempo > Grenze) C.Tempo = std::max(Grenze, C.Tempo - 2200 * DT);
	const double Ist0 = V::Schwenk(C.Ist, C.Soll, C.Tempo, DT); const V2 Bahn = C.P - C.Rechts * C.Ist;
	{	// die letzte Sperre
		const V2 Hin = C.Weg.empty() ? C.Vorn : C.Weg[0] - Bahn; const double Hab = std::atan2(C.Vorn.Y, C.Vorn.X), Will = (Lang(Hin) > 40 ? std::atan2(Hin.Y, Hin.X) : Hab) + (C.Tempo > 30 ? std::atan2((Ist0 - C.Ist) / DT, C.Tempo) : 0), Y = C.Tempo < 5 ? Hab : Hab + std::remainder(Will - Hab, 2 * 3.14159265358979) * std::min(1., DT * (2 + C.Tempo / 130));
		const V::FKasten Bin = Kasten(C), Werde{C.P + (Lang(Hin) > 40 ? Eins(Hin) : C.Vorn) * (C.Tempo * DT) + C.Rechts * (Ist0 - C.Ist), {std::cos(Y), std::sin(Y)}, C.L, C.B};
		C.bZu = false; if (C.Tempo > 0) for (const FAuto& O : Alle) if (&O != &C && Lang(O.P - C.P) < 700 && V::Versperrt(Bin, Werde, Kasten(O))) { C.bZu = true; C.Tempo = C.Fuss = 0; break; }
	}
	const bool bZu = C.bZu || (C.Luecke < 420 + C.Tempo * .35 && C.Vor < C.Tempo + 40); C.Steckt = bZu && C.Tempo < 40 && !C.bReihe ? C.Steckt + DT : 0; C.Steht = C.Tempo < 20 ? C.Steht + DT : 0;
	const double War = C.Ist; C.Ist = V::Schwenk(C.Ist, C.Soll, C.Tempo, DT); double Nun = C.Tempo * DT; V2 P = C.P - C.Rechts * War;
	while (Nun > 0) { if (C.Weg.empty()) { const auto A = F::Bogen(C.Auf, C.Dann); Lege(C, A); C.Bogen = static_cast<int>(C.Weg.size()); C.Auf = C.Dann; Lege(C, F::Spurweg(C.Auf)); Waehle(C); C.Lass = 0; } const V2 To = C.Weg[0] - P; const double D = Lang(To); if (D <= Nun) { P = C.Weg[0]; C.Weg.pop_front(); if (C.Bogen > 0) --C.Bogen; Nun -= D; continue; } P = P + Eins(To) * Nun; Nun = 0; }
	Miss(C); const V2 W0 = C.Weg.empty() ? C.Vorn : C.Weg[0] - P; const double Drift = C.Tempo > 30 ? std::atan2((C.Ist - War) / DT, C.Tempo) : 0; const double Hab = std::atan2(C.Vorn.Y, C.Vorn.X);
	if (C.Tempo >= 5) { const double Will = (Lang(W0) > 40 ? std::atan2(W0.Y, W0.X) : Hab - Drift) + Drift, Y = Hab + std::remainder(Will - Hab, 2 * 3.14159265358979) * std::min(1., DT * (2 + C.Tempo / 130)); C.Vorn = {std::cos(Y), std::sin(Y)}; }
	const V2 E = Eins(W0), RR{-E.Y, E.X}; C.Rechts = Lang(W0) > 40 && std::abs(C.Ist) > .5 ? Eins(C.Rechts + (RR - C.Rechts) * std::min(1., DT * 6)) : V2{-C.Vorn.Y, C.Vorn.X}; C.P = P + C.Rechts * C.Ist;
}
int main(int argc, char** argv)
{
	const bool bLaut = argc > 2; const int Start = argc > 1 ? std::atoi(argv[1]) : 11; const FPoint Orte[] = {{0, 0}, {250, 150}, {-300, 200}, {150, -350}}; double Unfall = 0, Fest = 0, Dauer = 0, Strecke = 0; int Neu = 0;
	for (int Lauf = 0; Lauf < 4; ++Lauf)
	{
		Z.seed(static_cast<unsigned>(Start + Lauf)); std::vector<FAuto> A; const FPoint M = Orte[Lauf];
		const auto Setze = [&](FAuto& C, int Nr) { for (int T = 0; T < 300; ++T) { const double W = Wuerfel() * 6.283, D = std::sqrt(Wuerfel()) * 200, U = Wuerfel() * 6.283; float Ab = 0; const F::FFahrt X = F::Nahe({static_cast<float>(M.X + std::cos(W) * D), static_cast<float>(M.Y + std::sin(W) * D)}, {static_cast<float>(std::cos(U)), static_cast<float>(std::sin(U))}, Ab); if (!X.Da() || F::Sackgasse(X)) continue; C = {}; C.Nr = Nr; C.Auf = X; Lege(C, F::Spurweg(X, Ab)); C.P = C.Weg[0]; if (C.Weg.size() < 2) continue; C.Weg.pop_front(); bool bFrei = true; for (FAuto& O : A) if (&O != &C && Lang(O.P - C.P) < 1100) bFrei = false; if (!bFrei) continue; C.Vorn = Eins(C.Weg[0] - C.P); C.Rechts = {-C.Vorn.Y, C.Vorn.X}; C.Reise = 750 + Wuerfel() * 300; C.Tempo = C.Reise * .6; C.L = 216 + Wuerfel() * 54; Waehle(C); Miss(C); return true; } return false; };
		for (int I = 0; I < 44; ++I) { FAuto C; if (Setze(C, I)) { A.push_back(C); if (I >= 42) { A.back().bPanne = true; A.back().Tempo = 0; A.back().P = A.back().P + A.back().Rechts * 130.; } } }
		std::set<std::pair<int, int>> Paare; const double DT = 1. / 30; for (double T = 0; T < 300; T += DT)
		{
			Denke(A, T); for (FAuto& C : A) { Fahre(C, A, T, DT); Strecke += C.Tempo * DT * 1e-5; }
			for (size_t I = 0; I < A.size(); ++I) { for (size_t J = I + 1; J < A.size(); ++J) if (Lang(A[I].P - A[J].P) < 560 && Ueberdeckt(A[I], A[J]) > 12) { Unfall += DT; if (bLaut && Paare.insert({A[I].Nr, A[J].Nr}).second) for (const FAuto* X : {&A[I], &A[J]}) { const FAuto& O = X == &A[I] ? A[J] : A[I]; const V2 To = O.P - X->P; std::printf("%d t=%.1f nr%d v%.0f ist%.0f soll%.0f bogen%d zurueck%.0f haelt%.0f luecke%.0f steckt%.1f | anderer vorn %.0f rechts %.0f richtung %.2f gleiche strasse %d dann %d panne %d\n", Lauf, T, X->Nr, X->Tempo, X->Ist, X->Soll, X->Bogen, X->Zurueck, std::max(0., X->Haelt - T), X->Luecke, X->Steckt, Punkt(To, X->Vorn), Kreuz(X->Vorn, To), Punkt(O.Vorn, X->Vorn), O.Auf == X->Auf, O.Dann == X->Dann, X->bPanne); } } }
			for (FAuto& C : A) if (!C.bPanne) { if (C.Steht > 60) Fest += DT; if (Lang(C.P - V2{M.X * 100., M.Y * 100.}) > 30000) { Setze(C, C.Nr); ++Neu; } }
			Dauer += DT * static_cast<double>(A.size());
		}
	}
	const double U = Unfall / Dauer * 1000, S = Fest / Dauer * 100;
	std::printf("stau: %.0f Autominuten, %.0f km, ineinander %.1f s (%.2f Promille), steht laenger als eine Minute %.2f %%, neu gesetzt %d\n", Dauer / 60, Strecke, Unfall, U, S, Neu);
	if (U > .05 || S > 3.) { std::printf("FEHLER (stau): Wagen stecken ineinander oder kommen nicht weiter. Einzelheiten: stau 11 x\n"); return 1; }
	return 0;
}
