// Prueft das Navi fuer die ganze Insel: Es findet ueberall hin, nimmt die Autobahn, wo sie schneller ist, faehrt nie falsch herum und schickt niemanden zu Fuss hinauf. Ohne Unreal.
#include "CallowayLage.h"
#include "CallowayLand.h"
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include "CallowayWeiser.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace calloway;
static int GChecks = 0;
#define PRUEFE(Wahr) do { ++GChecks; if (!(Wahr)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #Wahr); std::exit(1); } } while (0)
static float Weit(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

/** Fahrtrichtung auf der Autobahn: rechts von der Mitte mit ihr, links dagegen. */
static void Richtung(const std::vector<FPoint>& P)
{
	for (size_t I = 2; I < P.size(); ++I)
	{
		ring::FAuf A, B; if (!ring::Finde(P[I - 1], 40.f, A) || !ring::Finde(P[I], 40.f, B) || A.Bahn != B.Bahn || A.Bahn >= ring::kAutobahnen || std::fabs(A.Q) < 3.f || std::fabs(B.Q) < 3.f) continue;
		const float L = ring::Bahnen()[static_cast<size_t>(A.Bahn)].Lang(), D = std::remainder(B.S - A.S, L); if (std::fabs(D) < 4.f || std::fabs(D) > 40.f || Weit(P[I - 1], P[I]) > 30.f) continue; // eine Unterfuehrung quer darunter zaehlt nicht
		if (std::fabs(std::fabs(D) - Weit(P[I - 1], P[I])) < 1.f && A.Hoch > 6.f && B.Hoch > 6.f && std::fabs(std::fabs(A.Q) - 4.3f) < .3f && std::fabs(std::fabs(B.Q) - 4.3f) < .3f) PRUEFE((A.Q > 0.f) == (D > 0.f));
	}
}
static void Dicht(const std::vector<FPoint>& P) { for (size_t I = 1; I < P.size(); ++I) { const float D = Weit(P[I - 1], P[I]); if (D > 70.f && netz::Nah({(P[I - 1].X + P[I].X) * .5f, (P[I - 1].Y + P[I].Y) * .5f}, 60.f).Strasse < 0) { std::printf("Sprung von %.0f m bei %.0f %.0f\n", static_cast<double>(D), static_cast<double>(P[I].X), static_cast<double>(P[I].Y)); PRUEFE(false); } } }

int main()
{
	// Von jedem Ort zu jedem Ort: hoechstens etwas weiter als durch die Stadt, dafuer schneller
	int Wege = 0, Oben = 0; double Lang = 0., Autobahn = 0.; const auto Start = std::chrono::steady_clock::now();
	for (int A = 0; A < kLocations; ++A) for (int B = 0; B < kLocations; ++B)
	{
		if (A == B) continue;
		const FPoint P = Lage(Doorstep(A)).Ort, Q = Lage(Doorstep(B)).Ort; const weiser::FWeg W = weiser::Weg(P, 0.f, Q, 0.f, true); PRUEFE(W.P.size() > 1 && W.Meter > 0.f && W.Meter < 14000.f); PRUEFE(Weit(W.P.front(), P) < 45.f && Weit(W.P.back(), Q) < 45.f);
		PRUEFE(W.Autobahn <= W.Meter); if (W.Autobahn > 0.f) { ++Oben; PRUEFE(!W.Ausfahrt.empty() || W.Autobahn < 4000.f); PRUEFE(W.Bis <= W.Meter); } ++Wege; Lang += static_cast<double>(W.Meter); Autobahn += static_cast<double>(W.Autobahn); Richtung(W.P); Dicht(W.P);
	}
	const double Zeit = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Start).count() / Wege; PRUEFE(Oben > Wege / 10 && Oben < Wege * 9 / 10);
	// Zu Fuss bleibt der Weg der alte
	for (int A = 0; A < kLocations; A += 3) for (int B = 1; B < kLocations; B += 4)
	{
		if (A == B) continue;
		const FPoint P = Lage(Doorstep(A)).Ort, Q = Lage(Doorstep(B)).Ort; const weiser::FWeg W = weiser::Weg(P, 0.f, Q, 0.f, false); PRUEFE(W.P.size() > 1 && W.Autobahn == 0.f && W.Ausfahrt.empty());
		PRUEFE(W.Meter < netz::Weg(P, Q).Meter * 1.15f + 5.f);
	}
	// Von jeder Stelle jeder Bahn nach Hause, auch oben auf der Autobahn in beiden Richtungen, und von zu Hause dorthin
	int Stellen = 0; const FPoint Heim = Lage(Doorstep(0)).Ort;
	for (const ring::FBahn& B : ring::Bahnen()) for (float S = 5.f; S < B.Lang(); S += 90.f)
	{
		const ring::FSchnitt X = ring::Schnitt(B, S); const bool bRing = B.Art == ring::EBahn::Ring; for (const float Q : {4.3f, -4.3f})
		{
			if (!bRing && Q < 0.f) continue;
			const FPoint P = bRing ? ring::Quer(X, Q) : X.M; const weiser::FWeg W = weiser::Weg(P, X.Z, Heim, 0.f, true); PRUEFE(W.P.size() > 1 && W.Meter < 14000.f && Weit(W.P.front(), P) < 25.f); Richtung(W.P); Dicht(W.P); ++Stellen;
			if (bRing && X.Z > 6.f) { PRUEFE(!W.Ausfahrt.empty() && W.Bis >= 0.f && W.Bis < 9000.f); }
			const weiser::FWeg Z = weiser::Weg(Heim, 0.f, P, X.Z, true); PRUEFE(Z.P.size() > 1 && Weit(Z.P.back(), P) < 25.f); Richtung(Z.P);
		}
	}
	// Auf der rechten Spur springt die Ansage an einer Rampe nicht um: Der Rest des Wegs wird mit jedem Meter kuerzer
	for (const float Q : {ring::kRechts, -ring::kRechts})
	{
		const ring::FBahn& B = ring::Bahnen()[0]; float Vorher = 0.f; int Spruenge = 0, Schritte = 0; for (float I = 0.f; I < B.Lang(); I += 10.f)
		{
			const float S = Q > 0.f ? I : B.Lang() - I; const ring::FSchnitt X = ring::Schnitt(B, S); const weiser::FWeg W = weiser::Weg(ring::Quer(X, Q), X.Z, Heim, 0.f, true); PRUEFE(W.P.size() > 1); if (I > 0.f && W.Meter > Vorher + 6.f) ++Spruenge; Vorher = W.Meter; ++Schritte;
		}
		std::printf("Rechte Spur %s: %d Schritte, %d mal neu gerechnet\n", Q > 0.f ? "im Uhrzeigersinn" : "dagegen", Schritte, Spruenge); PRUEFE(Spruenge <= 14); // hoechstens einmal je Ausfahrt
	}
	// Pfeile: an einer Ecke drehen sie sich in kleinen Schritten mit, auf der Geraden liegen sie gerade, und beim Fahren bleiben sie liegen
	{
		const std::vector<FPoint> Ecke = {{0.f, 0.f}, {60.f, 0.f}, {60.f, 80.f}}; const std::vector<weiser::FPfeil> A = weiser::Pfeile(Ecke, 28); PRUEFE(A.size() > 10); int Schief = 0;
		for (size_t I = 1; I < A.size(); ++I) { const float C = A[I].V.X * A[I - 1].V.X + A[I].V.Y * A[I - 1].V.Y; PRUEFE(C > .85f); PRUEFE(Weit(A[I].P, A[I - 1].P) > 1.5f && Weit(A[I].P, A[I - 1].P) < 9.5f); if (A[I].V.X > .15f && A[I].V.Y > .15f) ++Schief; PRUEFE(std::fabs(std::hypot(A[I].V.X, A[I].V.Y) - 1.f) < .001f); }
		PRUEFE(Schief >= 3); PRUEFE(std::fabs(A.front().P.Y) < .01f && std::fabs(A.back().P.X - 60.f) < .01f);
		for (const weiser::FPfeil& X : weiser::Pfeile({{4.f, 0.f}, {60.f, 0.f}, {60.f, 80.f}}, 28)) { if (X.P.X < 20.f) continue; float Nah = 99.f; for (const weiser::FPfeil& Y : A) Nah = std::min(Nah, Weit(X.P, Y.P)); PRUEFE(Nah < .05f || A.size() == 28); }
		PRUEFE(weiser::Pfeile({}, 28).empty() && weiser::Pfeile({{0.f, 0.f}, {3.f, 0.f}}, 28).empty());
	}
	std::printf("OK (weiser): %d Pruefungen. %d Wege, %d davon ueber die Autobahn, im Schnitt %.0f m, davon %.0f m oben. %d Stellen draussen. %.2f ms je Weg\n", GChecks, Wege, Oben, Lang / Wege, Autobahn / Wege, Stellen, Zeit); return 0;
}
