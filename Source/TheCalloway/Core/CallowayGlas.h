// Autoglas ohne Unreal: Wo geht ein Schuss durch welche Scheibe, wann reisst sie, wann faellt sie heraus.
// Wie in echt: Front und Heck halten lange zusammen und bekommen ein Spinnennetz, Seitenscheiben zerspringen in Kruemel.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace calloway::glas
{
	struct FP { double X = 0, Y = 0, Z = 0; };
	/** Mitte M und halbe Ausdehnung H in cm im Wagen: x vorn, y rechts, z oben ab Boden. Art: 0 vorn, 1 hinten, 2 links, 3 rechts. */
	struct FScheibe { const char* Fach; int Art; bool bTuer; double MX, MY, MZ, HX, HY, HZ; };
	/** Vorderes Fenster rechts: Es steckt in der Beifahrertuer. bTuer meint immer die Fahrertuer. */
	inline bool RechteTuer(const FScheibe& S) { return std::string("ScheibeRechts") == S.Fach; }
	struct FWagenmass
	{
		const char* Name; double Laenge, Breite, Hoehe, Vorn, Hinten, Spur;
		double AngelX, AngelY, AngelZ, SitzX, SitzY, SitzZ, BeiX, BeiY, BeiZ, LenkX, LenkY, LenkZ;
		std::vector<FScheibe> Scheiben;
		/** Neigung der Lehne in Grad, Wagenboden im Fussraum und Innenhimmel ueber dem Kopf in cm ueber der Strasse. */
		double Lehne = 9., Boden = 26., Himmel = 150.;
		double GriffX = 0., GriffY = 0., GriffZ = 0.; // Mitte des Tuergriffs aussen, 0 = unbekannt
		double Wand[7] = {}; // Innenseite der Fahrertuer, wo die Hand sie zuzieht: Abstand von der Wagenmitte in 65, 75 ... 125 cm Hoehe, 0 = unbekannt
	};
	/** Wie weit die Tuer aufgeht, in Grad. Lang: von der Angel bis zum Griff in cm. Lange Tueren gehen weniger weit auf, sonst kommt im Sitzen keine Hand mehr hin. */
	inline double Tuerwinkel(double Lang) { return std::clamp(60. * 92. / std::max(Lang, 1.), 42., 60.); }
	/** Masse aller Wagen, erzeugt von Tools/autos_bauen.py. */
	inline const std::vector<FWagenmass>& Wagen()
	{
		static const std::vector<FWagenmass> Alle = {
#include "WagenData.inl"
		};
		return Alle;
	}
	inline const FWagenmass* Finde(const std::string& Name) { for (const FWagenmass& W : Wagen()) if (Name == W.Name) return &W; return nullptr; }
	/** Ein Schuss von A nach B. Teil 0 bis 1 auf dem Weg, unter 0: vorbei. Die Scheibe steht schraeg, unten weiter aussen als oben. */
	inline double Trifft(const FScheibe& S, const FP& A, const FP& B)
	{
		const FP N = S.Art == 0 ? FP{S.HZ, 0, S.HX} : S.Art == 1 ? FP{-S.HZ, 0, S.HX} : S.Art == 2 ? FP{0, -S.HZ, S.HY} : FP{0, S.HZ, S.HY};
		const FP D{B.X - A.X, B.Y - A.Y, B.Z - A.Z}; const double Quer = N.X * D.X + N.Y * D.Y + N.Z * D.Z; if (std::abs(Quer) < 1e-6) return -1;
		const double T = (N.X * (S.MX - A.X) + N.Y * (S.MY - A.Y) + N.Z * (S.MZ - A.Z)) / Quer; if (T < 0 || T > 1) return -1;
		const FP P{A.X + D.X * T, A.Y + D.Y * T, A.Z + D.Z * T}; constexpr double Rand = 1.5;
		return std::abs(P.X - S.MX) <= S.HX + Rand && std::abs(P.Y - S.MY) <= S.HY + Rand && std::abs(P.Z - S.MZ) <= S.HZ + Rand ? T : -1;
	}
	/** Trifft der Schuss das Blech unter den Scheiben? Kasten von Tuerunterkante bis Guertellinie, Ergebnis wie Trifft. */
	inline double Blech(double HalbL, double HalbB, const FP& A, const FP& B, double Unten = 18, double Oben = 88)
	{
		double Von = 0, Bis = 1; const double Start[3] = {A.X, A.Y, A.Z}, Ziel[3] = {B.X, B.Y, B.Z}, Min[3] = {-HalbL, -HalbB, Unten}, Max[3] = {HalbL, HalbB, Oben};
		for (int I = 0; I < 3; ++I)
		{
			const double D = Ziel[I] - Start[I]; if (std::abs(D) < 1e-9) { if (Start[I] < Min[I] || Start[I] > Max[I]) return -1; continue; }
			double E = (Min[I] - Start[I]) / D, F = (Max[I] - Start[I]) / D; if (E > F) std::swap(E, F); Von = std::max(Von, E); Bis = std::min(Bis, F); if (Von > Bis) return -1;
		}
		return Von;
	}
	/** Trifft der Schuss durchs Fenster, wer am Steuer sitzt? Kopf und Schultern ueber der Tuerkante, so zurueckgelehnt wie der Sitz. Ergebnis wie Trifft. */
	inline double Fahrer(const FWagenmass& M, const FP& A, const FP& B)
	{
		const double Weit = std::clamp((M.Himmel - 2. - M.SitzZ) / 93., .5, 1.), Neig = std::max(M.Lehne / 57.2958, std::acos(Weit)); double Kante = 88.; for (const FScheibe& S : M.Scheiben) if (S.bTuer) Kante = S.MZ - S.HZ;
		double Best = -1;
		for (int I = 0; I <= 6; ++I)
		{	// Kugeln vom Brustbein bis zum Scheitel
			const double H = 38. + I * 7.5, R = I < 3 ? 17. : 12.5; const FP K{M.SitzX - H * std::sin(Neig), M.SitzY, M.SitzZ + H * std::cos(Neig)}, D{B.X - A.X, B.Y - A.Y, B.Z - A.Z}; const double DD = D.X * D.X + D.Y * D.Y + D.Z * D.Z; if (DD < 1e-6) return -1;
			const double T = std::clamp(((K.X - A.X) * D.X + (K.Y - A.Y) * D.Y + (K.Z - A.Z) * D.Z) / DD, 0., 1.), X = A.X + D.X * T - K.X, Y = A.Y + D.Y * T - K.Y, Z = A.Z + D.Z * T - K.Z;
			if (X * X + Y * Y + Z * Z < R * R && A.Z + D.Z * T > Kante - 2. && (Best < 0 || T < Best)) Best = T;
		}
		return Best;
	}
	/** Zustand einer Scheibe. */
	struct FZustand
	{
		static constexpr int Hoechstens = 6;
		std::vector<FP> Loecher; double Last = 0; bool bWeg = false;
		/** Wucht 1 = ein Schuss. true: gerade herausgefallen. */
		bool Treffer(int Art, const FP& Wo, double Wucht = 1)
		{
			if (bWeg) return false;
			if (static_cast<int>(Loecher.size()) >= Hoechstens) Loecher.erase(Loecher.begin());
			Loecher.push_back(Wo); Last += Wucht; bWeg = Last >= (Art < 2 ? 7. : 2.); return bWeg;
		}
	};
	/** Welche Scheiben ein Aufprall trifft. Ort in cm im Wagen, Wucht in cm/s wie in CallowayFahrt. Ergebnis: Last fuer Treffer(), 0 = haelt. */
	inline double Aufprall(const FScheibe& S, double OrtX, double OrtY, double HalbL, double Wucht)
	{
		if (Wucht < 550) return 0;
		const bool bVorn = OrtX > HalbL * .55, bHeck = OrtX < -HalbL * .55; const double Stark = (Wucht - 550) / 450;
		if (S.Art == 0) return bVorn ? 1 + Stark * 2 : Wucht > 1100 ? 1 : 0;
		if (S.Art == 1) return bHeck ? 1 + Stark * 3 : 0;
		const bool bSeite = (S.Art == 2) == (OrtY < 0); if (!bSeite) return 0;
		return std::abs(OrtX - S.MX) < 95 && std::abs(OrtY) > 60 ? 1 + Stark * 2 : 0;
	}
}
