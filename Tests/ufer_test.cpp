// Prueft Westbruecke und Hafenbecken: Steigung, Anschluss, Rundkurs, Leitern, Untergehen. Mit Angabe "bruecke" kommen die Bauteile fuer die Vorschau heraus.
#include "CallowayBruecke.h"
#include "CallowayBecken.h"
#include "CallowayLand.h"
#include "CallowayNetz.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace calloway;
namespace B = calloway::bruecke; namespace H = calloway::wasser;
#define PRUEFE(X) do { if (!(X)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #X); std::exit(1); } } while (0)

static void Brueckenpruefung()
{
	// Anschluss: Die Achse beginnt auf einer Strasse am Westrand, auf den letzten Metern davor ist festes Land
	{
		const FPoint A = B::Punkt(0.f, 0.f); const netz::FNah N = netz::Nah(A, 40.f, true); PRUEFE(N.Strasse >= 0 && N.Weit < 8.f); PRUEFE(netz::AufPlatte(A)); const FPoint V = B::Achse().Vor; float Best = 0.f;
		for (const FPoint& K : {B::Punkt(-12.f, 0.f), B::Punkt(-30.f, 0.f)}) { const netz::FNah M = netz::Nah(K, 60.f, true); PRUEFE(M.Strasse >= 0 && netz::AufPlatte(K)); const FPoint W = netz::Bei(netz::Strassen()[static_cast<size_t>(M.Strasse)], M.S).V; Best = std::max(Best, std::fabs(W.X * V.X + W.Y * V.Y)); }
		std::printf("Bruecke: Anschluss %.1f m neben der Strasse, Richtung passt auf %.2f\n", static_cast<double>(N.Weit), static_cast<double>(Best)); // sie darf auch quer auf die Uferstrasse treffen
	}
	// Rampe: hoechstens 7 Prozent, nirgends eine Stufe, der Knick zwischen zwei Metern ist fuer Wagen unmerklich
	float Hoch = 0.f, Steil = 0.f; bool bUeberWasser = false; float Alt = B::Hoehe(0.f); PRUEFE(Alt == 0.f && B::Hoehe(B::kAnfang) == 0.f);
	for (float S = 1.f; S < B::kEnde; S += 1.f)
	{
		const float Z = B::Hoehe(S); PRUEFE(std::fabs(Z - Alt) <= B::kSteil + .001f); PRUEFE(std::fabs(B::Steigung(S) - B::Steigung(S - 2.f)) < .006f); Steil = std::max(Steil, std::fabs(Z - Alt)); Alt = Z; Hoch = std::max(Hoch, Z);
		float Boden; PRUEFE(S <= B::kAnfang || std::fabs(S - B::kInselS) < B::kInsel || (B::Boden(B::Punkt(S, 4.f), Boden) && std::fabs(Boden - Z) < .01f)); const bool bNass = H::ImWasser(B::Punkt(S, 0.f)); if (bNass) { bUeberWasser = true; PRUEFE(Z > 2.f); }
		if (S < 40.f) PRUEFE(!bNass);
	}
	PRUEFE(bUeberWasser && Hoch > 18.f && Hoch < 30.f && Steil > .06f && std::fabs(B::Hoehe(B::kKopf) - B::kKopfHoch) < .02f && std::fabs(B::Hoehe(B::kEnde) - B::kKopfHoch) < .02f);
	float Z; PRUEFE(!B::Boden(B::Punkt(400.f, B::kHalb + 1.f), Z) && B::Boden(B::Punkt(400.f, 9.f), Z) && std::fabs(Z - B::Hoehe(400.f) - B::kBord) < .01f && B::Boden(B::Punkt(1060.f, 30.f), Z) && !B::Boden({0, 0}, Z));
	// Seile haengen durch, beruehren aber nie die Fahrbahn und treffen die Turmspitzen
	for (float S = B::kTurm1; S <= B::kTurm2; S += 5.f) PRUEFE(B::Seil(S) > B::Hoehe(S) + 2.f && B::Seil(S) <= B::kTurmHoch + .01f);
	PRUEFE(std::fabs(B::Seil(B::kTurm1) - B::kTurmHoch) < .1f && std::fabs(B::Seil(B::kTurm2 + .01f) - B::kTurmHoch) < .5f);
	// Nichts versperrt die Fahrbahn: Alles, was zwischen den Bordsteinen steht, ist entweder unter ihr oder hoch darueber oder die Sperre ganz hinten
	const std::vector<FTeil> T = B::Bauteile(); PRUEFE(T.size() > 300 && T.size() < 1500);
	for (const FTeil& X : T)
	{
		PRUEFE(X.W > 0.f && X.D > 0.f && X.H > 0.f); float S, Q; B::Auf({X.X * .01f, X.Y * .01f}, S, Q); if (S > B::kKopf - 1.f || std::fabs(Q) - X.D * .005f > B::kFahrbahn) continue;
		const float Fahr = B::Hoehe(S), Oben = (X.Z + X.H) * .01f, Unten = X.Z * .01f; PRUEFE(Oben < Fahr - .4f || Unten > Fahr + 9.f);
	}
	// Rundkurs: Die Wagen fahren rechts, bleiben auf der Fahrbahn und springen nie
	const float R = B::Runde(); PRUEFE(R > 1900.f && R < 2300.f); int Hin = 0, Her = 0;
	for (float W = 0.f; W < R; W += .5f)
	{
		const B::FFahrt F = B::Fahrt(W), N = B::Fahrt(W + .5f); PRUEFE(std::fabs(std::hypot(N.Ort.X - F.Ort.X, N.Ort.Y - F.Ort.Y) - .5f) < .03f && std::fabs(N.Hoch - F.Hoch) < .05f && F.Tempo > 2.f && std::fabs(std::remainder(N.Dreh - F.Dreh, 360.f)) < 7.f);
		const float Blick = std::atan2(N.Ort.Y - F.Ort.Y, N.Ort.X - F.Ort.X) * 57.29578f; PRUEFE(std::fabs(std::remainder(Blick - F.Dreh, 360.f)) < 7.f); PRUEFE(!H::ImWasser(F.Ort) || F.Hoch > 2.f);
		float S, Q; B::Auf(F.Ort, S, Q); if (S > 40.f && S < B::kKopf) { PRUEFE(std::fabs(std::fabs(Q) - B::kFahrspur) < .01f); ++(Q > 0.f ? Hin : Her); PRUEFE((std::cos((F.Dreh - B::Achse().Dreh) / 57.29578f) > 0.f) == (Q > 0.f)); } if (S > B::kKopf) PRUEFE(std::hypot(S - B::kInselS, Q) > B::kInsel + 3.f);
	}
	PRUEFE(std::abs(Hin - Her) < 5);
	std::printf("Bruecke: %.0f m lang, %.1f m hoch, hoechstens %.1f Prozent, %zu Bauteile, Runde %.0f m\n", static_cast<double>(B::kEnde), static_cast<double>(Hoch), static_cast<double>(Steil * 100.f), T.size(), static_cast<double>(R));
}
static void Wasserpruefung()
{
	// Rund um die ganze Stadt gibt es Leitern: Von keiner Stelle am Ufer sind es mehr als 60 Meter
	const std::vector<H::FLeiter>& L = H::Leitern(); PRUEFE(L.size() > 300 && L.size() < 2000); float Weit = 0.f;
	for (const H::FLeiter& X : L) { PRUEFE(H::ImWasser(X.Wasser) && !H::ImWasser(X.Land) && std::hypot(X.Wasser.X - X.Land.X, X.Wasser.Y - X.Land.Y) < 2.6f); const float W = X.Blick / 57.29578f; PRUEFE(!H::ImWasser({X.Wasser.X + std::cos(W) * 2.f, X.Wasser.Y + std::sin(W) * 2.f})); PRUEFE(X.Hoch > 0.f || !B::ImWeg(X.Land, 0.f)); }
	const std::vector<FPoint>& K = Kueste(); for (size_t I = 0; I < K.size(); ++I) { float W; const int N = H::Naechste(K[I], &W); PRUEFE(N >= 0); Weit = std::max(Weit, W); } PRUEFE(Weit < 80.f);
	PRUEFE(H::ImWasser({-3000.f, 0.f}) && H::ImWasser(B::Punkt(500.f, 0.f)) && !H::ImWasser(B::Punkt(B::kInselS, 20.f)) && !H::ImWasser({0.f, 0.f}));
	// Ein Wagen schwimmt erst, geht dann stetig unter und ist nach zehn Sekunden weg
	float Alt = H::Sinken(0.f).Tiefe; for (float T = 0.f; T < 12.f; T += .05f) { const H::FSinken S = H::Sinken(T); PRUEFE(std::fabs(S.Tiefe - Alt) < .2f && S.Nase <= 0.f && S.Nase > -45.f); if (T < H::kTreibt) PRUEFE(S.Tiefe < 1.4f && !S.bWeg); if (T > H::kTreibt + 1.5f) PRUEFE(S.Tiefe >= Alt); Alt = S.Tiefe; }
	PRUEFE(H::Sinken(H::kTreibt + H::kSinkt).bWeg && H::Sinken(H::kTreibt + H::kSinkt).Tiefe > 6.f); const H::FKlettern U = H::Klettern(0.f), O = H::Klettern(9.f); PRUEFE(U.Vor == 0.f && U.Hoch == 0.f && O.Vor == 1.f && O.Hoch == 1.f && H::Klettern(.8f).Hoch > H::Klettern(.8f).Vor);
	// Keine befahrbare Strasse liegt im Wasser, sonst gingen Wagen am Stadtrand oder am Kanal unter
	int Nass = 0; for (const netz::FStrasse& G : netz::Strassen()) for (float W = 0.f; W <= G.Lang(); W += 3.f) { const netz::FStelle P = netz::Bei(G, W); for (const float Q : {-G.Halb, 0.f, G.Halb}) if (H::ImWasser({P.P.X - P.V.Y * Q, P.P.Y + P.V.X * Q}) && ++Nass < 6) std::printf("Strasse im Wasser: %.0f %.0f\n", static_cast<double>(P.P.X), static_cast<double>(P.P.Y)); }
	for (int I = 0; I < kLocations; ++I) for (const FPoint& P : {Doorstep(I), Haustuer(I)}) PRUEFE(!H::ImWasser(Lage(P).Ort));
	PRUEFE(Nass == 0);
	std::printf("Wasser: %zu Leitern, hoechstens %.0f m bis zur naechsten\n", L.size(), static_cast<double>(Weit));
}
static void Bodenpruefung()
{
	// Unter jedem Fleck Land ist fester Boden, entweder die Platte der Stadt oder das Gelaende. Kanaele haben keinen.
	int Land = 0, Frei = 0, Fluss = 0; for (float X = -2500.f; X < 2500.f; X += 5.3f) for (float Y = -2150.f; Y < 2500.f; Y += 5.3f)
	{
		const FPoint P{X, Y}; if (!AnLand(P)) continue; float Z; const bool bFest = netz::AufPlatte(P) || land::Boden(P, Z); if (H::ImWasser(P)) { ++Fluss; continue; }
		++Land; if (!bFest) { ++Frei; if (Frei < 8) std::printf("ohne Boden: %.1f %.1f\n", static_cast<double>(X), static_cast<double>(Y)); }
	}
	PRUEFE(Land > 100000 && Frei == 0);
	// Die Bruestung laesst jede Leiter und die Rampe frei und ist sonst dicht
	const std::vector<H::FStueck> R = H::Bruestung(); float Lang = 0.f, Rund = 0.f; const std::vector<FPoint>& K = Kueste(); for (size_t I = 0; I < K.size(); ++I) { const FPoint A = K[I], C = K[(I + 1) % K.size()]; Rund += std::hypot(C.X - A.X, C.Y - A.Y); }
	for (const H::FStueck& S : R) { const float D = std::hypot(S.Bis.X - S.Von.X, S.Bis.Y - S.Von.Y); PRUEFE(D < 6.1f); Lang += D; for (const H::FLeiter& L : H::Leitern()) { const FPoint M{(S.Von.X + S.Bis.X) * .5f, (S.Von.Y + S.Bis.Y) * .5f}, Q{L.Wasser.X * (2.f / 3.f) + L.Land.X / 3.f, L.Wasser.Y * (2.f / 3.f) + L.Land.Y / 3.f}; PRUEFE(std::hypot(M.X - Q.X, M.Y - Q.Y) > .8f); } }
	PRUEFE(Lang > 2000.f);
	std::printf("Boden: %d Stellen an Land, %d in Kanaelen, Bruestung %.0f m, Kueste %.0f m, %zu Stuecke\n", Land, Fluss, static_cast<double>(Lang), static_cast<double>(Rund), R.size());
}
int main(int N, char** V)
{
	if (N > 1 && !std::strcmp(V[1], "bruecke")) { for (const FTeil& T : B::Bauteile()) std::printf("%d %.1f %.1f %.1f %.1f %.1f %.1f %.2f %.2f %d\n", static_cast<int>(T.Form), static_cast<double>(T.X), static_cast<double>(T.Y), static_cast<double>(T.Z), static_cast<double>(T.W), static_cast<double>(T.D), static_cast<double>(T.H), static_cast<double>(T.Dreh), static_cast<double>(T.Neigung), T.Art); return 0; }
	Brueckenpruefung(); Wasserpruefung(); Bodenpruefung(); std::printf("OK (ufer)\n"); return 0;
}
