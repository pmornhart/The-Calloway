// Uebertraegt die Bewegung der Unreal-Puppe auf unsere angezogenen Figuren. Jede Figur behaelt ihre eigenen Knochenlaengen. Ohne Unreal, geprueft von Tests/figur.cpp.
#pragma once
#include "CallowayGriff.h"
#include <map>
#include <string>
#include <vector>

namespace calloway::figur
{
using namespace calloway::griff;
/** Knochen in der Grundhaltung, im Raum der ganzen Figur (cm). Eltern stehen immer vor ihren Kindern. */
struct FKnochen { std::string Name; int Eltern = -1; V Ort; Q Dreh; };

/** Merkt sich die Haltung vom letzten Bild und wie weit ein Sprung noch ausklingt (siehe FUmzug::Beruhige). */
struct FRuhe
{
	struct FTeil { Q Alt, Raus, Rest; V Tempo; }; std::vector<FTeil> Teile; V Hueft, HueftTempo, HueftRest; bool bDa = false, bErst = false; int Spruenge = 0;
	void Neu() { bDa = false; }
};

class FUmzug
{
public:
	std::vector<V> Orte;   // aktuelle Lage der Zielknochen im Raum der Figur
	std::vector<Q> Drehs;

	/** false: Der Puppe fehlen wichtige Knochen, dann bleibt die Figur stehen. */
	bool Baue(const std::vector<FKnochen>& Puppe, const std::vector<FKnochen>& Figur)
	{
		Z = Figur; Quelle.assign(Z.size(), -1); Fest.assign(Z.size(), Q{}); Orte.clear(); Drehs.clear(); Still.clear(); for (int& N : Nr) N = -1; Huefte = -1; Sohle[0] = Sohle[1] = -1;
		std::map<std::string, int> P, F; for (size_t I = 0; I < Puppe.size(); ++I) P[Klein(Puppe[I].Name)] = static_cast<int>(I);
		for (size_t I = 0; I < Z.size(); ++I) { Z[I].Name = Klein(Z[I].Name); F[Z[I].Name] = static_cast<int>(I); Orte.push_back(Z[I].Ort); Drehs.push_back(Z[I].Dreh); }
		for (const char* N : {"upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r", "thigh_l", "thigh_r"}) if (const auto I = P.find(N); I != P.end()) Still.push_back({I->second, Puppe[static_cast<size_t>(I->second)].Dreh});
		const auto Find = [](const std::map<std::string, int>& M, const std::string& N) { const auto I = M.find(N); return I == M.end() ? -1 : I->second; };
		for (int K = 0; K < Anzahl; ++K) Nr[K] = Find(F, Namen[K]);
		for (int K = 0; K < 4; ++K) Flaeche[K] = Find(F, TellerNamen[K]);
		// Die Puppe hat fuenf Wirbel, unsere Figuren drei
		const bool bFuenf = P.count("spine_05") > 0;
		for (size_t I = 0; I < Z.size(); ++I)
		{
			const std::string& N = Z[I].Name; if (N == "root") continue;
			const std::string Von1 = bFuenf && N == "spine_02" ? "spine_03" : bFuenf && N == "spine_03" ? "spine_05" : N; const int S = Find(P, Von1); if (S < 0) continue;
			Quelle[I] = S; Q Lage; const std::string Kurz = N.size() > 2 ? N.substr(0, N.size() - 2) : N, Seite = N.size() > 2 ? N.substr(N.size() - 2) : "";
			const auto Richtung = [&](const std::string& Kind, V& Eigen, V& Fremd) { const int A = Find(F, Kind), B = Find(P, Kind); if (A < 0 || B < 0) return false; Eigen = Z[static_cast<size_t>(A)].Ort - Z[I].Ort; Fremd = Puppe[static_cast<size_t>(B)].Ort - Puppe[static_cast<size_t>(S)].Ort; return Lang(Eigen) > .1 && Lang(Fremd) > .1; };
			V A1, B1, A2, B2; const char* Kind = Kurz == "upperarm" ? "lowerarm" : Kurz == "lowerarm" ? "hand" : Kurz == "thigh" ? "calf" : Kurz == "calf" ? "foot" : nullptr;
			// Beine: Die Puppe steht in ihrer Grundhaltung mit den Zehen anders als unsere Figur. Knie und Fuss drehen um genau diesen Unterschied mit, sonst zeigen sie nach innen.
			const auto Zeh = [&](V& Eigen, V& Fremd) { const int A = Find(F, "foot" + Seite), B = Find(F, "ball" + Seite), C = Find(P, "foot" + Seite), D = Find(P, "ball" + Seite); if (A < 0 || B < 0 || C < 0 || D < 0) return false; Eigen = Z[static_cast<size_t>(B)].Ort - Z[static_cast<size_t>(A)].Ort; Fremd = Puppe[static_cast<size_t>(D)].Ort - Puppe[static_cast<size_t>(C)].Ort; Eigen.Z = Fremd.Z = 0; return Lang(Eigen) > 1. && Lang(Fremd) > 1.; };
			if (Kurz == "thigh" || Kurz == "calf") { if (Richtung(Kind + Seite, A1, B1)) Lage = Zeh(A2, B2) ? Paar(A1, Quer(A2, Eins(A1)), B1, Quer(B2, Eins(B1))) : calloway::griff::Von(A1, B1); }
			else if (Kurz == "foot" || Kurz == "ball") { if (Zeh(A2, B2)) Lage = calloway::griff::Von(A2, B2); }
			else if (Kind) { if (Richtung(Kind + Seite, A1, B1)) Lage = calloway::griff::Von(A1, B1); }
			else if (Kurz == "hand")
			{
				const int Z1 = Find(F, "index_01" + Seite), Z4 = Find(F, "pinky_01" + Seite), P1 = Find(P, "index_01" + Seite), P4 = Find(P, "pinky_01" + Seite);
				if (Richtung("middle_01" + Seite, A1, B1) && Z1 >= 0 && Z4 >= 0 && P1 >= 0 && P4 >= 0) { A2 = Quer(Z[static_cast<size_t>(Z1)].Ort - Z[static_cast<size_t>(Z4)].Ort, Eins(A1)); B2 = Quer(Puppe[static_cast<size_t>(P1)].Ort - Puppe[static_cast<size_t>(P4)].Ort, Eins(B1)); Lage = Paar(A1, A2, B1, B2); }
			}
			else if (Kurz.size() > 3 && (Kurz.compare(Kurz.size() - 3, 3, "_01") == 0 || Kurz.compare(Kurz.size() - 3, 3, "_02") == 0) && Kurz.compare(0, 5, "spine") != 0 && Kurz.compare(0, 4, "neck") != 0)
			{
				std::string Naechster = Kurz; ++Naechster.back(); if (Richtung(Naechster + Seite, A1, B1)) Lage = calloway::griff::Von(A1, B1);
			}
			else if (Kurz.size() > 3 && Kurz.compare(Kurz.size() - 3, 3, "_03") == 0) { Quelle[I] = -1; continue; } // Fingerspitzen folgen dem Glied davor
			Fest[I] = Zurueck(Puppe[static_cast<size_t>(S)].Dreh) * Lage * Z[I].Dreh;
		}
		Huefte = Find(F, "pelvis"); HuefteP = Find(P, "pelvis"); Sohle[0] = Find(F, "foot_l"); Sohle[1] = Find(F, "foot_r"); SohleP[0] = Find(P, "foot_l"); SohleP[1] = Find(P, "foot_r");
		if (Huefte < 0 || HuefteP < 0 || Sohle[0] < 0 || Sohle[1] < 0 || SohleP[0] < 0 || SohleP[1] < 0) return false;
		for (int I = 0; I < 2; ++I) SohleHoch[I] = Puppe[static_cast<size_t>(SohleP[I])].Ort.Z;
		const double H = Puppe[static_cast<size_t>(HuefteP)].Ort.Z; Mass = H > 1. ? Z[static_cast<size_t>(Huefte)].Ort.Z / H : 1.; return true;
	}
	/** So viel weiter vorn als bei Lucian ist die Brust dieser Figur, in cm (griff::Brustmass). Haende und Arme bleiben davor. */
	double Busen = 0;
	bool Haltbar() const { for (const int N : Nr) if (N < 0) return false; return true; }
	int Knochen(EKnochen K) const { return Nr[K]; }

