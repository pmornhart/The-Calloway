// Prueft Autobahnen, Rampen, Zubringer und Landstrassen: Steigung, freie Hoehe, Pfeiler, Waende, Laternen und Wegweiser. Ohne Unreal.
#include "CallowayBecken.h"
#include "CallowayBruecke.h"
#include "CallowayLage.h"
#include "CallowayLand.h"
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>
using namespace calloway;
static int GChecks = 0;
#define PRUEFE(Wahr) do { ++GChecks; if (!(Wahr)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #Wahr); std::exit(1); } } while (0)
#define PRUEFE_BEI(Wahr, Ort_, Name_) do { ++GChecks; if (!(Wahr)) { std::printf("FEHLER Zeile %d: %s bei %.1f %.1f (%s)\n", __LINE__, #Wahr, static_cast<double>((Ort_).X), static_cast<double>((Ort_).Y), (Name_)); std::exit(1); } } while (0)
static float Weit(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

/** Verlauf: keine Spruenge, keine zu engen Kurven, Rampen hoechstens sieben Prozent. */
static void Verlauf()
{
	PRUEFE(ring::Bahnen().size() > 60 && ring::Stellen().size() == 12); float Lang = 0.f; for (const ring::FBahn& B : ring::Bahnen())
	{
		PRUEFE(B.P.size() > 3); if (B.Art == ring::EBahn::Ring) Lang += B.Lang(); const char* N = B.Name.c_str(); const float Steil = B.Art == ring::EBahn::Ring ? .062f : B.Art == ring::EBahn::Rampe ? ring::kSteil + .003f : .125f;
		for (size_t I = 1; I < B.P.size(); ++I)
		{
			const ring::FSchnitt &A = B.P[I - 1], &C = B.P[I]; const float D = Weit(A.M, C.M); PRUEFE_BEI(D > .05f && D < 6.f && std::fabs(C.S - A.S - D) < .25f, C.M, N); PRUEFE_BEI(std::fabs(ring::Steigung(B, C.S)) < Steil, C.M, N);
			const float W = std::fabs(std::remainder(ring::Dreh(C) - ring::Dreh(A), 360.f)); PRUEFE_BEI(W < (B.Art == ring::EBahn::Ring ? 2.f : 16.f), C.M, N); PRUEFE_BEI(A.L + A.Re > (B.Art == ring::EBahn::Rampe ? .1f : 5.f), A.M, N);
			ring::FAuf Auf; PRUEFE_BEI(ring::Finde(C.M, C.Z + .3f, Auf) && std::fabs(Auf.Hoch - C.Z) < .35f, C.M, N); // hier faellt niemand durch
		}
	}
	PRUEFE(Lang > 9000.f && Lang < 16000.f);
}
/** Ueber jeder Strasse, ueber jeder tieferen Bahn und ueber der Westbruecke ist genug Luft. Wo eine Bahn am Boden liegt, liegt sie auf dem Gelaende und nicht darin. */
static void Luft()
{
	for (const netz::FStrasse& S : netz::Strassen()) for (float A = 0.f; A < S.Lang(); A += 4.f) { const FPoint P = netz::Bei(S, A).P; ring::FAuf Auf; if (ring::Finde(P, 90.f, Auf)) PRUEFE_BEI(Auf.Hoch < .4f || Auf.Hoch - ring::kDicke > 4.4f, P, S.Name); }
	const std::vector<ring::FBahn>& B = ring::Bahnen(); for (size_t I = 0; I < B.size(); ++I) for (const ring::FSchnitt& X : B[I].P) for (const float Q : {-.7f, 0.f, .7f})
	{
		const FPoint P = ring::Quer(X, Q * (Q < 0.f ? X.L : X.Re)); ring::FAuf Auf; if (ring::Finde(P, 90.f, Auf) && Auf.Bahn != static_cast<int>(I)) PRUEFE_BEI(Auf.Hoch - X.Z < .9f || Auf.Hoch - X.Z - ring::kDicke > 4.4f, P, B[I].Name.c_str());
		float H = 0.f; if (land::Boden(P, H) && !netz::AufPlatte(P)) PRUEFE_BEI(H < X.Z, P, B[I].Name.c_str());
		if (bruecke::Boden(P, H)) PRUEFE_BEI(X.Z - H < .5f || X.Z - ring::kDicke - H > 4.4f, P, B[I].Name.c_str());
	}
}
/** Kein Pfeiler steht auf einer Fahrbahn, und nirgends haengt die Hochstrasse zu weit frei. Keine Wand und keine Leitplanke steht quer im Weg. */
static void Hindernisse()
{
	PRUEFE(ring::Pfeiler().size() > 500 && ring::Pfeiler().size() < 1600); for (const ring::FPfeiler& P : ring::Pfeiler())
	{
		const netz::FNah N = netz::Nah(P.Ort, 40.f); if (N.Strasse >= 0) PRUEFE_BEI(N.Weit > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb + P.Dick, P.Ort, "Pfeiler"); ring::FAuf Auf; if (ring::Finde(P.Ort, P.Oben - 2.f, Auf)) PRUEFE_BEI(false, P.Ort, "Pfeiler auf Fahrbahn");
		for (int L = 0; L < kLocations; ++L) PRUEFE_BEI(Weit(Lage(Doorstep(L)).Ort, P.Ort) > 4.f, P.Ort, "Pfeiler vor Tuer");
	}
	for (int I = 0; I < ring::kAutobahnen; ++I)
	{
		const ring::FBahn& B = ring::Bahnen()[static_cast<size_t>(I)]; float Frei = 0.f, Letzt = 0.f; for (const ring::FSchnitt& X : B.P)
		{
			bool bDa = X.bErde || X.Z < 3.2f; for (const ring::FPfeiler& P : ring::Pfeiler()) if (!bDa && Weit(P.Ort, X.M) < 9.f && std::fabs(P.Oben + ring::kDicke - X.Z) < .7f) bDa = true;
			if (bDa) Letzt = X.S;
			Frei = std::max(Frei, X.S - Letzt); PRUEFE_BEI(X.S - Letzt < 125.f, X.M, B.Name.c_str());
		}
		std::printf("%s: %.0f m, laengstes Feld %.0f m\n", B.Name.c_str(), static_cast<double>(B.Lang()), static_cast<double>(Frei));
	}
	std::map<std::pair<int, int>, std::vector<FTeil>> Kasten; for (const FTeil& T : ring::Sperren()) for (int Y = -1; Y <= 1; ++Y) for (int X = -1; X <= 1; ++X) Kasten[{static_cast<int>(std::floor(T.X / 3000.f)) + X, static_cast<int>(std::floor(T.Y / 3000.f)) + Y}].push_back(T);
	const auto Steht = [&](FPoint P, float Hoch)
	{
		const auto K = Kasten.find({static_cast<int>(std::floor(P.X / 30.f)), static_cast<int>(std::floor(P.Y / 30.f))}); if (K == Kasten.end()) return false;
		for (const FTeil& T : K->second) { const float A = T.Dreh / 57.29578f, X = P.X * 100.f - T.X, Y = P.Y * 100.f - T.Y, Vor = X * std::cos(A) + Y * std::sin(A), Q = Y * std::cos(A) - X * std::sin(A), Z = Hoch * 100.f - T.Z - std::tan(T.Neigung / 57.29578f) * Vor; if (std::fabs(Vor) < T.W * .5f && std::fabs(Q) < T.D * .5f + 70.f && Z > 0.f && Z < T.H) return true; }
		return false;
	};
	for (const ring::FBahn& B : ring::Bahnen()) for (const ring::FSchnitt& X : B.P)
	{
		std::vector<float> Spuren; if (B.Art == ring::EBahn::Ring && X.L > 9.f) Spuren = {-ring::kRechts, -ring::kLinks, ring::kLinks, ring::kRechts}; else if (B.Art == ring::EBahn::Rampe) Spuren = {0.f}; else Spuren = {-B.Halb * .5f, B.Halb * .5f};
		for (const float Q : Spuren) { const FPoint P = ring::Quer(X, Q); PRUEFE_BEI(!Steht(P, X.Z + .6f), P, B.Name.c_str()); }
	}
	for (const netz::FStrasse& S : netz::Strassen()) for (float A = 0.f; A < S.Lang(); A += 3.f) { const FPoint P = netz::Bei(S, A).P; PRUEFE_BEI(!Steht(P, .6f), P, S.Name); }
}
/** Laternen stehen neben den Spuren, Wegweiser haengen hoch genug und schauen dem Verkehr entgegen. */
static void Ausstattung()
{
	PRUEFE(ring::Laternen().size() > 500); for (const ring::FLaterne& L : ring::Laternen())
	{
		ring::FAuf Auf; if (ring::Finde(L.Ort, L.Hoch + 7.f, Auf) && Auf.Hoch > L.Hoch - 3.f) PRUEFE_BEI(std::fabs(Auf.Q) > 2.f && Auf.Hoch < L.Hoch + .2f, L.Ort, "Laterne");
		const netz::FNah N = netz::Nah(L.Ort, 40.f); if (N.Strasse >= 0 && L.Hoch < 4.f) PRUEFE_BEI(N.Weit > netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb, L.Ort, "Laterne auf Strasse");
	}
	PRUEFE(ring::Tafeln().size() > 30); for (const ring::FTafel& T : ring::Tafeln()) { ring::FAuf Auf; PRUEFE_BEI(ring::Finde(T.Ort, T.Hoch, Auf) && T.Hoch - .95f - Auf.Hoch > 4.8f && !T.Text.empty(), T.Ort, T.Text.c_str()); const float D = std::remainder(T.Blick - ring::Dreh(ring::Schnitt(ring::Bahnen()[static_cast<size_t>(Auf.Bahn)], Auf.S)), 360.f); PRUEFE_BEI(Auf.Q > 0.f ? std::fabs(D) > 175.f : std::fabs(D) < 5.f, T.Ort, T.Text.c_str()); }
	size_t Flaechen = 0; for (const ring::ENetz E : {ring::ENetz::Fahrbahn, ring::ENetz::Beton, ring::ENetz::Glas, ring::ENetz::Planke}) for (const ring::FNetz& N : ring::Netz(E)) { Flaechen += N.Flaechen.size(); for (const FFlaeche& F : N.Flaechen) { const float L = F.N[0] * F.N[0] + F.N[1] * F.N[1] + F.N[2] * F.N[2]; PRUEFE(std::fabs(L - 1.f) < .01f); } }
	PRUEFE(Flaechen < 170000); std::printf("%zu Flaechen, %zu Pfeiler, %zu Laternen, %zu Wegweiser\n", Flaechen, ring::Pfeiler().size(), ring::Laternen().size(), ring::Tafeln().size());
}
/** Philip fiel am 26.12.2026 durch eine Bruecke: Das Wasser darunter zaehlte fuer den Wagen darauf. */
static void Bruecken()
{
	int Nass = 0; for (const ring::FBahn& B : ring::Bahnen()) for (float S = 0.f; S < B.Lang(); S += 4.f)
	{
		const ring::FSchnitt X = ring::Schnitt(B, S); for (const float T : {-.9f, -.45f, 0.f, .45f, .9f})
		{
			const FPoint P = ring::Quer(X, T < 0.f ? T * X.L : T * X.Re); if (!wasser::ImWasser(P)) continue; ++Nass;
			for (const float Hoch : {X.Z, X.Z + .75f, X.Z + 1.f}) PRUEFE_BEI(!ring::ImMeer(P, Hoch), P, B.Name.c_str());
			if (X.Z > wasser::kSpiegel + 3.f) PRUEFE_BEI(ring::ImMeer(P, wasser::kSpiegel - .1f), P, B.Name.c_str());
		}
	}
	PRUEFE(Nass > 100); std::printf("%d Stellen auf Bruecken ueber Wasser: niemand faellt durch\n", Nass);
}
/** Jede Rampe geht unten ohne Luecke in die Querstrasse ueber. */
static void Muendungen()
{
	int N = 0; for (const ring::FBahn& B : ring::Bahnen()) if (B.Art == ring::EBahn::Rampe)
	{
		const bool bEnde = B.P.back().Z < B.P.front().Z; const ring::FSchnitt &X = bEnde ? B.P.back() : B.P.front(), &V = bEnde ? B.P[B.P.size() - 4] : B.P[3]; const float L = Weit(X.M, V.M); const FPoint D{(X.M.X - V.M.X) / L, (X.M.Y - V.M.Y) / L};
		for (const float Q : {-2.4f, 0.f, 2.4f}) for (float W = -6.f; W < 5.f; W += .1f) { const FPoint P = ring::Quer(X, Q), M{P.X + D.X * W, P.Y + D.Y * W}; ring::FAuf A; PRUEFE_BEI(ring::Finde(M, 1.5f, A) && std::fabs(A.Hoch - X.Z) < .1f, M, B.Name.c_str()); }
		++N;
	}
	std::printf("%d Rampen enden ohne Luecke\n", N);
}
/** An jeder Gabel beginnen beide Waende im Betonkopf. Sonst sieht man von der Seite durch einen Spalt. */
static void Gabeln()
{
	int N = 0; const std::vector<ring::FNetz> Netze = ring::Netz(ring::ENetz::Beton); for (const FTeil& T : ring::Bauteile()) if (T.Form == ETeil::Bake)
	{
		const float C = std::cos(T.Dreh / 57.29578f), D = std::sin(T.Dreh / 57.29578f); bool bLinks = false, bRechts = false;
		for (const ring::FNetz& K : Netze) if (Weit(K.Mitte, {T.X * .01f, T.Y * .01f}) < 360.f) for (const FFlaeche& F : K.Flaechen) if (std::fabs(F.A[0] - 4.f) > .01f) for (const auto& P : F.P)
		{
			const float X = (P[0] - T.X) * .01f, Y = (P[1] - T.Y) * .01f, L = X * C + Y * D, Q = Y * C - X * D; if (std::fabs(P[2] - T.Z) > 200.f || L < -.5f || L > 5.3f || std::fabs(Q) > 1.6f) continue; (Q < 0.f ? bLinks : bRechts) = true;
		}
		PRUEFE_BEI(bLinks && bRechts, (FPoint{T.X * .01f, T.Y * .01f}), "Gabel"); ++N;
	}
	PRUEFE(N > 4); std::printf("%d Gabeln: beide Waende beginnen im Kopf\n", N);
}
int main() { Bruecken(); Muendungen(); Gabeln(); Verlauf(); Luft(); Hindernisse(); Ausstattung(); std::printf("OK (ring): %d Pruefungen\n", GChecks); }
