// Prueft die Stadt aus einem Guss: Strassennetz, Platte, Bloecke, Haeuser, Adressen und den Uebergang ins Gelaende. Ohne Unreal.
#include "CallowayBecken.h"
#include "CallowayBruecke.h"
#include "CallowayFluss.h"
#include "CallowayLage.h"
#include "CallowayLand.h"
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace calloway;
static int GChecks = 0;
#define PRUEFE(X) do { ++GChecks; if (!(X)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #X); std::exit(1); } } while (0)
#define PRUEFE_BEI(Wahr, Ort_) do { ++GChecks; if (!(Wahr)) { std::printf("FEHLER Zeile %d: %s bei %.1f %.1f\n", __LINE__, #Wahr, static_cast<double>((Ort_).X), static_cast<double>((Ort_).Y)); std::exit(1); } } while (0)
static float Weit(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

/** Jede Strasse hat eine Laenge, jeder Knoten haengt an allen anderen, auch fuer Wagen. */
static void Strassennetz()
{
	const std::vector<netz::FStrasse>& G = netz::Strassen(); const std::vector<netz::FKnoten>& K = netz::Knoten(); PRUEFE(G.size() > 900 && K.size() > 600);
	for (const netz::FStrasse& S : G) { PRUEFE(S.Lang() > 1.5f && S.P.size() == S.S.size() && S.A != S.B && S.Halb > .8f); PRUEFE(Weit(S.P.front(), K[static_cast<size_t>(S.A)].P) < .3f && Weit(S.P.back(), K[static_cast<size_t>(S.B)].P) < .3f); }
	for (const bool bAuto : {false, true})
	{
		std::vector<char> Da(K.size(), 0); size_t Start = 0; const auto Darf = [&](int I) { return !bAuto || fluss::Faehrt(G[static_cast<size_t>(I)]); }; const auto Zaehlt = [&](size_t I) { for (const int A : K[I].Arme) if (Darf(A)) return true; return false; };
		while (!Zaehlt(Start)) ++Start;
		std::vector<int> Stapel{static_cast<int>(Start)}; Da[Start] = 1; while (!Stapel.empty()) { const int I = Stapel.back(); Stapel.pop_back(); for (const int A : K[static_cast<size_t>(I)].Arme) if (Darf(A)) { const netz::FStrasse& S = G[static_cast<size_t>(A)]; const int N = S.A == I ? S.B : S.A; if (!Da[static_cast<size_t>(N)]) { Da[static_cast<size_t>(N)] = 1; Stapel.push_back(N); } } }
		for (size_t I = 0; I < K.size(); ++I) PRUEFE_BEI(Da[I] || !Zaehlt(I), K[I].P);
	}
	// Kein Schachbrett: Kreuzungen und Richtungen sind bunt gemischt
	int Krumm = 0, Winkel[18] = {}; for (const netz::FStrasse& S : G) { if (S.Lang() > Weit(S.P.front(), S.P.back()) * 1.004f) ++Krumm; const float A = std::atan2(S.P.back().Y - S.P.front().Y, S.P.back().X - S.P.front().X) * 57.29578f; ++Winkel[static_cast<int>(std::fmod(A + 360.f, 180.f) / 10.f) % 18]; }
	PRUEFE(Krumm > static_cast<int>(G.size()) / 4); for (const int W : Winkel) PRUEFE(W > static_cast<int>(G.size()) / 60 && W < static_cast<int>(G.size()) / 6);
}
/** Unter jeder Strasse liegt die Platte, kein Block ragt auf die Fahrbahn, kein Haus steht darauf oder im Wasser. */
static void Boden()
{
	const auto Eben = [](const netz::FBoden& B) { PRUEFE(B.Ecken.size() % 3 == 0); for (const int I : B.Ecken) PRUEFE(I >= 0 && static_cast<size_t>(I) < B.P.size()); }; Eben(netz::Platte()); for (const netz::FBoden& B : netz::Belag()) Eben(B);
	PRUEFE(netz::Belag().size() == netz::Bloecke().size() * 2);
	for (const netz::FStrasse& S : netz::Strassen()) for (float A = 0.f; A <= S.Lang(); A += 3.f) for (const float Q : {-.9f, 0.f, .9f})
	{
		const netz::FStelle B = netz::Bei(S, A); const FPoint P{B.P.X - B.V.Y * S.Halb * Q, B.P.Y + B.V.X * S.Halb * Q}; float H = 0.f; const bool bBruecke = bruecke::Boden(P, H); ring::FAuf Auf; const bool bBahn = ring::Finde(P, 1.f, Auf);
		if (!bBruecke && !bBahn) PRUEFE_BEI(netz::AufPlatte(P), P);
		if (std::fabs(Q) < .5f) PRUEFE_BEI(!netz::AufBelag(P) && !netz::ImKanal(P) && AnLand(P), P);
	}
	int Haeuser = 0; for (const netz::FHaus& H : netz::Haeuser())
	{
		++Haeuser; const float A = H.Dreh / 57.29578f, C = std::cos(A), S = std::sin(A); for (const float X : {-.5f, 0.f, .5f}) for (const float Y : {-.5f, 0.f, .5f})
		{
			const FPoint P{H.Ort.X + C * X * H.W - S * Y * H.D, H.Ort.Y + S * X * H.W + C * Y * H.D}; PRUEFE_BEI(AnLand(P) && !netz::ImKanal(P) && netz::AufPlatte(P), P); const netz::FNah N = netz::Nah(P, 30.f); if (N.Strasse >= 0) PRUEFE_BEI(N.Weit > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb - .1f, P);
			ring::FAuf Auf; PRUEFE_BEI(!ring::Finde(P, 90.f, Auf), P);
		}
	}
	PRUEFE(Haeuser > 6000);
}
/** Nirgends ein Loch: Wo Land ist, liegt die Platte oder gezeichnetes Gelaende. Unter der Platte schaut kein Gras heraus, und an ihrem Rand gibt es keine tiefe Stufe. */
static void Uebergang()
{
	const land::FGitter& G = land::Gitter(); int Platte = 0, Wiese = 0, Rand = 0; float Stufe = 0.f; for (float Y = -2100.f; Y < 2500.f; Y += 2.3f) for (float X = -2350.f; X < 2450.f; X += 2.3f)
	{
		const FPoint P{X, Y}; if (!AnLand(P) || netz::ImKanal(P)) continue;
		const bool bPlatte = netz::AufPlatte(P), bDa = land::Zeigt(static_cast<int>(std::floor((X - G.X0) / land::kZelle)), static_cast<int>(std::floor((Y - G.Y0) / land::kZelle))); float H = 0.f; const bool bHoch = land::Boden(P, H);
		if (bPlatte) { ++Platte; if (bDa && bHoch) PRUEFE_BEI(H < 0.f, P); continue; }
		++Wiese; if (!bDa) { bool bNah = false; for (const float D : {-1.2f, 1.2f}) bNah |= netz::AufPlatte({X + D, Y}) || netz::AufPlatte({X, Y + D}) || !AnLand({X + D, Y}) || !AnLand({X, Y + D}) || netz::ImKanal({X + D, Y}) || netz::ImKanal({X, Y + D}); PRUEFE_BEI(bNah, P); continue; }
		PRUEFE_BEI(bHoch, P); for (const float D : {-1.2f, 1.2f}) if (netz::AufPlatte({X + D, Y}) || netz::AufPlatte({X, Y + D})) { ++Rand; Stufe = std::max(Stufe, std::fabs(H)); PRUEFE_BEI(H > -2.6f && H < .5f, P); }
	}
	PRUEFE(Platte > 500000 && Wiese > 100000 && Rand > 1000); std::printf("Platte %d, Gelaende %d, Rand %d, groesste Stufe %.2f m\n", Platte, Wiese, Rand, Stufe);
}
/** Vor jeder Tuer kann man stehen, auch dort, wo Lucian nach einer Fahrt aussteigt, und von jeder fuehrt ein Weg zu jeder anderen. */
static void Tueren()
{
	std::vector<FPoint> Alle; const auto Tuer = [&](FPoint P)
	{
		const FLage L = Lage(P); PRUEFE_BEI(netz::Frei(L.Ort, .3f), L.Ort); Alle.push_back(L.Ort); const float A = L.Dreh / 57.29578f;
		for (const float X : {-23.f, -15.f, -2.75f, 0.f, 7.8f, 9.f, 15.f, 23.f}) { const FPoint Q{L.Ort.X + std::cos(A) * X, L.Ort.Y + std::sin(A) * X}, F = netz::Freistelle(Q); PRUEFE_BEI(netz::Frei(F, .8f), Q); PRUEFE_BEI(Weit(F, Q) < 14.f, Q); }
		const netz::FNah N = netz::Nah(L.Ort, 400.f, true); PRUEFE_BEI(N.Strasse >= 0 && N.Weit < 60.f, L.Ort); // Parkplatz in der Naehe
		const netz::FStrasse& S = netz::Strassen()[static_cast<size_t>(N.Strasse)]; const float R = std::min(14.f, S.Lang() * .5f), Reihe = netz::Parkreihe(S), Q0 = (N.Q >= 0.f ? 1.f : -1.f) * (Reihe > 0.f ? Reihe : std::max(S.Halb - 1.1f, 0.f)); const netz::FStelle B = netz::Bei(S, std::clamp(N.S, R, S.Lang() - R));
		for (const float X : {-2.f, 0.f, 2.f}) { const FPoint W{B.P.X - B.V.Y * Q0 + B.V.X * X, B.P.Y + B.V.X * Q0 + B.V.Y * X}; PRUEFE_BEI(netz::Frei(W, .7f), W); }
	};
	for (int I = 0; I < kLocations; ++I) Tuer(Doorstep(I));
	for (size_t I = 0; I < Shops().size(); ++I) Tuer(ShopDoor(static_cast<int>(I)));
	for (size_t I = 0; I < Hideouts().size(); ++I) Tuer(HideoutDoor(static_cast<int>(I)));
	for (size_t I = 0; I < Estates().size(); ++I) Tuer(EstateDoor(static_cast<int>(I)));
	for (const FPoint& P : Alle) { const netz::FWeg W = netz::Weg(Alle[0], P); PRUEFE_BEI(!W.P.empty() && W.Meter < 9000.f, P); }
	// Wo ein Grundstueck ueber die Platte hinausragt, liegt ein Sockel darunter: knapp unter der Platte, nie im Freien ueber dem Gehweg
	int Offen = 0; const std::vector<FTeil>& So = netz::Sockel(); for (const netz::FAdresse& A : netz::Adressen()) for (float X = -A.Breite * .5f; X <= A.Breite * .5f; X += 1.f) for (float Y = -2.f; Y <= A.Vorplatz + A.Tiefe; Y += 1.f)
	{
		const float W = A.Dreh / 57.29578f; const FPoint P{A.Front.X + std::cos(W) * X - std::sin(W) * Y, A.Front.Y + std::sin(W) * X + std::cos(W) * Y}; if (netz::AufPlatte(P)) continue;
		++Offen; bool bDa = false; for (const FTeil& T : So) { const float B = T.Dreh / 57.29578f, DX = P.X * 100.f - T.X, DY = P.Y * 100.f - T.Y; bDa |= std::fabs(DX * std::cos(B) + DY * std::sin(B)) <= T.W * .5f && std::fabs(DY * std::cos(B) - DX * std::sin(B)) <= T.D * .5f && T.Z + T.H < 0.f && T.Z + T.H > -2.f; } PRUEFE_BEI(bDa, P);
	}
	std::printf("%zu Tueren, %zu Sockel, %d Stellen neben der Platte\n", Alle.size(), So.size(), Offen);
}
int main() { Strassennetz(); Boden(); Uebergang(); Tueren(); std::printf("OK (netz): %d Pruefungen\n", GChecks); }
