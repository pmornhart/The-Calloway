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
static double D(float V) { return static_cast<double>(V); }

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
/** Container, Kisten, Poller, Kutter und Baenke am Kai: an Land oder auf dem Wasser, wie es sich gehoert, nie auf der Fahrbahn, in einem Haus, ineinander oder vor einer Tuer. */
static void Hafen()
{
	std::vector<FPoint> Tuer; for (int I = 0; I < kLocations; ++I) { Tuer.push_back(Lage(Doorstep(I)).Ort); Tuer.push_back(Lage(Haustuer(I)).Ort); } for (size_t I = 0; I < Shops().size(); ++I) Tuer.push_back(Lage(ShopDoor(static_cast<int>(I))).Ort);
	int Zahl[7] = {}, Lagen = 0; const std::vector<netz::FHafengut>& Alle = netz::Hafengut(); for (size_t Nr = 0; Nr < Alle.size(); ++Nr)
	{
		const netz::FHafengut& G = Alle[Nr]; PRUEFE_BEI(G.Art >= 0 && G.Art < 7 && G.Lagen >= 1 && G.Lagen <= 3 && (G.Art < 3 || G.Lagen == 1), G.P); ++Zahl[G.Art]; Lagen += G.Art < 3 ? G.Lagen : 0;
		const float A = G.Dreh / 57.29578f, C = std::cos(A), S = std::sin(A); for (const float X : {-.5f, 0.f, .5f}) for (const float Y : {-.5f, 0.f, .5f})
		{
			const FPoint P{G.P.X + C * X * G.Lang - S * Y * G.Breit, G.P.Y + S * X * G.Lang + C * Y * G.Breit}; ring::FAuf Auf;
			if (G.Art == 5) { PRUEFE_BEI(!AnLand(P) && Uferweit(P) > -9.f, P); continue; } // laengsseits am Kai
			PRUEFE_BEI(AnLand(P) && !netz::ImKanal(P), P); PRUEFE_BEI(!ring::Finde(P, 1.f, Auf), P); const netz::FNah N = netz::Nah(P, 30.f); if (N.Strasse >= 0) PRUEFE_BEI(N.Weit > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb + .2f, P);
		}
		for (const FPoint& T : Tuer) PRUEFE_BEI(Weit(T, G.P) > (G.Art < 3 ? 7.f : 3.f), G.P);
		if (G.Art < 3) for (size_t J = 0; J < Nr; ++J) if (Alle[J].Art < 3) PRUEFE_BEI(Weit(Alle[J].P, G.P) > 2.44f, G.P);
	}
	for (const int Z : Zahl) PRUEFE(Z > 20);
	std::printf("Hafen: %d Container in %d Stapeln, %d Kisten, %d Poller, %d Kutter, %d Baenke\n", Lagen, Zahl[0] + Zahl[1] + Zahl[2], Zahl[3], Zahl[4], Zahl[5], Zahl[6]);
	// Wo Leute beisammenstehen, ist Platz fuer alle, und die meisten Laeden haben welche
	int Kai = 0; const std::vector<fluss::FTreff>& Tr = fluss::Treffs(); for (const fluss::FTreff& T : Tr)
	{
		Kai += T.bHafen; for (int I = 0; I < 8; ++I) { const float A = .7853982f * static_cast<float>(I); const FPoint P{T.P.X + std::cos(A) * fluss::kTreffRund, T.P.Y + std::sin(A) * fluss::kTreffRund}; PRUEFE_BEI(netz::Frei(P, .4f), P); const netz::FNah N = netz::Nah(P, 30.f); if (N.Strasse >= 0) PRUEFE_BEI(N.Weit > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb, P); for (const FPoint& D : Tuer) PRUEFE_BEI(Weit(D, P) > 1.4f, P); }
	}
	int Voll = 0; for (size_t I = 0; I < Shops().size(); ++I) { const FPoint D = Lage(ShopDoor(static_cast<int>(I))).Ort; bool bDa = false; for (const fluss::FTreff& T : Tr) bDa |= Weit(T.P, D) < 16.f; Voll += bDa; }
	std::printf("Treffs: %zu, davon %d am Kai, vor %d von %zu Laeden\n", Tr.size(), Kai, Voll, Shops().size()); PRUEFE(Voll * 10 >= static_cast<int>(Shops().size()) * 8 && Kai >= 10);
}
/** Keine leeren Flaechen: Nirgends auf der Stadtplatte bleibt eine Stelle uebrig, an der im Umkreis von 11 Metern nichts ist, ausser sie ist winzig. Baeume allein zaehlen nicht. */
static void Leere()
{
	constexpr float kSchritt = 2.5f, kWeit = 11.f; constexpr int kB = 1960, kH = 1900; constexpr float kX0 = -2450.f, kY0 = -2250.f; std::vector<char> Voll(static_cast<size_t>(kB * kH), 0), Hof(static_cast<size_t>(kB * kH), 0);
	const auto Ort = [](int X, int Y) { return FPoint{kX0 + kSchritt * (static_cast<float>(X) + .5f), kY0 + kSchritt * (static_cast<float>(Y) + .5f)}; };
	const auto Male = [&](FPoint M, float Dreh, float W, float D) // alles bis kWeit rund um ein Rechteck
	{
		const float A = Dreh / 57.29578f, C = std::cos(A), S = std::sin(A), R = std::hypot(W, D) * .5f + kWeit;
		for (int Y = std::max(0, static_cast<int>((M.Y - R - kY0) / kSchritt)); Y <= std::min(kH - 1, static_cast<int>((M.Y + R - kY0) / kSchritt)); ++Y) for (int X = std::max(0, static_cast<int>((M.X - R - kX0) / kSchritt)); X <= std::min(kB - 1, static_cast<int>((M.X + R - kX0) / kSchritt)); ++X)
		{
			const FPoint P = Ort(X, Y); const float DX = P.X - M.X, DY = P.Y - M.Y, U = std::max(0.f, std::fabs(DX * C + DY * S) - W * .5f), V = std::max(0.f, std::fabs(DY * C - DX * S) - D * .5f); if (U * U + V * V <= kWeit * kWeit) Voll[static_cast<size_t>(X + Y * kB)] = 1;
		}
	};
	const auto Linie = [&](const std::vector<FPoint>& P, float Halb, bool bZu) { for (size_t I = bZu ? 0 : 1; I < P.size(); ++I) { const FPoint A = P[I ? I - 1 : P.size() - 1], B = P[I]; Male({(A.X + B.X) * .5f, (A.Y + B.Y) * .5f}, std::atan2(B.Y - A.Y, B.X - A.X) * 57.29578f, Weit(A, B), Halb * 2.f); } };
	for (const netz::FHaus& H : netz::Haeuser()) Male(H.Ort, H.Dreh, H.W, H.D);
	for (const netz::FAdresse& A : netz::Adressen()) { const netz::FHaus H = netz::Ortshaus(A); Male(H.Ort, H.Dreh, H.W, H.D); Linie(std::vector<FPoint>{A.Front, H.Ort}, 2.f, false); }
	for (const netz::FStrasse& G : netz::Strassen()) Linie(G.P, G.Halb + G.Weg, false);
	for (const netz::FParkweg& W : netz::Parkwege()) Linie(W.P, W.Halb, false);
	for (const std::vector<FPoint>& K : netz::Kanaele()) Linie(K, .5f, true);
	for (const netz::FFuellung& F : netz::Fuellungen()) Male(F.P, F.Dreh, F.Lang, F.Breit);
	for (const netz::FHafengut& G : netz::Hafengut()) Male(G.P, G.Dreh, G.Lang, G.Breit);
	for (const FTeil& T : Hafenbauten()) Male({T.X * .01f, T.Y * .01f}, T.Dreh, T.W * .01f, T.D * .01f); // Lagerhaeuser und Kraene auf den Piers
	for (const netz::FBlock& B : netz::Bloecke()) if (B.Art == netz::EBlockart::Rondell) { FPoint M{0.f, 0.f}; for (const FPoint& P : B.Ringe[0]) { M.X += P.X / static_cast<float>(B.Ringe[0].size()); M.Y += P.Y / static_cast<float>(B.Ringe[0].size()); } Male(M, 0.f, 9.f, 9.f); } // Brunnen oder Denkmal
	const std::vector<FPoint>& Ufer = Kueste(); for (size_t I = 0; I < Ufer.size(); ++I) if (netz::Kai(static_cast<int>(I))) { const FPoint A = Ufer[I], B = Ufer[(I + 1) % Ufer.size()]; Linie(std::vector<FPoint>{A, B}, 16.f, false); } // der Streifen am Kai bleibt frei
	for (int Y = 0; Y < kH; ++Y) for (int X = 0; X < kB; ++X) { const size_t N = static_cast<size_t>(X + Y * kB); if (Voll[N]) continue; const FPoint P = Ort(X, Y); ring::FAuf Auf; Hof[N] = netz::AufPlatte(P) && !netz::ImKanal(P) && !netz::Umschlossen(netz::Gleise(), P) && !ring::ImWeg(P, 8.f) && !ring::Finde(P, 8.f, Auf); }
	float Groesste = 0.f; int Stellen = 0, Zuviel = 0; for (int Y = 0; Y < kH; ++Y) for (int X = 0; X < kB; ++X)
	{
		if (!Hof[static_cast<size_t>(X + Y * kB)]) continue;
		std::vector<int> Stapel{X + Y * kB}; Hof[static_cast<size_t>(X + Y * kB)] = 0; int Zahl = 0;
		while (!Stapel.empty()) { const int N = Stapel.back(); Stapel.pop_back(); ++Zahl; for (const int D : {-1, 1, -kB, kB}) if (const int M = N + D; M >= 0 && M < kB * kH && Hof[static_cast<size_t>(M)]) { Hof[static_cast<size_t>(M)] = 0; Stapel.push_back(M); } }
		const float Kern = static_cast<float>(Zahl) * kSchritt * kSchritt; Groesste = std::max(Groesste, Kern); ++Stellen; if (Kern > 280.f) std::printf("  leer: Kern %.0f m2 bei %.0f %.0f\n", D(Kern), D(Ort(X, Y).X), D(Ort(X, Y).Y)); Zuviel += Kern > 280.f; // 280 sind eine leere Flaeche von rund 1500 m2
	}
	PRUEFE(Zuviel == 0);
	// Nackte graue Platte gibt es nur auf Strassen, Kais und am Wasser. Sonst zeigt die Karte Wiese, wo im Spiel Beton liegt
	const auto Kahl = [](FPoint P)
	{
		if (!netz::AufPlatte(P) || netz::AufBelag(P) || netz::ImKanal(P) || netz::Umschlossen(netz::Gleise(), P) || (P.X > 940.f && P.X < 2000.f && P.Y > -200.f && P.Y < 730.f)) return false; // im Hafen ist alles befestigt
		const netz::FNah N = netz::Nah(P, 40.f); if (N.Strasse >= 0 && N.Weit < netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb + 2.5f) return false;
		for (int I = 0; I < 12; ++I) { const float A = static_cast<float>(I) * .5236f; for (const float R : {7.f, 15.f}) { const FPoint Q{P.X + std::cos(A) * R, P.Y + std::sin(A) * R}; if (netz::ImKanal(Q) || !AnLand(Q) || netz::Umschlossen(netz::Gleise(), Q)) return false; } }
		return true;
	};
	int Nackt = 0, Flecken = 0; for (int Y = 0; Y < kH; Y += 2) for (int X = 0; X < kB; X += 2)
	{
		const FPoint P = Ort(X, Y); if (!Kahl(P)) continue;
		++Nackt; bool bFleck = true; for (int I = 0; I < 8 && bFleck; ++I) { const float A = static_cast<float>(I) * .7854f; bFleck = Kahl({P.X + std::cos(A) * 4.f, P.Y + std::sin(A) * 4.f}); } if (bFleck) { ++Flecken; std::printf("  kahl bei %.0f %.0f\n", D(P.X), D(P.Y)); }
	}
	std::printf("Graue Platte ausserhalb von Strassen, Kais und Hafen: schmale Streifen, zusammen %d m2, groessere Flecken %d\n", Nackt * 25, Flecken); PRUEFE(Flecken == 0 && Nackt * 25 < 30000);
	int Zahl[netz::kFuellungen] = {}; for (const netz::FFuellung& F : netz::Fuellungen())
	{
		++Zahl[static_cast<int>(F.Art)]; const float A = F.Dreh / 57.29578f, C = std::cos(A), S = std::sin(A); for (const float X : {-.5f, 0.f, .5f}) for (const float Y : {-.5f, 0.f, .5f})
		{
			const FPoint P{F.P.X + C * X * F.Lang - S * Y * F.Breit, F.P.Y + S * X * F.Lang + C * Y * F.Breit}; PRUEFE_BEI(AnLand(P) && netz::AufPlatte(P) && !netz::ImKanal(P), P); const netz::FNah N = netz::Nah(P, 30.f); if (N.Strasse >= 0) PRUEFE_BEI(N.Weit > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb + .2f, P);
		}
	}
	std::printf("Freie Flaechen: %zu Stuecke (Spielplatz %d, Bolzplatz %d, Kleingarten %d, Teich %d, Parkplatz %d, Marktstand %d, Pavillon %d, Beet %d, Pool %d), leere Reste %d, groesster Kern %.0f m2\n", netz::Fuellungen().size(), Zahl[0], Zahl[1], Zahl[2], Zahl[3], Zahl[4], Zahl[5], Zahl[6], Zahl[7], Zahl[8], Stellen, D(Groesste)); for (const int Z : Zahl) PRUEFE(Z > 3);
}
/** Laternen, Baeume und das Gleisfeld: Nichts steht auf einer Fahrbahn, nichts auf den Schienen. */
static void Stehendes()
{
	for (const netz::FLaternenplatz& L : netz::Laternenplaetze()) PRUEFE_BEI(!netz::AufFahrbahn(L.P, .05f) && (netz::AufBelag(L.P) || netz::Strassen()[static_cast<size_t>(L.Strasse)].Klasse == netz::EKlasse::Gasse), L.P);
	for (const netz::FBaumstelle& T : netz::Baeume()) PRUEFE_BEI(!netz::AufFahrbahn(T.P, .1f) && !netz::Umschlossen(netz::Gleise(), T.P), T.P);
	int Zahl[6] = {}; const std::vector<netz::FBahngut>& V = netz::Bahngut(); PRUEFE(netz::Gleisstuecke().size() > 1000);
	for (size_t I = 0; I < V.size(); ++I)
	{
		++Zahl[static_cast<int>(V[I].Art)]; PRUEFE_BEI(netz::Umschlossen(netz::Gleise(), V[I].P) && !netz::AufFahrbahn(V[I].P, 1.f), V[I].P); if (V[I].Art > netz::EBahngut::Flachwagen) continue;
		const float A = V[I].Dreh / 57.29578f; for (const float X : {-9.f, 9.f}) for (const float Y : {-1.5f, 1.5f}) { const FPoint P{V[I].P.X + std::cos(A) * X - std::sin(A) * Y, V[I].P.Y + std::sin(A) * X + std::cos(A) * Y}; PRUEFE_BEI(!netz::AufBelag(P) && !netz::AufFahrbahn(P, 0.f), P); }
		for (size_t K = 0; K < V.size(); ++K) if (K != I) PRUEFE_BEI(std::hypot(V[K].P.X - V[I].P.X, V[K].P.Y - V[I].P.Y) > (V[K].Art <= netz::EBahngut::Flachwagen ? 9.f : 4.f), V[I].P);
	}
	std::printf("Laternen: %zu. Gleisfeld: %d Reisewagen, %d Gueterwagen, %d Fahrmasten, %d Lichtmasten, %d Signale, %d Prellboecke\n", netz::Laternenplaetze().size(), Zahl[0], Zahl[1], Zahl[2], Zahl[3], Zahl[4], Zahl[5]); PRUEFE(Zahl[0] > 20 && Zahl[1] > 20 && Zahl[3] > 8);
}
int main() { Stehendes(); Strassennetz(); Boden(); Uebergang(); Tueren(); Hafen(); Leere(); std::printf("OK (netz): %d Pruefungen\n", GChecks); }
