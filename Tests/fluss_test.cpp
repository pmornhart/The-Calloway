// Faehrt und laeuft das ganze Strassennetz ab: Kommt jeder ueberall weiter, bleibt er auf seiner Spur und auf dem Gehsteig, stehen die Haltelinien richtig?
#include "../Source/TheCalloway/Core/CallowayFluss.h"
#include "../Source/TheCalloway/Core/CallowayRing.h"
#include "../Source/TheCalloway/Core/CallowayBringen.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
using namespace calloway; using namespace calloway::fluss;
static int GFehler = 0;
#define PRUEFE(B, ...) do { if (!(B)) { ++GFehler; if (GFehler < 30) { std::printf("FEHLER %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } } while (0)
static float Weite(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
static bool ImHaus(FPoint P, float Rand)
{
	static std::vector<std::vector<int>> R = [] { std::vector<std::vector<int>> V(320 * 320); for (size_t I = 0; I < netz::Haeuser().size(); ++I) { const netz::FHaus& H = netz::Haeuser()[I]; const float W = std::hypot(H.W, H.D) * .5f + 2.f; for (int Y = static_cast<int>((H.Ort.Y - W + 2560) / 16); Y <= static_cast<int>((H.Ort.Y + W + 2560) / 16); ++Y) for (int X = static_cast<int>((H.Ort.X - W + 2560) / 16); X <= static_cast<int>((H.Ort.X + W + 2560) / 16); ++X) if (X >= 0 && Y >= 0 && X < 320 && Y < 320) V[static_cast<size_t>(X + Y * 320)].push_back(static_cast<int>(I)); } return V; }();
	const int X = static_cast<int>((P.X + 2560) / 16), Y = static_cast<int>((P.Y + 2560) / 16); if (X < 0 || Y < 0 || X >= 320 || Y >= 320) return false;
	for (const int I : R[static_cast<size_t>(X + Y * 320)]) { const netz::FHaus& H = netz::Haeuser()[static_cast<size_t>(I)]; const float A = H.Dreh * 3.14159265f / 180.f, C = std::cos(A), S = std::sin(A), DX = P.X - H.Ort.X, DY = P.Y - H.Ort.Y; if (std::abs(DX * C + DY * S) < H.W * .5f - Rand && std::abs(-DX * S + DY * C) < H.D * .5f - Rand) return true; }
	return false;
}
static FPoint Alles0(FFahrt F) { const netz::FStrasse& G = Auf(F); return F.bVor ? G.P.back() : G.P.front(); }
int main()
{
	const auto& G = netz::Strassen(); std::mt19937 R(7); int Autos = 0, Sack = 0, Ampeln = 0, Tot = 0; double Km = 0;
	for (size_t K = 0; K < netz::Knoten().size(); ++K) if (Ampel(static_cast<int>(K)))
	{
		++Ampeln; int Zwei[2] = {}; for (size_t I = 0; I < netz::Knoten()[K].Arme.size(); ++I) { ++Zwei[Gruppe(static_cast<int>(K), static_cast<int>(I))]; const FHalt H = Halt(static_cast<int>(K), static_cast<int>(I)); const FPoint O = netz::Knoten()[K].P; PRUEFE(Weite(H.P, O) > 5.f && Weite(H.P, O) < 26.f, "Haltelinie %zu/%zu %.1f m", K, I, Weite(H.P, O)); PRUEFE((O.X - H.P.X) * H.V.X + (O.Y - H.P.Y) * H.V.Y > 0.f, "Haltelinie schaut weg"); } PRUEFE(Zwei[0] && Zwei[1], "Ampel %zu ohne zwei Phasen", K);
	}
	// Alles, was Wagen befahren: die Strassen der Stadt in beide Richtungen, dahinter die Autobahn, so weit man kommt
	std::vector<FFahrt> Alle; { std::set<std::pair<int, bool>> Da; for (size_t I = 0; I < G.size(); ++I) if (Faehrt(G[I])) for (const bool bV : {true, false}) { Alle.push_back({static_cast<int>(I), bV}); Da.insert({static_cast<int>(I), bV}); } for (size_t I = 0; I < Alle.size(); ++I) for (const FFahrt& N : Weiter(Alle[I])) if (Da.insert({N.Strasse, N.bVor}).second) Alle.push_back(N); }
	int Schnelle = 0, Bahnen = 0; for (const FFahrt& F : Alle) { Bahnen += Bahn(F); if (Schnell(F)) { ++Schnelle; PRUEFE(!Sackgasse(F) && F.bVor, "Geisterfahrer"); } } std::printf("  Autobahn: %d Stuecke, davon %d schnelle\n", Bahnen, Schnelle); PRUEFE(Schnelle >= 40, "Autobahn nicht erreichbar: %d", Schnelle);
	// Von jeder Strasse in beide Richtungen: der naechste Bogen haengt an der Spur, nichts springt, nichts knickt scharf
	int Daneben = 0, Spitz = 0, Neben = 0; float Schlimm = 0;
	for (const FFahrt& F : Alle)
	{
		const size_t I = static_cast<size_t>(F.Strasse); ++Autos; Km += Auf(F).Lang() / 2000.; const std::vector<FPoint> W = Spurweg(F); PRUEFE(!W.empty(), "leere Spur %zu", I); if (Sackgasse(F)) ++Sack;
		for (const FPoint& P : W) { if (Bahn(F)) { if (Schnell(F) ? !ring::ImWeg(P, -2.f) : !ring::ImWeg(P, .5f)) { ++Daneben; if (Daneben < 6) std::printf("  neben der Bahn %zu bei %.0f %.0f\n", I, P.X, P.Y); } continue; } const netz::FNah N = netz::Nah(P, 30.f); PRUEFE(N.Strasse >= 0 && N.Weit < G[static_cast<size_t>(N.Strasse)].Halb + 1.6f, "Spur neben der Strasse %zu", I); if (ImHaus(P, .3f)) { ++Tot; if (Tot < 6) std::printf("  Haus auf der Spur %zu bei %.0f %.0f\n", I, P.X, P.Y); } }
		for (const FFahrt& N : Weiter(F))
		{
			std::vector<FPoint> B = Bogen(F, N); PRUEFE(Weite(W.back(), B.front()) < 9.f, "Sprung vor dem Bogen %zu: %.1f", I, Weite(W.back(), B.front())); const std::vector<FPoint> W2 = Spurweg(N); PRUEFE(Weite(B.back(), W2.front()) < 9.f, "Sprung nach dem Bogen %zu: %.1f", I, Weite(B.back(), W2.front()));
			FPoint A = W.back(); float Vor = 99.f; for (const FPoint& P : B) { const float D = std::atan2(P.Y - A.Y, P.X - A.X); if (Vor < 50.f) { float K = std::abs(D - Vor); if (K > 3.14159f) K = 6.28318f - K; if (K > Schlimm) Schlimm = K; if (K > .9f) ++Spitz; } Vor = D; A = P; if (ImHaus(P, .2f)) ++Neben; }
		}
	}
	// Kommt man von ueberall nach ueberall?
	{
		size_t Meist = 0; for (const FFahrt& F : Alle) Meist = std::max(Meist, static_cast<size_t>(F.Strasse) + 1); std::vector<std::vector<int>> Ab(Meist * 2), Zu(Meist * 2); const int Erste = Alle[0].Strasse * 2 + Alle[0].bVor; for (const FFahrt& F : Alle) { const int V = F.Strasse * 2 + F.bVor; for (const FFahrt& N : Weiter(F)) { const int T = N.Strasse * 2 + N.bVor; Ab[static_cast<size_t>(V)].push_back(T); Zu[static_cast<size_t>(T)].push_back(V); } }
		for (const auto* L : {&Ab, &Zu}) { std::set<int> Da{Erste}; std::vector<int> Q{Erste}; while (!Q.empty()) { const int S = Q.back(); Q.pop_back(); for (const int T : (*L)[static_cast<size_t>(S)]) if (Da.insert(T).second) Q.push_back(T); } std::printf("  erreichbar %zu von %zu Spuren\n", Da.size(), Alle.size()); PRUEFE(Da.size() == Alle.size(), "Netz zerfaellt"); }
	}
	// Vorfahrt: nie warten beide aufeinander, und an jeder Kreuzung ohne Ampel ist geregelt, wer zuerst faehrt
	int Paare = 0, Beide = 0; for (const FFahrt& A : Alle) for (const FFahrt& B : Alle) if (A.Strasse < B.Strasse && Ziel(A) == Ziel(B)) for (const int WA : {0, 1, 3}) for (const int WB : {0, 1, 3}) { ++Paare; Beide += Wartet(A, WA, B, WB) && Wartet(B, WB, A, WA); }
	std::printf("  Vorfahrt: %d Begegnungen, gegenseitig %d\n", Paare, Beide); PRUEFE(Beide == 0, "beide warten: %d", Beide);
	// Auf der Jagd kommt eine Streife von ueberall in die Naehe
	{
		int An = 0, Weg0 = 0; for (int I = 0; I < 60; ++I) { FFahrt F = Alle[R() % Alle.size()]; const FPoint Zu = netz::Knoten()[R() % netz::Knoten().size()].P; int S = 0; while (S < 260 && Weite(Alles0(F), Zu) > 60.f) { F = Jagd(F, Zu); ++S; } An += S < 260; Weg0 += S; } std::printf("  Jagd: %d von 60 angekommen, im Schnitt %d Strassen\n", An, Weg0 / 60); PRUEFE(An >= 57, "Streifen finden nicht hin: %d", An);
	}
	// Gegenverkehr: Von fast jeder Strasse aus gibt es weiter vorn eine Stelle, von der einem ein Wagen auf der anderen Spur entgegenkommt
	{
		int Da = 0, Gegen = 0, Alle0 = 0, Nah0 = 0, Vergl = 0, Bahn0 = 0, BahnDa = 0; for (const FFahrt& F : Alle)
		{
			const std::vector<FPoint> W = Spurweg(F); if (W.size() < 2 || Auf(F).Lang() < 25.f || (Bahn(F) && !Schnell(F))) continue; const size_t M = W.size() / 2; const FPoint P = W[M], Q = W[M - 1]; const float L = Weite(P, Q); if (L < .01f) continue; const FPoint V{(P.X - Q.X) / L, (P.Y - Q.Y) / L};
			for (const float Weit : {170.f, 230.f, 280.f})
			{
				float Ab = 0.f, Hin = 0.f; const FFahrt N = Voraus(P, V, Weit, true, Ab, Schnell(F)), H = Voraus(P, V, Weit, false, Hin, Schnell(F)); ++Alle0; Bahn0 += Schnell(F); if (!N.Da() || !H.Da()) continue; ++Da; BahnDa += Schnell(F);
				const std::vector<FPoint> A = Spurweg(N, Ab), B = Spurweg(H, Hin); PRUEFE(!A.empty() && !B.empty(), "leere Gegenspur"); if (A.size() < 2 || B.size() < 2) continue; ++Vergl; const FPoint U{A[1].X - A[0].X, A[1].Y - A[0].Y}, O{B[1].X - B[0].X, B[1].Y - B[0].Y}; Gegen += U.X * O.X + U.Y * O.Y < 0.f; PRUEFE(Weite(A[0], P) < Weit + 60.f, "zu weit vorn: %.0f statt %.0f", Weite(A[0], P), Weit); Nah0 += Weite(A[0], P) < 65.f;
			}
		}
		std::printf("  Gegenverkehr: %d von %d Stellen, davon %d auf der Autobahn (%d), Gegenrichtung %d, unter 65 m %d\n", Da, Alle0, BahnDa, Bahn0, Gegen, Nah0); PRUEFE(Da * 10 > Alle0 * 8, "zu selten Gegenverkehr: %d von %d", Da, Alle0); PRUEFE(Gegen * 100 > Vergl * 98, "faehrt in dieselbe Richtung: %d von %d", Gegen, Vergl);
	}
	// Zu Fuss: 4000 Leute, je zwoelf Strassen weit
	int Wand = 0, Punkte = 0, Kanal = 0; float Laengste = 0; for (int L = 0; L < 4000; ++L)
	{
		FGang A; A.Strasse = static_cast<int>(R() % G.size()); A.bVor = R() & 1; A.bRechts = R() & 1; A.Breite = static_cast<float>(R() % 100) * .01f; std::vector<FPoint> W = Gehweg(A); PRUEFE(!W.empty(), "leerer Gehweg"); FPoint P = W.back();
		for (int S = 0; S < 12; ++S)
		{
			if (R() % 3 == 0) { FPoint D; A = Hinueber(A, D); PRUEFE(Weite(P, D) < 32.f, "Ueberweg %.1f m lang", Weite(P, D)); P = D; }
			std::vector<FPoint> E; const FGang N = Umecke(A, E); std::vector<FPoint> V = Gehweg(N); E.insert(E.end(), V.begin(), V.end());
			for (const FPoint& Q : E) { const float D = Weite(P, Q); Laengste = std::max(Laengste, D); const int M = std::max(1, static_cast<int>(D)); for (int I = 1; I <= M; ++I) { const FPoint X{P.X + (Q.X - P.X) * static_cast<float>(I) / static_cast<float>(M), P.Y + (Q.Y - P.Y) * static_cast<float>(I) / static_cast<float>(M)}; ++Punkte; if (ImHaus(X, .35f)) { ++Wand; if (Wand < 6) std::printf("  durch die Wand bei %.0f %.0f (Strasse %d)\n", X.X, X.Y, N.Strasse); } } P = Q; } A = N;
		}
	}
	// Niemand hat auf der Fahrbahn etwas zu suchen: Wer dort landet, findet herunter, und wer vor etwas wegrennt, bleibt auf dem Gehsteig
	{
		int Steht = 0, Drauf = 0, Rand0 = 0, Schlecht = 0, Schritte = 0, Bahn1 = 0, Mauer = 0, Fest = 0, Laeufer = 0;
		for (int L = 0; L < 3000; ++L)
		{
			FGang A; A.Strasse = static_cast<int>(R() % G.size()); A.bVor = R() & 1; A.bRechts = R() & 1; A.Breite = static_cast<float>(R() % 100) * .01f; const std::vector<FPoint> W = Gehweg(A); FPoint Edge; if (!Uebergang(A)) continue;
			for (const FPoint& P : W) { ++Steht; Drauf += AufFahrbahn(P, Edge); }
			const netz::FStelle M = netz::Bei(netz::Strassen()[static_cast<size_t>(A.Strasse)], netz::Strassen()[static_cast<size_t>(A.Strasse)].Lang() * .5f); if (AufFahrbahn(M.P, Edge)) { ++Rand0; FPoint X; Schlecht += AufFahrbahn(Edge, X) || ImHaus(Edge, .2f) || Weite(M.P, Edge) > 16.f; }
			// Gefahr hinter ihm, er rennt 60 Meter weit
			FPoint P = W[W.size() / 2]; const float T = static_cast<float>(R() % 628) * .01f; const FPoint Boese{P.X + std::cos(T) * 4.f, P.Y + std::sin(T) * 4.f}, Start = P; ++Laeufer;
			for (int S = 0; S < 120; ++S)
			{
				const float D = std::max(.1f, Weite(P, Boese)); const FPoint Z = Flucht(P, {(P.X - Boese.X) / D, (P.Y - Boese.Y) / D}); const float E = Weite(P, Z); if (E < .05f) break;
				P = {P.X + (Z.X - P.X) * std::min(1.f, .5f / E), P.Y + (Z.Y - P.Y) * std::min(1.f, .5f / E)}; ++Schritte; Bahn1 += AufFahrbahn(P, Edge); Mauer += ImHaus(P, .1f);
			}
			Fest += Weite(P, Start) < 6.f;
		}
		std::printf("  Gehsteig: %d Punkte, %d auf der Fahrbahn. Von der Strasse herunter: %d, schlecht %d. Flucht: %d Schritte, Fahrbahn %d, Wand %d, von %d kommen %d nicht weg\n", Steht, Drauf, Rand0, Schlecht, Schritte, Bahn1, Mauer, Laeufer, Fest);
		PRUEFE(Drauf * 100 < Steht, "Gehsteig liegt auf der Fahrbahn: %d", Drauf); PRUEFE(Schlecht * 50 < Rand0, "schlechter Rand: %d", Schlecht); PRUEFE(Bahn1 * 50 < Schritte, "Flucht auf der Fahrbahn: %d", Bahn1); PRUEFE(Mauer * 100 < Schritte, "Flucht durch Waende: %d", Mauer); PRUEFE(Fest * 10 < Laeufer, "kommen nicht weg: %d", Fest);
	}
	// Der gerufene Wagen: steht nie auf einer Bank, und der Weg dorthin springt nicht, knickt nicht und fuehrt durch keine Wand
	{
		int Plaetze = 0, Wege = 0, Kurz = 0, Haus = 0, Moebel = 0; double Knick = 0.;
		for (size_t K = 0; K < G.size(); ++K) for (const float Q0 : {-1.f, 1.f})
		{
			if (!Faehrt(G[K])) continue;
			const netz::FStelle M = netz::Bei(G[K], G[K].Lang() * .5f); const bringen::FPlatz P = bringen::Platz({M.P.X - M.V.Y * Q0, M.P.Y + M.V.X * Q0}); PRUEFE(P.Da(), "kein Platz an Strasse %zu", K);
			if (!P.Da()) continue;
			++Plaetze;
			PRUEFE(P.Fahrt.bVor == (Q0 > 0.f) || P.Fahrt.Strasse != static_cast<int>(K), "falsche Seite"); Moebel += P.Q + .95f > netz::Strassen()[static_cast<size_t>(P.Fahrt.Strasse)].Halb + .28f; // Baenke beginnen 28 Zentimeter hinter dem Bordstein
			const std::vector<FPoint> W = bringen::Weg(P, 95.f); if (W.size() < 3) { ++Kurz; continue; }
			++Wege; PRUEFE(Weite(W.back(), P.Ort) < .05f, "endet %.2f m neben dem Platz", Weite(W.back(), P.Ort));
			double Lang = 0.; for (size_t I = 1; I < W.size(); ++I)
			{
				const double D = Weite(W[I - 1], W[I]); Lang += D; Haus += ImHaus(W[I], .8f);
				if (I + 1 < W.size() && D > .4 && Weite(W[I], W[I + 1]) > .4f) { double A = std::atan2(W[I + 1].Y - W[I].Y, W[I + 1].X - W[I].X) - std::atan2(W[I].Y - W[I - 1].Y, W[I].X - W[I - 1].X); while (A > 3.1416) A -= 6.28319; while (A < -3.1416) A += 6.28319; Knick = std::max(Knick, std::fabs(A)); if (std::fabs(A) > 1.2) std::printf("    Knick %.2f Strasse %zu, Punkt %zu von %zu\n", A, K, I, W.size()); }
			}
			Kurz += Lang < 45.;
		}
		std::printf("  Wagen rufen: %d Plaetze, %d Wege, %d zu kurz, Knick hoechstens %.2f, in Haeusern %d, auf Moebeln %d\n", Plaetze, Wege, Kurz, Knick, Haus, Moebel);
		PRUEFE(Moebel == 0, "Wagen auf der Bank: %d", Moebel); PRUEFE(Haus == 0, "Weg durch Haeuser: %d", Haus); PRUEFE(Knick < 1.3, "Weg knickt: %.2f", Knick); PRUEFE(Kurz * 8 < Plaetze, "zu oft kein Weg: %d", Kurz);
		double Pace = 900., Weg0 = 9500.; int Schritt = 0; for (; Schritt < 3000 && Weg0 > 2.; ++Schritt) { const double Soll = bringen::Tempo(Weg0); Pace = Soll < Pace ? Soll : std::min(Soll, Pace + 300. / 60.); Weg0 -= Pace / 60.; } PRUEFE(Schritt < 60 * 16 && Weg0 > -30., "braucht %d Schritte, Rest %.1f", Schritt, Weg0);
	}
	// Ausfahrt: genau dort beginnt die Spur der naechsten Strasse, und sie zeigt in Fahrtrichtung
	for (const FFahrt& F : Alle) for (const FFahrt& N : Weiter(F)) { FPoint Ort, Dir; Ausfahrt(F, N, Ort, Dir); const std::vector<FPoint> W = Spurweg(N); const float D = Weite(Ort, W[0]); PRUEFE(D < 8.4f, "Ausfahrt daneben: %.2f", D); /* die Spur beginnt mit dem ersten Punkt nach der Ausfahrt */ if (D > .5f) PRUEFE(((W[0].X - Ort.X) * Dir.X + (W[0].Y - Ort.Y) * Dir.Y) / D > .8f, "Ausfahrt zeigt falsch: Strasse %d", N.Strasse); }
	std::printf("  %d Fahrspuren, %.0f km, %d Sackgassen, %d Ampeln, Knick hoechstens %.2f (spitz %d), Bogen in Haeusern %d\n", Autos, Km * 2, Sack, Ampeln, Schlimm, Spitz, Neben); std::printf("  zu Fuss %d Punkte, in Waenden %d (%.2f %%), laengstes Stueck %.1f m\n", Punkte, Wand, 100. * Wand / Punkte, Laengste); (void)Kanal;
	PRUEFE(Ampeln >= 25, "zu wenig Ampeln: %d", Ampeln); PRUEFE(Daneben == 0, "neben der Autobahn: %d", Daneben); PRUEFE(Tot == 0, "Haeuser auf der Fahrspur: %d", Tot); PRUEFE(Neben == 0, "Haeuser im Bogen: %d", Neben); PRUEFE(Wand * 500 < Punkte, "Leute laufen durch Waende"); PRUEFE(Spitz < 40, "zu viele spitze Knicke: %d", Spitz);
	std::printf(GFehler ? "Fluss: %d Fehler\n" : "OK Fluss: Verkehr und Gehwege\n", GFehler); return GFehler != 0;
}
