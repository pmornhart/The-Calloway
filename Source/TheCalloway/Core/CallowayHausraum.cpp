#include "CallowayHausraum.h"

namespace calloway::hausraum
{
static FOrt Viertel(FOrt P, int N) { for (N &= 3; N > 0; --N) P = {-P.Y, P.X}; return P; }
FOrt FPlan::Rein(FOrt P) const { return Viertel({P.X - Mitte.X, P.Y - Mitte.Y}, Dreh); }
FOrt FPlan::Raus(FOrt P) const { const FOrt Q = Viertel(P, 4 - (Dreh & 3)); return {Q.X + Mitte.X, Q.Y + Mitte.Y}; }
FKasten FPlan::Rein(const FKasten& K) const
{
	const FOrt A = Rein(FOrt{K.X0, K.Y0}), B = Rein(FOrt{K.X1, K.Y1}); return {std::min(A.X, B.X), std::max(A.X, B.X), std::min(A.Y, B.Y), std::max(A.Y, B.Y), K.Z0, K.Z1};
}
namespace
{
struct FSuche
{
	const orte::FHaus& H; orte::FWege W; FOrt Tuer{0.f, 110.f};
	explicit FSuche(const orte::FHaus& In) : H(In), W(In) { while (Tuer.Y < 320.f && !orte::Frei(H, Tuer)) Tuer.Y += 15.f; }
	bool Geht(FOrt P) { return orte::Drin(H, P, 60.f) && orte::Frei(H, P) && orte::UnterDach(H, P) && W.Kommt(Tuer, P, 30.f); }
	/** Freie Stelle neben einem Sitz, von der aus man sich setzt. */
	bool Neben(FOrt Sitz, float Blick, FOrt& Aus)
	{
		for (const float Weit : {62.f, 74.f, 88.f, 104.f, 122.f}) for (int I = 0; I < 24; ++I) { const FOrt P = raum::Voran(Sitz, Blick + 15.f * static_cast<float>((I + 1) / 2) * (I % 2 ? 1.f : -1.f), Weit); if (Geht(P)) { Aus = P; return true; } }
		return false;
	}
	/** Ist hier Platz fuer zwei Leute und die Kamera? L laengs der Achse der beiden, B quer. */
	bool Leer(FOrt M, bool bQuer, float L, float B) const
	{
		for (float A = -L; A <= L + .1f; A += L / 4.f) for (float C = -B; C <= B + .1f; C += B / 2.f) { const FOrt P = bQuer ? FOrt{M.X + C, M.Y + A} : FOrt{M.X + A, M.Y + C}; if (!orte::Drin(H, P, 40.f) || !orte::UnterDach(H, P) || !orte::Frei(H, P, 26.f)) return false; }
		return true;
	}
};
}
FPlan Plan(const orte::FHaus& H, int Art, bool bWirt)
{
	FPlan P; if (!H.bBegehbar) return P;
	FSuche S(H); bool bDa = false; FOrt Er{}, Ich{}, ErVor{}, IchVor{}; int SitzEr = -1, SitzIch = -1;
	const auto Achse = [&](FOrt Wer, FOrt Gegen) { const float G = raum::Richtung(Gegen, Wer); P.Dreh = static_cast<int>(std::lround((180.f - G) / 90.f)) & 3; P.Mitte = {(Wer.X + Gegen.X) * .5f, (Wer.Y + Gegen.Y) * .5f}; };
	if (Art < 2)
	{	// Ein Tisch des Hauses, an dem sich zwei gegenuebersitzen
		float Best = 1e9f; for (int A = 0; A < H.Sitze.N; ++A) for (int B = 0; B < H.Sitze.N; ++B) if (A != B)
		{
			const orte::FSitz &X = H.Sitze[A], &Y = H.Sitze[B]; const FOrt PX{X.X, X.Y}, PY{Y.X, Y.Y}; const float D = raum::Weite(PX, PY); if (D < 100.f || D > 160.f || std::abs(X.H - 47.f) > 2.f || std::abs(Y.H - 47.f) > 2.f) continue;
			if (std::abs(raum::Drehung(raum::Richtung(PX, PY), X.Blick)) > 12.f || std::abs(raum::Drehung(raum::Richtung(PY, PX), Y.Blick)) > 12.f || std::abs(std::remainder(raum::Richtung(PX, PY), 90.f)) > 3.f) continue;
			FOrt VX, VY; if (!S.Neben(PX, X.Blick, VX) || !S.Neben(PY, Y.Blick, VY)) continue;
			const float Wert = (X.bGast ? 0.f : 1.f) + (Y.bGast ? 0.f : 1.f) + std::abs(PX.Y + PY.Y - H.Tief) * .0001f + (PX.Y > PY.Y ? 0.f : .01f) + (PX.X < PY.X ? 0.f : .001f); if (Wert >= Best) continue;
			Best = Wert; bDa = P.bTisch = true; SitzEr = A; SitzIch = B; Er = PX; Ich = PY; ErVor = VX; IchVor = VY;
		}
		if (bDa) Achse(Er, Ich);
	}
	if (!bDa && Art >= 2 && bWirt && H.bTheke)
	{	// Hinter der eigenen Theke, Lucian steht davor
		Er = {H.Wirt.X, H.Wirt.Y}; Ich = {H.Kunde.X, H.Kunde.Y}; if (S.Geht(Ich) && std::abs(std::remainder(raum::Richtung(Ich, Er), 90.f)) < 20.f) { bDa = P.bTheke = true; Achse(Er, Ich); }
	}
	if (!bDa)
	{	// Sonst ein freies Stueck Boden: der andere steht weiter hinten, Lucian kommt von der Tuer
		float Best = 1e9f; const float L = Art < 2 ? 130.f : 120.f, B = Art < 2 ? 62.f : 40.f, Halb = Art < 2 ? 60.f : 84.f;
		for (float Y = 200.f; Y < H.Tief - 90.f; Y += 25.f) for (float X = -H.Breit * .5f + 90.f; X < H.Breit * .5f - 80.f; X += 25.f) for (const bool bQuer : {true, false})
		{
			const FOrt M{X, Y}; if (raum::Weite(M, S.Tuer) < 230.f || (std::abs(X) < 90.f && Y < 380.f) || !S.Leer(M, bQuer, L, B)) continue;
			float Luft = 0.f; for (const float R : {1.35f, 1.7f, 2.1f}) if (S.Leer(M, bQuer, L * R, B * R)) Luft += 1.f; // Platz fuer die Kamera
			const float Wert = std::abs(Y - H.Tief * .45f) / 500.f + std::abs(X) / 900.f - Luft * .7f + (bQuer ? 0.f : .15f); if (Wert >= Best || !S.Geht(M)) continue;
			Best = Wert; bDa = true; if (bQuer) { Er = {X, Y + Halb}; Ich = {X, Y - Halb}; } else { const float V = X > 0.f ? 1.f : -1.f; Er = {X + Halb * V, Y}; Ich = {X - Halb * V, Y}; }
		}
		if (!bDa) return P;
		Achse(Er, Ich); P.bEigener = Art < 2; if (P.bEigener && (!S.Neben(Er, 90.f, ErVor) || !S.Neben(Ich, 90.f, IchVor))) return P;
	}
	P.Haus = &H; const auto Hin = [&P](FOrt Ort, float Blick, EHalt Halt, FOrt Vor) { return FPlatz{P.Rein(Ort), P.Winkel(Blick), Halt, P.Rein(Vor)}; };
	const float BlickEr = raum::Richtung(Er, Ich), BlickIch = raum::Richtung(Ich, Er); const EHalt Halt = P.bTisch ? EHalt::Sitz : P.bEigener ? EHalt::Stuhl : EHalt::Steht;
	P.Andere = Hin(Er, BlickEr, Halt, Halt == EHalt::Steht ? Er : ErVor); P.Lucian = Hin(Ich, BlickIch, Halt, Halt == EHalt::Steht ? Ich : IchVor);
	// Raum, in dem gespielt wird
	P.X0 = P.Y0 = 1e9f; P.X1 = P.Y1 = -1e9f; P.Hoch = 1e9f; for (const orte::FFlur& F : H.Flur) if (F.bDach) { const FKasten K = P.Rein(FKasten{F.X0, F.X1, F.Y0, F.Y1, 0.f, F.H}); P.X0 = std::min(P.X0, K.X0); P.X1 = std::max(P.X1, K.X1); P.Y0 = std::min(P.Y0, K.Y0); P.Y1 = std::max(P.Y1, K.Y1); if (F.H > 0.f) { const FOrt M = P.Mitte; if (M.X > F.X0 && M.X < F.X1 && M.Y > F.Y0 && M.Y < F.Y1) P.Hoch = std::min(P.Hoch, F.H); } }
	if (P.Hoch > 1e8f) P.Hoch = 300.f;
	P.Tuer = P.Rein(FOrt{0.f, 0.f}); P.Davor = P.Rein(S.Tuer); P.TuerBlick = P.Winkel(90.f);
	for (const orte::TStueck<FKasten>* T : {&H.Huelle, &H.Hind}) for (const FKasten& K : *T) if (K.Z1 > 25.f && K.Z0 < 200.f) P.Moebel.push_back(P.Rein(K));
	if (P.bEigener) P.Moebel.push_back(raum::Um({0.f, 0.f}, 40.f, 74.f));
	// Wo Lucian durchatmet: am Tisch, sonst auf dem naechsten Sitz des Hauses, zuletzt auf einem eigenen Stuhl
	if (Art < 2) P.Sitz = P.Lucian;
	else
	{
		float Best = 1e9f; for (int I = 0; I < H.Sitze.N; ++I) { const orte::FSitz& Q = H.Sitze[I]; const FOrt O{Q.X, Q.Y}; FOrt V; const float D = raum::Weite(O, P.Mitte) + (Q.H > 56.f ? 900.f : 0.f); if (D < Best && S.Neben(O, Q.Blick, V)) { Best = D; SitzIch = I; P.Sitz = Hin(O, Q.Blick, Q.H > 70.f ? EHalt::Hocker : EHalt::Sitz, V); } }
		if (Best > 1e8f) { const FOrt O = raum::Voran(Ich, BlickEr + 70.f, 90.f); P.Sitz = Hin(O, raum::Richtung(O, Er), EHalt::Stuhl, Ich); }
	}
	// Andere Leute der Geschichte: zuerst auf freie Stuehle, dann im Raum verteilt, mit Blick in die Mitte
	for (int I = 0; I < H.Sitze.N; ++I) if (const orte::FSitz& Q = H.Sitze[I]; I != SitzEr && I != SitzIch && Q.H < 90.f) { const FOrt O{Q.X, Q.Y}; FOrt V; if (S.Neben(O, Q.Blick, V)) P.Gaeste.push_back(Hin(O, Q.Blick, Q.H > 70.f ? EHalt::Hocker : EHalt::Sitz, V)); }
	std::vector<FOrt> Steht; for (const float Ring : {235.f, 300.f, 370.f, 450.f, 540.f, 650.f, 780.f}) for (int I = 0; I < 16 && P.Gaeste.size() < 14; ++I)
	{
		const FOrt O = raum::Voran(P.Mitte, BlickEr + 180.f + 22.5f * static_cast<float>((I + 1) / 2) * (I % 2 ? 1.f : -1.f), Ring); if (raum::Weite(O, S.Tuer) < 160.f || (std::abs(O.X) < 70.f && O.Y < P.Mitte.Y) || !S.Geht(O)) continue;
		if (std::any_of(Steht.begin(), Steht.end(), [O](FOrt Q) { return raum::Weite(O, Q) < 115.f; })) continue;
		bool bSitz = false; for (int K = 0; K < H.Sitze.N; ++K) bSitz = bSitz || raum::Weite(O, {H.Sitze[K].X, H.Sitze[K].Y}) < 85.f; if (bSitz) continue;
		Steht.push_back(O); P.Gaeste.push_back(Hin(O, raum::Richtung(O, P.Mitte), EHalt::Steht, O));
	}
	return P;
}
}
