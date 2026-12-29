#include "CallowayFluss.h"
#include "CallowayLage.h"
#include "CallowayRing.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace calloway::fluss
{
using netz::EKlasse; using netz::FStrasse; using netz::FStelle;
namespace
{
constexpr float kPi = 3.14159265f;
float Weite(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
FPoint Rechts(FPoint V) { return {-V.Y, V.X}; }
FPoint Plus(FPoint P, FPoint V, float L) { return {P.X + V.X * L, P.Y + V.Y * L}; }
/** Das Strassennetz und dahinter, was nur Wagen angeht: die Richtungen der Autobahnen, Rampen und Zubringer als eigene Strassen. Deren Punkte liegen schon auf der Fahrspur. */
struct FAlles { std::vector<FStrasse> S; std::vector<netz::FKnoten> K; std::vector<float> Quer, Ecke; int Stadt = 0; };
const FAlles& Alles()
{
	static const FAlles Fertig = []
	{
		FAlles A; A.S = netz::Strassen(); A.K = netz::Knoten(); A.Stadt = static_cast<int>(A.S.size()); const std::vector<ring::FBahn>& B = ring::Bahnen(); const std::vector<ring::FStelle>& St = ring::Stellen(); const size_t Alt = A.K.size();
		const auto Knoten = [&A](FPoint P) { A.K.push_back({P, {}}); return static_cast<int>(A.K.size()) - 1; };
		const auto Strasse = [&A](int Von, int Nach, std::vector<FPoint> P, EKlasse Art, float Halb, float Quer, float Ecke)
		{
			std::vector<FPoint> Q; for (const FPoint& X : P) if (Q.empty() || Weite(Q.back(), X) > .4f) Q.push_back(X); if (Q.size() < 2) return;
			FStrasse G{}; G.A = Von; G.B = Nach; G.Klasse = Art; G.Halb = Halb; G.Weg = 0.f; G.Rang = 3; G.Name = ""; G.P = Q; G.S = {0.f}; for (size_t I = 1; I < Q.size(); ++I) G.S.push_back(G.S.back() + Weite(Q[I - 1], Q[I]));
			A.S.push_back(G); A.Quer.push_back(Quer); A.Ecke.push_back(Ecke); const int N = static_cast<int>(A.S.size()) - 1; A.K[static_cast<size_t>(Von)].Arme.push_back(N); A.K[static_cast<size_t>(Nach)].Arme.push_back(N);
		};
		// Zu beiden Seiten jeder Anschlussstelle: der Knoten der Stadt, wenn dort eine Strasse ankommt, sonst ein eigener
		std::vector<int> Fuss; for (const ring::FStelle& S : St) for (const float Q : {1.f, -1.f})
		{
			const FPoint P = Plus(S.Ort, S.Rechts, Q * ring::kQuerstueck); int Best = -1; float D = 9.f; for (size_t K = 0; K < Alt; ++K) if (const float W = Weite(A.K[K].P, P); W < D && !A.K[K].Arme.empty()) { D = W; Best = static_cast<int>(K); }
			Fuss.push_back(Best >= 0 ? Best : Knoten(P));
		}
		for (size_t I = 0; I < St.size(); ++I)
		{
			bool bDa = false; for (const int G : A.K[static_cast<size_t>(Fuss[I * 2])].Arme) { const FStrasse& R = A.S[static_cast<size_t>(G)]; bDa = bDa || R.A == Fuss[I * 2 + 1] || R.B == Fuss[I * 2 + 1]; }
			if (!bDa) Strasse(Fuss[I * 2], Fuss[I * 2 + 1], {A.K[static_cast<size_t>(Fuss[I * 2])].P, St[I].Ort, A.K[static_cast<size_t>(Fuss[I * 2 + 1])].P}, EKlasse::Allee, ring::kZubringer, ring::kSpurZu, 0.f);
		}
		// Autobahnen: je Richtung eine Kette von Knoten, dort wo Rampen abgehen und dazukommen
		for (int C = 0; C < ring::kAutobahnen; ++C) for (const float Seite : {1.f, -1.f})
		{
			struct FEreignis { float S; int Knoten; }; std::vector<FEreignis> E; const ring::FBahn& R = B[static_cast<size_t>(C)]; const float L = R.Lang();
			const auto Lage = [&](float S) { float Q = ring::kRechts; if (!R.bRund) { const float X = std::clamp(std::min(S, L - S) / 60.f, 0.f, 1.f); Q = ring::kSpurZu + (Q - ring::kSpurZu) * X * X * (3.f - 2.f * X); } return ring::Quer(ring::Schnitt(R, R.bRund ? std::fmod(S + L, L) : S), Seite * Q); };
			for (size_t I = 0; I < St.size(); ++I) if (St[I].Bahn == C) for (const bool bVor : {true, false})
			{
				const int Nr = ring::Rampe(static_cast<int>(I), Seite > 0.f, bVor); if (Nr < 0) continue;
				const size_t N = static_cast<size_t>(Nr); std::vector<FPoint> P; for (const ring::FSchnitt& X : B[N].P) P.push_back(X.M);
				const float Oben = bVor ? St[I].S - B[N].Lang() - ring::kZubringer : St[I].S + B[N].Lang() + ring::kZubringer; const float S = R.bRund ? std::fmod(Oben + L, L) : std::clamp(Oben, 1.f, L - 1.f); const int K = Knoten(Lage(S)); E.push_back({S, K});
				const bool bAb = bVor == (Seite > 0.f); if (Seite < 0.f) std::reverse(P.begin(), P.end()); const int F = Fuss[I * 2 + (Seite > 0.f ? 0 : 1)]; // bAb: herunter in die Stadt
				if (bAb) Strasse(K, F, P, EKlasse::Werk, ring::kRampe, 0.f, 3.f); else Strasse(F, K, P, EKlasse::Werk, ring::kRampe, 0.f, 3.f);
			}
			if (!R.bRund) for (const float S : {0.f, L}) { int F = Fuss[0]; for (const int X : Fuss) if (Weite(A.K[static_cast<size_t>(X)].P, ring::Schnitt(R, S).M) < Weite(A.K[static_cast<size_t>(F)].P, ring::Schnitt(R, S).M)) F = X; E.push_back({S, F}); }
			std::sort(E.begin(), E.end(), [](const FEreignis& X, const FEreignis& Y) { return X.S < Y.S; }); const size_t N = E.size();
			for (size_t I = 0; I + (R.bRund ? 0 : 1) < N; ++I)
			{
				const FEreignis &X = E[I], &Y = E[(I + 1) % N]; const float D = Y.S > X.S ? Y.S - X.S : Y.S - X.S + L; std::vector<FPoint> P; const int M = std::max(1, static_cast<int>(D / 6.f)); for (int J = 0; J <= M; ++J) P.push_back(Lage(X.S + D * static_cast<float>(J) / static_cast<float>(M)));
				if (Seite > 0.f) Strasse(X.Knoten, Y.Knoten, P, EKlasse::Boulevard, ring::kRampe, 0.f, 3.f); else { std::reverse(P.begin(), P.end()); Strasse(Y.Knoten, X.Knoten, P, EKlasse::Boulevard, ring::kRampe, 0.f, 3.f); }
			}
		}
		return A;
	}();
	return Fertig;
}
const FStrasse& Str(int I) { return Alles().S[static_cast<size_t>(I)]; }
const netz::FKnoten& Kno(int I) { return Alles().K[static_cast<size_t>(I)]; }
bool Stadt(int I) { return I < Alles().Stadt; }
float QuerVon(int I) { return Stadt(I) ? Spur(Str(I)) : Alles().Quer[static_cast<size_t>(I - Alles().Stadt)]; }
bool Einbahn(int I) { return !Stadt(I) && Alles().Ecke[static_cast<size_t>(I - Alles().Stadt)] > 0.f; }
/** Ein Arm des Knotens: Strasse, ob sie hier anfaengt, Richtung hinaus, Ecke. */
struct FArm { int Strasse; bool bAnfang; float Winkel, Ecke; int Gruppe; };
struct FKreuzung { std::vector<FArm> Arme; std::vector<int> Reihe; bool bAmpel = false; }; // Reihe: Arme nach Winkel
float Drehung(float A) { while (A > kPi) A -= 2.f * kPi; while (A <= -kPi) A += 2.f * kPi; return A; }
/** Punkt und Richtung in Fahrtrichtung, S ab Anfang der Fahrt. */
FStelle Stelle(const FStrasse& G, bool bVor, float S) { FStelle X = netz::Bei(G, bVor ? S : G.Lang() - S); if (!bVor) X.V = {-X.V.X, -X.V.Y}; return X; }
const std::vector<FKreuzung>& Alle()
{
	static const std::vector<FKreuzung> V = []
	{
		std::vector<FKreuzung> A(Alles().K.size());
		for (size_t K = 0; K < A.size(); ++K)
		{
			FKreuzung& X = A[K]; std::vector<int> Schon;
			for (const int G : Kno(static_cast<int>(K)).Arme)
			{
				const bool bZweites = std::find(Schon.begin(), Schon.end(), G) != Schon.end(); Schon.push_back(G); const FStrasse& R = Str(G); const bool bAnfang = R.A == static_cast<int>(K) && !bZweites;
				const FPoint O = Kno(static_cast<int>(K)).P, P = Stelle(R, bAnfang, std::min(9.f, R.Lang() * .5f)).P; X.Arme.push_back({G, bAnfang, std::atan2(P.Y - O.Y, P.X - O.X), 1.5f, 0});
			}
			for (size_t I = 0; I < X.Arme.size(); ++I) if (Stadt(X.Arme[I].Strasse)) X.Reihe.push_back(static_cast<int>(I)); // zu Fuss nie auf die Autobahn
			std::sort(X.Reihe.begin(), X.Reihe.end(), [&X](int P, int Q) { return X.Arme[static_cast<size_t>(P)].Winkel < X.Arme[static_cast<size_t>(Q)].Winkel; });
			for (FArm& I : X.Arme)
			{
				for (const FArm& J : X.Arme) if (&I != &J && Str(J.Strasse).Klasse != EKlasse::Treppe && Str(I.Strasse).Lang() > .5f && Str(J.Strasse).Lang() > .5f)
				{
					const float W = std::abs(Drehung(I.Winkel - J.Winkel)); if (W > 2.6f) continue; // geht einfach weiter
					const float Sinus = std::max(.3f, std::sin(W)); I.Ecke = std::max(I.Ecke, std::clamp((Str(J.Strasse).Halb + Str(I.Strasse).Halb * std::cos(W)) / Sinus + 1.4f, 1.5f, 17.f));
				}
				if (Einbahn(I.Strasse)) I.Ecke = Alles().Ecke[static_cast<size_t>(I.Strasse - Alles().Stadt)];
				I.Ecke = std::min(I.Ecke, Str(I.Strasse).Lang() * .42f);
			}
		}
		// Ampeln: nur wo grosse Strassen kreuzen und davor Platz zum Halten ist, die groessten zuerst, nie zwei dicht nebeneinander
		struct FWahl { int K; float Wert; }; std::vector<FWahl> Wahl;
		for (size_t K = 0; K < netz::Knoten().size(); ++K)
		{
			int Zahl = 0, Gross = 0, Rang = 0; bool bPlatz = true; for (const FArm& I : A[K].Arme) { const FStrasse& R = Str(I.Strasse); if (!Faehrt(R)) continue; ++Zahl; Gross += R.Rang >= 3; Rang = std::max(Rang, R.Rang); bPlatz = bPlatz && R.Lang() > 34.f && Stadt(I.Strasse); }
			if (Zahl >= 3 && Gross >= 2 && Rang >= 4 && bPlatz) Wahl.push_back({static_cast<int>(K), static_cast<float>(Rang * 10 + Gross * 3 + Zahl)});
		}
		std::stable_sort(Wahl.begin(), Wahl.end(), [](const FWahl& P, const FWahl& Q) { return P.Wert > Q.Wert; }); std::vector<FPoint> Schon;
		for (const FWahl& W : Wahl)
		{
			const FPoint P = Kno(W.K).P; bool bNah = false; for (const FPoint& Q : Schon) bNah = bNah || Weite(P, Q) < 75.f; if (bNah) continue; Schon.push_back(P); FKreuzung& X = A[static_cast<size_t>(W.K)]; X.bAmpel = true;
			// Die beiden Arme, die sich am besten gegenueberliegen, fahren zusammen, alle anderen in der zweiten Phase
			float Best = -1e9f; size_t B1 = 0, B2 = 0; for (size_t I = 0; I < X.Arme.size(); ++I) for (size_t J = I + 1; J < X.Arme.size(); ++J) { const FStrasse &R = Str(X.Arme[I].Strasse), &T = Str(X.Arme[J].Strasse); if (!Faehrt(R) || !Faehrt(T)) continue; const float N = -std::cos(Drehung(X.Arme[I].Winkel - X.Arme[J].Winkel)) * 4.f + static_cast<float>(R.Rang + T.Rang); if (N > Best) { Best = N; B1 = I; B2 = J; } }
			for (size_t I = 0; I < X.Arme.size(); ++I) X.Arme[I].Gruppe = (I == B1 || I == B2 ? 0 : 1) ^ (W.K & 1);
		}
		return A;
	}();
	return V;
}
const FKreuzung& Kreuz(int K) { return Alle()[static_cast<size_t>(K)]; }
const FArm& Arm(int K, int I) { return Kreuz(K).Arme[static_cast<size_t>(I)]; }
int Armnummer(int K, int Strasse, bool bAnfang) { const FKreuzung& X = Kreuz(K); for (size_t I = 0; I < X.Arme.size(); ++I) if (X.Arme[I].Strasse == Strasse && X.Arme[I].bAnfang == bAnfang) return static_cast<int>(I); return 0; }
/** Reihe von Punkten neben der Mitte, Von und Bis in Laufrichtung gemessen. Knicke auf Gehrung, dazwischen hoechstens acht Meter. */
std::vector<FPoint> Parallel(const FStrasse& G, bool bVor, float Von, float Bis, float Quer)
{
	std::vector<FPoint> V; const float L = G.Lang(); if (Bis < Von + .5f) Bis = std::min(L, Von + .5f);
	std::vector<float> S; for (const float X : G.S) { const float T = bVor ? X : L - X; if (T > Von + .8f && T < Bis - .8f) S.push_back(T); } std::sort(S.begin(), S.end()); S.push_back(Bis); float Vor = Von;
	for (const float T : S)
	{
		const int N = std::max(1, static_cast<int>(std::ceil((T - Vor) / 8.f)));
		for (int I = 1; I <= N; ++I)
		{
			const float U = Vor + (T - Vor) * static_cast<float>(I) / static_cast<float>(N); const FStelle M = Stelle(G, bVor, U), P = Stelle(G, bVor, std::max(0.f, U - .4f)), Q = Stelle(G, bVor, std::min(L, U + .4f)); FPoint D{P.V.X + Q.V.X, P.V.Y + Q.V.Y}; const float W = std::hypot(D.X, D.Y); D = W > .2f ? FPoint{D.X / W, D.Y / W} : M.V;
			V.push_back(Plus(M.P, Rechts(D), Quer));
		}
		Vor = T;
	}
	return V;
}
}

float Spur(const FStrasse& G) { switch (G.Klasse) { case EKlasse::Boulevard: return 3.7f; case EKlasse::Werk: return 2.5f; case EKlasse::Allee: return 2.4f; case EKlasse::Neben: return 1.75f; case EKlasse::Gasse: return .8f; case EKlasse::Treppe: return 0.f; default: return 2.1f; } }
bool Faehrt(const FStrasse& G) { return G.Klasse != EKlasse::Gasse && G.Klasse != EKlasse::Treppe; }
float Ecke(int K, int I) { return Arm(K, I).Ecke; }
bool Ampel(int K) { return Kreuz(K).bAmpel; }
int Gruppe(int K, int I) { return Arm(K, I).Gruppe; }
FHalt Halt(int K, int I) { const FArm& A = Arm(K, I); const FStrasse& G = Str(A.Strasse); const FStelle X = Stelle(G, A.bAnfang, std::min(A.Ecke + kLinie, G.Lang() * .48f)); return {X.P, {-X.V.X, -X.V.Y}}; }

const FStrasse& Auf(FFahrt F) { return Str(F.Strasse); }
int Ziel(FFahrt F) { return F.bVor ? Str(F.Strasse).B : Str(F.Strasse).A; }
int Zielarm(FFahrt F) { return Armnummer(Ziel(F), F.Strasse, !F.bVor); }
int Startarm(FFahrt F) { return Armnummer(F.bVor ? Str(F.Strasse).A : Str(F.Strasse).B, F.Strasse, F.bVor); }
std::vector<FFahrt> Weiter(FFahrt F)
{
	std::vector<FFahrt> V; const int An = Zielarm(F); const FKreuzung& X = Kreuz(Ziel(F));
	for (size_t I = 0; I < X.Arme.size(); ++I) if (static_cast<int>(I) != An && Faehrt(Str(X.Arme[I].Strasse)) && (X.Arme[I].bAnfang || !Einbahn(X.Arme[I].Strasse))) V.push_back({X.Arme[I].Strasse, X.Arme[I].bAnfang});
	if (V.empty()) V.push_back({F.Strasse, !F.bVor}); // Einbahnstrassen enden nie so, das prueft der Test
	return V;
}
bool Sackgasse(FFahrt F) { const std::vector<FFahrt> V = Weiter(F); return V.size() == 1 && V[0].Strasse == F.Strasse && V[0].bVor != F.bVor; }
int Wende(FFahrt Von, FFahrt Nach)
{
	if (Von.Strasse == Nach.Strasse && Von.bVor != Nach.bVor) return 3;
	const FKreuzung& X = Kreuz(Ziel(Von)); int Zahl = 0; for (const FArm& I : X.Arme) Zahl += Faehrt(Str(I.Strasse)); if (Zahl <= 2) return 0; // nur ein Knick: Da blinkt keiner
	const float W = Drehung(X.Arme[static_cast<size_t>(Startarm(Nach))].Winkel - X.Arme[static_cast<size_t>(Zielarm(Von))].Winkel - kPi); return std::abs(W) < .62f ? 0 : W > 0.f ? 1 : 3;
}
std::vector<FPoint> Spurweg(FFahrt F, float Ab)
{
	const FStrasse& G = Auf(F); const float L = G.Lang(), Von = std::max(Ab, Ecke(F.bVor ? G.A : G.B, Startarm(F)));
	return Parallel(G, F.bVor, Von, std::max(Von + .5f, L - Ecke(Ziel(F), Zielarm(F))), QuerVon(F.Strasse));
}
std::vector<FPoint> Bogen(FFahrt Von, FFahrt Nach)
{
	const FStrasse &G = Auf(Von), &H = Auf(Nach); const FStelle A = Stelle(G, Von.bVor, G.Lang() - Ecke(Ziel(Von), Zielarm(Von))), B = Stelle(H, Nach.bVor, Ecke(Nach.bVor ? H.A : H.B, Startarm(Nach)));
	const FPoint P0 = Plus(A.P, Rechts(A.V), QuerVon(Von.Strasse)), P3 = Plus(B.P, Rechts(B.V), QuerVon(Nach.Strasse)); const float D = Weite(P0, P3), W = std::min(2.9f, std::abs(Drehung(std::atan2(B.V.Y, B.V.X) - std::atan2(A.V.Y, A.V.X))));
	const bool bZurueck = Von.Strasse == Nach.Strasse && Von.bVor != Nach.bVor; const float Zug = bZurueck ? 8.f : W < .05f ? D / 3.f : 4.f / 3.f * std::tan(W / 4.f) * D / (2.f * std::sin(W / 2.f)); const FPoint P1 = Plus(P0, A.V, Zug), P2 = Plus(P3, B.V, -Zug);
	const int N = bZurueck ? 12 : std::clamp(static_cast<int>(D / 1.3f), 2, 14); std::vector<FPoint> V;
	for (int I = 1; I <= N; ++I) { const float T = static_cast<float>(I) / static_cast<float>(N), U = 1.f - T, C0 = U * U * U, C1 = 3.f * U * U * T, C2 = 3.f * U * T * T, C3 = T * T * T; V.push_back({P0.X * C0 + P1.X * C1 + P2.X * C2 + P3.X * C3, P0.Y * C0 + P1.Y * C1 + P2.Y * C2 + P3.Y * C3}); }
	return V;
}
FFahrt Nahe(FPoint P, FPoint Blick, float& Ab, float Weit)
{
	const netz::FNah N = netz::Nah(P, Weit, true); if (N.Strasse < 0 || !Faehrt(Str(N.Strasse))) return {}; const FStrasse& G = Str(N.Strasse); const FPoint V = netz::Bei(G, N.S).V; FFahrt F{N.Strasse, V.X * Blick.X + V.Y * Blick.Y >= 0.f};
	const float L = G.Lang(), Von = Ecke(F.bVor ? G.A : G.B, Startarm(F)), Bis = L - Ecke(Ziel(F), Zielarm(F)) - 3.f; Ab = F.bVor ? N.S : L - N.S; Ab = std::max(Von, std::min(Ab, Bis)); return F;
}
bool Schnell(FFahrt F) { return !Stadt(F.Strasse) && Auf(F).Klasse == EKlasse::Boulevard; }
bool Bahn(FFahrt F) { return !Stadt(F.Strasse); }
FFahrt NaheBahn(FPoint P, float& Ab, float Weit)
{
	FFahrt F; float Best = Weit; const FAlles& A = Alles(); for (size_t I = static_cast<size_t>(A.Stadt); I < A.S.size(); ++I) { if (A.S[I].Klasse != EKlasse::Boulevard) continue; const FStrasse& G = A.S[I]; for (size_t J = 1; J + 1 < G.P.size(); ++J) if (const float D = Weite(G.P[J], P); D < Best) { Best = D; F = {static_cast<int>(I), true}; Ab = G.S[J]; } }
	return F;
}
FFahrt Voraus(FPoint P, FPoint Blick, float Weit, bool bEntgegen, float& Ab, bool bBahn)
{
	float S = 0.f; FFahrt F;
	if (bBahn) { F = NaheBahn(P, S, 40.f); if (F.Da()) { const FPoint V = netz::Bei(Auf(F), S).V; if (V.X * Blick.X + V.Y * Blick.Y < 0.f) { FFahrt N; float Best = 60.f; for (size_t I = static_cast<size_t>(Alles().Stadt); I < Alles().S.size(); ++I) { const FStrasse& G = Alles().S[I]; if (G.Klasse != EKlasse::Boulevard) continue; for (size_t J = 1; J + 1 < G.P.size(); ++J) { const FPoint U = netz::Bei(G, G.S[J]).V; if (const float D = Weite(G.P[J], P); D < Best && U.X * Blick.X + U.Y * Blick.Y > 0.f) { Best = D; N = {static_cast<int>(I), true}; S = G.S[J]; } } } F = N; } } }
	else F = Nahe(P, Blick, S, 40.f);
	if (!F.Da()) return {};
	float Rest = Weit; for (int Runde = 0; Runde < 40 && Rest > Auf(F).Lang() - S; ++Runde)
	{
		Rest -= Auf(F).Lang() - S; S = 0.f; const std::vector<FFahrt> V = Weiter(F); if (Sackgasse(F)) return {};
		const FStelle An = Stelle(Auf(F), F.bVor, Auf(F).Lang()); FFahrt Best; float Gerade = -2.f; for (const FFahrt& N : V) { const FStelle X = Stelle(Auf(N), N.bVor, 0.f); const float D = An.V.X * X.V.X + An.V.Y * X.V.Y + (bBahn && Schnell(N) ? 2.f : 0.f); if (D > Gerade) { Gerade = D; Best = N; } } F = Best;
	}
	S += Rest; if (S > Auf(F).Lang()) return {};
	if (bEntgegen && Einbahn(F.Strasse))
	{
		// Die Gegenfahrbahn ist eine eigene Strasse daneben
		const FStelle X = Stelle(Auf(F), F.bVor, S); FFahrt N; float Best = 45.f; for (size_t I = static_cast<size_t>(Alles().Stadt); I < Alles().S.size(); ++I) { const FStrasse& G = Alles().S[I]; if (G.Klasse != EKlasse::Boulevard) continue; for (size_t J = 1; J + 1 < G.P.size(); ++J) if (const float D = Weite(G.P[J], X.P); D < Best) { const FPoint U = netz::Bei(G, G.S[J]).V; if (U.X * X.V.X + U.Y * X.V.Y < -.5f) { Best = D; N = {static_cast<int>(I), true}; Ab = G.S[J]; } } }
		return N;
	}
	if (bEntgegen) { F.bVor = !F.bVor; S = Auf(F).Lang() - S; }
	const float Von = Ecke(F.bVor ? Auf(F).A : Auf(F).B, Startarm(F)), Bis = Auf(F).Lang() - Ecke(Ziel(F), Zielarm(F)) - 3.f; Ab = std::max(Von, std::min(S, Bis)); return F;
}
bool Wartet(FFahrt Ich, int IchWende, FFahrt Er, int ErWende)
{
	const int K = Ziel(Ich); if (Ziel(Er) != K || Er == Ich) return false;
	const FArm &I = Arm(K, Zielarm(Ich)), &E = Arm(K, Zielarm(Er)); const float W = Drehung(E.Winkel - I.Winkel); // 0 bis Pi: von mir aus im Uhrzeigersinn weiter, also links
	if (std::abs(W) > 2.5f) return IchWende == 3 && ErWende != 3; // er kommt entgegen
	if (Ampel(K)) return false;
	const auto Rang = [](FFahrt F) { return Stadt(F.Strasse) ? Auf(F).Rang : Schnell(F) ? 9 : Auf(F).Klasse == EKlasse::Werk ? -1 : 4; }; const int RI = Rang(Ich), RE = Rang(Er);
	if (RI != RE) return RE > RI && !(IchWende == 1 && W < 0.f && RI >= 0); // wer rechts abbiegt, kommt dem von rechts nicht in die Quere
	return W < 0.f && IchWende != 1;
}
FFahrt Jagd(FFahrt F, FPoint Wohin)
{
	struct FSuche { FFahrt F, Erst; float Weg, Rest; bool bZu; }; std::vector<FSuche> V; const auto Rest = [&](FFahrt X) { return Weite(Kno(Ziel(X)).P, Wohin); };
	// Ziel ist die Strasse, an der er wirklich ist: Auf langen Strassen liegt sonst keine Kreuzung nah genug, und die Streife kreist nur drumherum
	const int Dort = netz::Nah(Wohin, 40.f, true).Strasse;
	for (const FFahrt& N : Weiter(F)) V.push_back({N, N, Auf(N).Lang(), Rest(N), false});
	for (int Runde = 0; Runde < 160; ++Runde)
	{
		int Best = -1; float D = 1e18f; for (size_t I = 0; I < V.size(); ++I) if (!V[I].bZu && V[I].Weg + V[I].Rest < D) { D = V[I].Weg + V[I].Rest; Best = static_cast<int>(I); } if (Best < 0) break;
		FSuche X = V[static_cast<size_t>(Best)]; if (Dort >= 0 ? X.F.Strasse == Dort : X.Rest < 45.f) return X.Erst; V[static_cast<size_t>(Best)].bZu = true;
		for (const FFahrt& N : Weiter(X.F)) { bool bDa = false; for (const FSuche& Y : V) bDa = bDa || Y.F == N; if (!bDa) V.push_back({N, X.Erst, X.Weg + Auf(N).Lang(), Rest(N), false}); }
	}
	float D = 1e18f; FFahrt Best = V[0].F; for (const FSuche& X : V) if (X.Rest < D) { D = X.Rest; Best = X.Erst; } return Best;
}
float Kurventempo(float Winkel, float Lang) { const float W = std::abs(Winkel); return W < .004f ? 1e6f : std::clamp(std::sqrt(330.f * std::max(.5f, Lang) * 100.f / W), 330.f, 1e6f); }

float Gehquer(const FStrasse& G, float Breite)
{
	if (G.Klasse == EKlasse::Gasse) return 1.5f + Breite * .9f; // am Rand entlang, knapp vor den Laternen
	if (G.Klasse == EKlasse::Treppe) return .3f + Breite * .7f;
	const float Von = G.Weg >= 1.9f ? 1.3f : G.Weg * .5f, Bis = std::max(Von, G.Weg - .45f); return G.Halb + Von + (Bis - Von) * Breite;
}
namespace
{
float Seitlich(const FGang& G) { return (G.bRechts ? 1.f : -1.f) * Gehquer(Str(G.Strasse), G.Breite); }
/** Ende des Gehwegs: Mitte des Ueberwegs. */
float Fussende(FFahrt F) { const FStrasse& G = Auf(F); return std::max(G.Lang() * .55f, G.Lang() - Ecke(Ziel(F), Zielarm(F)) - (Faehrt(G) ? kUeberweg : 0.f)); }
}
std::vector<FPoint> Gehweg(const FGang& G, float Ab)
{
	const FFahrt F{G.Strasse, G.bVor}; const FStrasse& R = Auf(F); const float Bis = Fussende(F), Von = std::clamp(Ab, R.Lang() - Fussende({G.Strasse, !G.bVor}), Bis); return Parallel(R, G.bVor, Von, Bis, Seitlich(G));
}
FGang Umecke(const FGang& G, std::vector<FPoint>& Punkte)
{
	const FFahrt F{G.Strasse, G.bVor}; const FKreuzung& X = Kreuz(Ziel(F)); const int An = Zielarm(F), N = static_cast<int>(X.Reihe.size()); int Wo = 0; for (int I = 0; I < N; ++I) if (X.Reihe[static_cast<size_t>(I)] == An) Wo = I;
	const FArm& Neu = X.Arme[static_cast<size_t>(X.Reihe[static_cast<size_t>((Wo + (G.bRechts ? N - 1 : 1)) % N)])]; const FGang H{Neu.Strasse, Neu.bAnfang, G.bRechts, G.Breite};
	const FStrasse &R = Str(G.Strasse), &T = Str(H.Strasse); const FStelle A = Stelle(R, G.bVor, Fussende(F)), B = Stelle(T, H.bVor, T.Lang() - Fussende({H.Strasse, !H.bVor})); const FPoint P = Plus(A.P, Rechts(A.V), Seitlich(G)), Q = Plus(B.P, Rechts(B.V), Seitlich(H)); Punkte.clear();
	// Wo sich beide Gehsteige treffen, liegt die Hausecke daneben: dort herum statt durch die Wand
	const float Det = A.V.X * B.V.Y - A.V.Y * B.V.X; if (std::abs(Det) > .15f) { const float DX = Q.X - P.X, DY = Q.Y - P.Y, S = (DX * B.V.Y - DY * B.V.X) / Det, U = (DX * A.V.Y - DY * A.V.X) / Det; if (S > .3f && U < -.3f && S < 26.f && U > -26.f) Punkte.push_back(Plus(P, A.V, S)); }
	Punkte.push_back(Q); return H;
}
FGang Hinueber(const FGang& G, FPoint& Drueben) { FGang H = G; H.bRechts = !G.bRechts; const FStelle A = Stelle(Str(G.Strasse), G.bVor, Fussende({G.Strasse, G.bVor})); Drueben = Plus(A.P, Rechts(A.V), Seitlich(H)); return H; }
bool Uebergang(const FGang& G) { return Faehrt(Str(G.Strasse)); }
FGang NaheZuFuss(FPoint P, bool bVor, float& Ab, float Weit)
{
	const netz::FNah N = netz::Nah(P, Weit); Ab = 0.f; if (N.Strasse < 0) return {}; FGang G; G.Strasse = N.Strasse; G.bVor = bVor; G.bRechts = (N.Q >= 0.f) == bVor; Ab = bVor ? N.S : Str(N.Strasse).Lang() - N.S; return G;
}
bool AufFahrbahn(FPoint P, FPoint& Rand)
{
	const netz::FNah N = netz::Nah(P, 30.f, true); if (N.Strasse < 0) return false; const FStrasse& G = Str(N.Strasse); if (!Faehrt(G) || N.Weit > G.Halb + .1f) return false;
	const FGang H{N.Strasse, true, N.Q >= 0.f, .25f}; const float Bis = Fussende({N.Strasse, true}), Von = std::min(Bis, G.Lang() - Fussende({N.Strasse, false})); const FStelle A = Stelle(G, true, std::clamp(N.S, Von, Bis));
	Rand = Plus(A.P, Rechts(A.V), Seitlich(H)); return true;
}
FPoint Flucht(FPoint P, FPoint Weg, float Weit)
{
	const FPoint Frei{P.X + Weg.X * Weit, P.Y + Weg.Y * Weit}; FPoint Rand; const netz::FNah N = netz::Nah(P, 30.f, true);
	if (N.Strasse < 0 || !Faehrt(Str(N.Strasse)) || N.Weit > Str(N.Strasse).Halb + Str(N.Strasse).Weg + 1.f) return AufFahrbahn(Frei, Rand) ? Rand : Frei;
	if (AufFahrbahn(P, Rand)) return Rand; // erst einmal herunter von der Strasse
	const FStrasse& G = Str(N.Strasse); const FPoint V = netz::Bei(G, N.S).V; FGang H; H.Strasse = N.Strasse; H.bVor = V.X * Weg.X + V.Y * Weg.Y >= 0.f; H.bRechts = (N.Q >= 0.f) == H.bVor; H.Breite = .6f;
	const float Ab = H.bVor ? N.S : G.Lang() - N.S, Bis = Fussende({H.Strasse, H.bVor}), Von = std::min(Bis, G.Lang() - Fussende({H.Strasse, !H.bVor}));
	if (Ab + 2.5f > Bis) { std::vector<FPoint> Ecke0; Umecke(H, Ecke0); return Weite(P, Ecke0.front()) > 1.5f ? Ecke0.front() : Ecke0.back(); }
	const FStelle A = Stelle(G, H.bVor, std::clamp(Ab + Weit, Von, Bis)); return Plus(A.P, Rechts(A.V), Seitlich(H));
}
void Ausfahrt(FFahrt Von, FFahrt Nach, FPoint& Ort, FPoint& Richtung)
{
	const std::vector<FPoint> B = Bogen(Von, Nach); Ort = B.back(); Richtung = Stelle(Auf(Nach), Nach.bVor, Ecke(Nach.bVor ? Auf(Nach).A : Auf(Nach).B, Startarm(Nach))).V;
}
const std::vector<FTreff>& Treffs()
{
	static const std::vector<FTreff> Alle = []
	{
		std::vector<FPoint> Tueren; const auto Tuer = [&](FPoint P) { Tueren.push_back(Lage(P).Ort); };
		for (int I = 0; I < kLocations; ++I) { Tuer(Doorstep(I)); Tuer(Haustuer(I)); }
		for (size_t I = 0; I < Shops().size(); ++I) Tuer(ShopDoor(static_cast<int>(I)));
		for (size_t I = 0; I < Hideouts().size(); ++I) Tuer(HideoutDoor(static_cast<int>(I)));
		for (size_t I = 0; I < Estates().size(); ++I) Tuer(EstateDoor(static_cast<int>(I)));
		std::vector<FTreff> V; const auto Passt = [&](FPoint P, float Fern)
		{
			for (const FPoint& T : Tueren) if (Weite(T, P) < 2.6f) return false;
			for (const FTreff& T : V) if (Weite(T.P, P) < Fern) return false;
			const netz::FNah N = netz::Nah(P, 40.f); if (N.Strasse >= 0) { const FStrasse& G = Str(N.Strasse); if (N.Weit < G.Halb + (Faehrt(G) ? 1.7f : .9f)) return false; }
			return netz::AufPlatte(P) && netz::Frei(P, 1.1f) && !ring::ImWeg(P, 1.f);
		};
		// Hoechstens zwei Gruppen je Tuer, links und rechts daneben
		for (const FPoint& T : std::vector<FPoint>(Tueren)) { int Da = 0; for (float R = 3.2f; R < 13.f && Da < 2; R += .8f) for (int I = 0; I < 16 && Da < 2; ++I) { const float A = kPi * .125f * static_cast<float>(I); const FPoint P{T.X + std::cos(A) * R, T.Y + std::sin(A) * R}; if (Passt(P, 5.5f)) { V.push_back({P, false}); ++Da; } } }
		// Kundschaft vor den Marktstaenden, Eltern am Spielplatz, Leute am Pavillon. Vorn am Stand ist in der Stadt +Y
		int Lauf = 0; for (const netz::FFuellung& F : netz::Fuellungen())
		{
			const bool bMarkt = F.Art == netz::EFuellung::Marktstand; if (!bMarkt && F.Art != netz::EFuellung::Spielplatz && F.Art != netz::EFuellung::Pavillon) continue;
			if (++Lauf % (bMarkt ? 2 : 1) != 0) continue;
			const float A = F.Dreh * kPi / 180.f;
			for (const float W : {90.f, 60.f, 120.f, 270.f, 0.f, 180.f}) { const float B = A + W * kPi / 180.f, R = (std::fabs(std::sin(W * kPi / 180.f)) > .5f ? F.Breit : F.Lang) * .5f + 1.6f; const FPoint P{F.P.X + std::cos(B) * R, F.P.Y + std::sin(B) * R}; if (Passt(P, 6.f)) { V.push_back({P, false}); break; } if (bMarkt && W > 100.f) break; }
		}
		int Nr = 0; for (const netz::FHafengut& G : netz::Hafengut()) if ((G.Art == 3 || G.Art == 6) && ++Nr % 3 == 0) for (int I = 0; I < 12; ++I) { const float A = kPi / 6.f * static_cast<float>(I); const FPoint P{G.P.X + std::cos(A) * 2.4f, G.P.Y + std::sin(A) * 2.4f}; if (Passt(P, 20.f)) { V.push_back({P, true}); break; } }
		return V;
	}();
	return Alle;
}
}