	/** true: Die Puppe steht genau in ihrer Grundhaltung, ihre Bewegungen laufen also nicht. Beim Atmen und Gehen trifft sie die nie. */
	template <class TDreh> bool Starr(TDreh DrehVon) const { for (const FStill& X : Still) { const Q A = DrehVon(X.Nr); if (std::abs(A.X * X.Dreh.X + A.Y * X.Dreh.Y + A.Z * X.Dreh.Z + A.W * X.Dreh.W) < .99999) return false; } return !Still.empty(); }
	/** Die eigene Grundhaltung, ganz ohne Puppe. */
	void Grundstellung() { for (size_t I = 0; I < Z.size(); ++I) { Orte[I] = Z[I].Ort; Drehs[I] = Z[I].Dreh; } }
	/** Lage der Puppe je Bild: Ort(I) und Dreh(I) im Raum der Figur. bStand: Die Fuesse suchen den Boden, im Liegen nicht. */
	template <class TOrt, class TDreh> void Rechne(TOrt OrtVon, TDreh DrehVon, bool bStand = true)
	{
		for (size_t I = 0; I < Z.size(); ++I)
		{
			const int E = Z[I].Eltern; const Q Mit = E < 0 ? Q{} : Drehs[static_cast<size_t>(E)] * Zurueck(Z[static_cast<size_t>(E)].Dreh);
			Drehs[I] = Quelle[I] < 0 ? Mit * Z[I].Dreh : Eben(DrehVon(Quelle[I]) * Fest[I]);
			Orte[I] = E < 0 ? Z[I].Ort : Orte[static_cast<size_t>(E)] + Dreh(Mit, Z[I].Ort - Z[static_cast<size_t>(E)].Ort);
			if (static_cast<int>(I) == Huefte) Orte[I] = OrtVon(HuefteP) * Mass;
		}
		if (!bStand) return;
		// Der Fuss, der bei der Puppe steht, steht auch hier: sonst schweben kleine und versinken grosse Figuren
		double Summe = 0, Gewicht = 0;
		for (int I = 0; I < 2; ++I)
		{
			const double Hoch = OrtVon(SohleP[I]).Z - SohleHoch[I], W = std::exp(-std::max(0., Hoch) / 3.); const size_t F = static_cast<size_t>(Sohle[I]);
			Summe += W * (Z[F].Ort.Z + Hoch - Orte[F].Z); Gewicht += W;
		}
		if (Gewicht > 1e-6) { const double H = std::clamp(Summe / Gewicht, -9., 9.); for (size_t I = 0; I < Z.size(); ++I) if (Z[I].Eltern >= 0) Orte[I].Z += H; }
	}
	/** Wohin das letzte Glied gerade zeigt. Fingerspitzen haben keinen eigenen Knochen, in der Grundhaltung liegen sie in der Verlaengerung des Glieds davor. */
	V Spitze(EKnochen Davor, EKnochen K) const { const size_t A = static_cast<size_t>(Nr[Davor]), B = static_cast<size_t>(Nr[K]); return Eins(Dreh(Drehs[B] * Zurueck(Z[B].Dreh), Z[B].Ort - Z[A].Ort)); }
	V Ort(EKnochen K) const { return Orte[static_cast<size_t>(Nr[K])]; }
	/** Dreht den Knochen samt allem, was daran haengt. */
	void Drehe(EKnochen K, Q R) { DreheNr(Nr[K], R); }
	void DreheNr(int Nummer, Q R)
	{
		const size_t N = static_cast<size_t>(Nummer); const V M = Orte[N]; Drin.assign(Z.size(), false); Drin[N] = true;
		for (size_t I = N; I < Z.size(); ++I) { if (Z[I].Eltern >= 0 && Drin[static_cast<size_t>(Z[I].Eltern)]) Drin[I] = true; if (Drin[I]) { Orte[I] = M + Dreh(R, Orte[I] - M); Drehs[I] = Eben(R * Drehs[I]); } }
	}
	/** Verschiebt einen Knochen ohne Kinder, fuer Lippen und Brauen. */
	void SchiebeNr(int Nummer, V Weg) { Orte[static_cast<size_t>(Nummer)] = Orte[static_cast<size_t>(Nummer)] + Weg; }
	/** Knochen in der Handflaeche: 0 Ring, 1 kleiner Finger. -1, wenn die Figur noch keine hat. */
	int Teller(bool bRechts, int Welcher) const { return Flaeche[(bRechts ? 0 : 2) + Welcher]; }
	/** Nummer eines Knochens nach Namen, -1: gibt es nicht. */
	int Suche(const char* Name) const { for (size_t I = 0; I < Z.size(); ++I) if (Z[I].Name == Name) return static_cast<int>(I); return -1; }
	/** Drehung eines Knochens gegenueber der Grundhaltung. */
	Q Seit(EKnochen K) const { const size_t N = static_cast<size_t>(Nr[K]); return Drehs[N] * Zurueck(Z[N].Dreh); }
	/** Dieser Knochen und alles, was daran haengt. */
	void Ast(EKnochen K, std::vector<bool>& Drin1) const { Drin1.resize(Z.size(), false); const size_t N = static_cast<size_t>(Nr[K]); Drin1[N] = true; for (size_t I = N + 1; I < Z.size(); ++I) if (Z[I].Eltern >= 0 && Drin1[static_cast<size_t>(Z[I].Eltern)]) Drin1[I] = true; }
	/**
	 * Ein Koerper hat Gewicht: Kein Gelenk springt in einem Bild an eine andere Stelle. Bewegt sich eins weiter, als sein bisheriges Tempo hergibt, bleibt es, wo es war, und der Unterschied klingt in rund einer Fuenftelsekunde aus.
	 * Normale Bewegung bleibt unveraendert. Nur: welche Knochen, leer = alle. Menge 0: nur mitschreiben, nichts aendern. bLaeuft: Wer schon gleichmaessig laeuft, dessen Beine duerfen so schnell schwingen, wie sie wollen, nur ein alter Unterschied klingt noch aus.
	 */
	void Beruhige(FRuhe& R, double Sekunden, double Menge = 1., const std::vector<bool>& Nur = {}, bool bLaeuft = false)
	{
		if (R.Teile.size() != Z.size()) { R.Teile.assign(Z.size(), {}); R.bDa = false; }
		const bool bNeu = !R.bDa || Sekunden <= 0 || Sekunden > .15; const double Nachsicht = R.bErst && !bNeu ? 1. : 0.; R.bErst = bNeu; R.bDa = true; const double Aus = std::exp(-Sekunden / .075), Frei = .055 + 7. * Sekunden + .35 * Nachsicht; // rund 3 Grad, dazu 400 Grad je Sekunde. Beim zweiten Bild ist noch kein Tempo bekannt, da zaehlt nur ein grober Sprung.
		const std::vector<V> O0 = Orte; const std::vector<Q> D0 = Drehs;
		for (size_t I = 0; I < Z.size(); ++I)
		{
			if (Z[I].Eltern < 0) continue;
			const size_t E = static_cast<size_t>(Z[I].Eltern); const Q Heim = Zurueck(D0[E]), Lokal = Eben(Heim * D0[I]); V Weg = Dreh(Heim, O0[I] - O0[E]); Q Neu = Lokal; FRuhe::FTeil& T = R.Teile[I];
			if (static_cast<int>(I) == Huefte && (Nur.empty() || Nur[I]))
			{	// Das Becken darf sich als Einziges auch verschieben
				if (bNeu) { R.HueftRest = {}; R.HueftTempo = {}; }
				else
				{
					const V Schritt = O0[I] - R.Hueft; R.HueftRest = R.HueftRest * Aus; if (!bLaeuft && Lang(Schritt - R.HueftTempo * Sekunden) > 1. + 110. * Sekunden + 8. * Nachsicht) { R.HueftRest = R.HueftRest - Schritt; ++R.Spruenge; } R.HueftTempo = Schritt * (1 / Sekunden);
				}
				R.Hueft = O0[I]; Weg = Dreh(Heim, O0[I] + R.HueftRest * Menge - O0[E]);
			}
			if (Nur.empty() || Nur[I])
			{
				if (bNeu) { T.Rest = {}; T.Tempo = {}; }
				else
				{
					const V Schritt = Drehweg(Lokal * Zurueck(T.Alt)); T.Rest = Anteil(T.Rest, Aus);
					if (!bLaeuft && Lang(Schritt - T.Tempo * Sekunden) > Frei) { T.Rest = Eben(T.Raus * Zurueck(Lokal)); ++R.Spruenge; } T.Tempo = Schritt * (1 / Sekunden); // auch nach einem Sprung: Sonst gilt beim Rennen jedes weitere Bild als Sprung, und der Unterschenkel bleibt haengen
				}
				T.Alt = Lokal; T.Raus = Eben(T.Rest * Lokal); Neu = Eben(Anteil(T.Rest, Menge) * Lokal);
			}
			Drehs[I] = Eben(Drehs[E] * Neu); Orte[I] = Orte[E] + Dreh(Drehs[E], Weg);
		}
	}
	/** Verschiebt die ganze Figur ohne die Wurzel. */
	void Schiebe(V Weg) { for (size_t I = 0; I < Z.size(); ++I) if (Z[I].Eltern >= 0) Orte[I] = Orte[I] + Weg; }
	const std::vector<FKnochen>& Grund() const { return Z; }

private:
	struct FStill { int Nr; Q Dreh; }; std::vector<FStill> Still; std::vector<FKnochen> Z; std::vector<int> Quelle; std::vector<Q> Fest; std::vector<bool> Drin;
	int Nr[Anzahl]{}, Flaeche[4]{-1, -1, -1, -1}, Huefte = -1, HuefteP = -1, Sohle[2]{-1, -1}, SohleP[2]{-1, -1}; double SohleHoch[2]{}, Mass = 1.;
	static V Drehweg(Q A) { if (A.W < 0) A = {-A.X, -A.Y, -A.Z, -A.W}; const V B{A.X, A.Y, A.Z}; const double L = Lang(B); return L < 1e-9 ? V{} : B * (2 * std::atan2(L, A.W) / L); }
	static Q Eben(Q A) { const double L = std::sqrt(A.X * A.X + A.Y * A.Y + A.Z * A.Z + A.W * A.W); return L > 1e-9 ? Q{A.X / L, A.Y / L, A.Z / L, A.W / L} : Q{}; }
	static std::string Klein(std::string S) { for (char& C : S) if (C >= 'A' && C <= 'Z') C = static_cast<char>(C + 32); return S; }
};
}
