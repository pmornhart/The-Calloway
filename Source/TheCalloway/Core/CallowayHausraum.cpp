#include "CallowayHausraum.h"
#include <map>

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
	// Welche Kaesten liegen in der Naehe? Sonst fragt Leer bei jedem Punkt das ganze Haus ab, das dauerte beim ersten Betreten eine Drittelsekunde.
	static constexpr float kFach = 100.f, kUm = 26.f; int FX = 0, FY = 0; std::vector<std::vector<FKasten>> Fach;
	void Lege()
	{
		FX = static_cast<int>((H.Breit + 400.f) / kFach) + 1; FY = static_cast<int>((H.Tief + 400.f) / kFach) + 1; Fach.resize(static_cast<size_t>(FX) * static_cast<size_t>(FY));
		const auto Nr = [](float V, int N) { return std::clamp(static_cast<int>(std::floor(V / kFach)), 0, N - 1); };
		for (const orte::TStueck<FKasten>* T : {&H.Huelle, &H.Hind}) for (const FKasten& K : *T)
			for (int Y = Nr(K.Y0 - kUm - 1.f + 200.f, FY); Y <= Nr(K.Y1 + kUm + 1.f + 200.f, FY); ++Y) for (int X = Nr(K.X0 - kUm - 1.f + H.Breit * .5f + 200.f, FX); X <= Nr(K.X1 + kUm + 1.f + H.Breit * .5f + 200.f, FX); ++X) Fach[static_cast<size_t>(X + Y * FX)].push_back(K);
	}
	/** Dasselbe wie orte::Frei(H, P, kUm), nur schneller. */
	bool Frei(FOrt P) const
	{
		const int X = static_cast<int>(std::floor((P.X + H.Breit * .5f + 200.f) / kFach)), Y = static_cast<int>(std::floor((P.Y + 200.f) / kFach)); if (X < 0 || Y < 0 || X >= FX || Y >= FY) return orte::Frei(H, P, kUm);
		for (const FKasten& K : Fach[static_cast<size_t>(X + Y * FX)]) if (orte::Stoesst(K, P, kUm)) return false;
		return true;
	}
	explicit FSuche(const orte::FHaus& In) : H(In), W(In) { Lege(); while (Tuer.Y < 320.f && !orte::Frei(H, Tuer)) Tuer.Y += 15.f; }
	bool Geht(FOrt P) { return orte::Drin(H, P, 60.f) && orte::Frei(H, P) && orte::UnterDach(H, P) && W.Kommt(Tuer, P, 30.f); }
	/** Freie Stelle neben einem Sitz, von der aus man sich setzt. */
	bool Neben(FOrt Sitz, float Blick, FOrt& Aus)
	{
		for (const float Weit : {62.f, 74.f, 88.f, 104.f, 122.f}) for (int I = 0; I < 24; ++I) { const FOrt P = raum::Voran(Sitz, Blick + 15.f * static_cast<float>((I + 1) / 2) * (I % 2 ? 1.f : -1.f), Weit); if (Geht(P)) { Aus = P; return true; } }
		return false;
	}
	/** Neben dem Stuhl am Tisch der Szene, an dem noch niemand vorbei muss. */
	bool AmTisch(FOrt Wer, FOrt Gegen, FOrt& Aus)
	{
		const float G = raum::Richtung(Gegen, Wer); for (const float Seite : {90.f, -90.f}) for (const float Weit : {74.f, 84.f, 96.f, 108.f}) { const FOrt P = raum::Voran(raum::Voran(Wer, G, 20.f), G + Seite, Weit); if (Geht(P)) { Aus = P; return true; } } return false;
	}
	/** Ist hier Platz fuer zwei Leute und die Kamera? L laengs der Achse der beiden, B quer. */
	bool Leer(FOrt M, bool bQuer, float L, float B) const
	{
		for (float A = -L; A <= L + .1f; A += L / 4.f) for (float C = -B; C <= B + .1f; C += B / 2.f) { const FOrt P = bQuer ? FOrt{M.X + C, M.Y + A} : FOrt{M.X + A, M.Y + C}; if (!orte::Drin(H, P, 40.f) || !orte::UnterDach(H, P) || !Frei(P)) return false; }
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
			FOrt VX, VY; if (!S.AmTisch(PX, PY, VX) || !S.AmTisch(PY, PX, VY)) continue;
			const float Wert = (X.bGast ? 0.f : 1.f) + (Y.bGast ? 0.f : 1.f) + std::abs(PX.Y + PY.Y - H.Tief) * .0001f + (PX.Y > PY.Y ? 0.f : .01f) + (PX.X < PY.X ? 0.f : .001f); if (Wert >= Best) continue;
			Best = Wert; bDa = true; SitzEr = A; SitzIch = B; Er = PX; Ich = PY; ErVor = VX; IchVor = VY;
		}
		if (bDa) { Achse(Er, Ich); const FOrt M = P.Mitte; const float G = raum::Richtung(M, Er); Er = raum::Voran(M, G, 60.f); Ich = raum::Voran(M, G + 180.f, 60.f); }
	}
	if (Art == 3)
	{	// Zwei freie Plaetze nebeneinander in einer Reihe, der Gang auf Lucians Seite. Der andere sitzt links von ihm, wohin die Waffe in der rechten Hand zeigt.
		float Best = 1e9f; for (int A = 0; A < H.Sitze.N; ++A) for (int B = 0; B < H.Sitze.N; ++B) if (A != B)
		{
			const orte::FSitz &X = H.Sitze[A], &Y = H.Sitze[B]; const FOrt PX{X.X, X.Y}, PY{Y.X, Y.Y}; const float D = raum::Weite(PX, PY); if (X.bGast || Y.bGast || D < 52.f || D > 76.f || std::abs(raum::Drehung(X.Blick, Y.Blick)) > 2.f || std::abs(raum::Drehung(Y.Blick - 90.f, raum::Richtung(PY, PX))) > 3.f) continue;
			FOrt V; if (!S.Neben(PY, Y.Blick, V)) continue;
			const float Wert = raum::Weite(PY, V); if (Wert >= Best) continue; Best = Wert; bDa = true; SitzEr = A; SitzIch = B; Er = PX; Ich = PY; IchVor = V; ErVor = PX;
		}
		if (!bDa) return P;
		Achse(Er, Ich);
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
			const FOrt M{X, Y}; if (raum::Weite(M, S.Tuer) < 230.f || (std::abs(X) < 90.f && Y < 380.f)) continue;
			const auto Rang = [&](float Raum) { return std::abs(Y - H.Tief * .45f) / 500.f + std::abs(X) / 900.f - Raum * .7f + (bQuer ? 0.f : .15f); };
			if (Rang(3.f) >= Best || !S.Leer(M, bQuer, L, B)) continue; // selbst mit viel Platz nicht besser: gar nicht erst nachmessen
			float Luft = 0.f; for (const float R : {1.35f, 1.7f, 2.1f}) if (S.Leer(M, bQuer, L * R, B * R)) Luft += 1.f; // Platz fuer die Kamera
			const float Wert = Rang(Luft); if (Wert >= Best || !S.Geht(M)) continue;
			Best = Wert; bDa = true; if (bQuer) { Er = {X, Y + Halb}; Ich = {X, Y - Halb}; } else { const float V = X > 0.f ? 1.f : -1.f; Er = {X + Halb * V, Y}; Ich = {X - Halb * V, Y}; }
		}
		if (!bDa) return P;
		Achse(Er, Ich); if (Art < 2 && (!S.AmTisch(Er, Ich, ErVor) || !S.AmTisch(Ich, Er, IchVor))) return P;
	}
	P.Haus = &H; P.bTisch = Art < 2; P.bReihe = Art == 3; const auto Hin = [&P](FOrt Ort, float Blick, EHalt Halt, FOrt Vor) { return FPlatz{P.Rein(Ort), P.Winkel(Blick), Halt, P.Rein(Vor)}; };
	const float BlickEr = raum::Richtung(Er, Ich), BlickIch = raum::Richtung(Ich, Er); const EHalt Halt = P.bTisch ? EHalt::Stuhl : EHalt::Steht;
	P.Andere = Hin(Er, BlickEr, Halt, Halt == EHalt::Steht ? Er : ErVor); P.Lucian = Hin(Ich, BlickIch, Halt, Halt == EHalt::Steht ? Ich : IchVor);
	if (P.bReihe) { const float Vorn = H.Sitze[SitzIch].Blick; P.Andere = Hin(raum::Voran(Er, Vorn, 18.f), Vorn, EHalt::Sitz, ErVor); P.Lucian = Hin(raum::Voran(Ich, Vorn, 18.f), Vorn, EHalt::Sitz, IchVor); }
	// Raum, in dem gespielt wird
	P.X0 = P.Y0 = 1e9f; P.X1 = P.Y1 = -1e9f; P.Hoch = 1e9f; for (const orte::FFlur& F : H.Flur) if (F.bDach) { const FKasten K = P.Rein(FKasten{F.X0, F.X1, F.Y0, F.Y1, 0.f, F.H}); P.X0 = std::min(P.X0, K.X0); P.X1 = std::max(P.X1, K.X1); P.Y0 = std::min(P.Y0, K.Y0); P.Y1 = std::max(P.Y1, K.Y1); if (F.H > 0.f) { const FOrt M = P.Mitte; if (M.X > F.X0 && M.X < F.X1 && M.Y > F.Y0 && M.Y < F.Y1) P.Hoch = std::min(P.Hoch, F.H); } }
	if (P.Hoch > 1e8f) P.Hoch = 300.f;
	P.Tuer = P.Rein(FOrt{0.f, 0.f}); P.Davor = P.Rein(S.Tuer); P.TuerBlick = P.Winkel(90.f);
	for (const orte::TStueck<FKasten>* T : {&H.Huelle, &H.Hind}) for (const FKasten& K : *T) if (K.Z1 > 25.f && K.Z0 < 200.f && !(K.Z1 < 135.f && K.X1 - K.X0 < 160.f && K.Y1 - K.Y0 < 160.f && P.Weicht({(K.X0 + K.X1) * .5f, (K.Y0 + K.Y1) * .5f}, K.Z0))) P.Moebel.push_back(P.Rein(K));
	if (P.bTisch) P.Moebel.push_back(raum::Um({0.f, 0.f}, 40.f, 74.f));
	// Im Sitzen liegt die Huefte hinter dem Mittelpunkt der Figur, deshalb steht der ein Stueck vor der Sitzmitte
	const auto Drauf = [](FOrt O, const orte::FSitz& Q) { return raum::Voran(O, Q.Blick, Q.H > 70.f ? 14.f : 18.f); };
	// Wo Lucian durchatmet: am Tisch, sonst auf dem naechsten Sitz des Hauses, zuletzt auf einem eigenen Stuhl
	if (Art < 2 || P.bReihe) P.Sitz = P.Lucian;
	else
	{
		float Best = 1e9f; for (int I = 0; I < H.Sitze.N; ++I) { const orte::FSitz& Q = H.Sitze[I]; const FOrt O{Q.X, Q.Y}; FOrt V; const float D = raum::Weite(O, P.Mitte) + (Q.H > 56.f ? 900.f : 0.f); if (D < Best && S.Neben(O, Q.Blick, V)) { Best = D; SitzIch = I; P.Sitz = Hin(Drauf(O, Q), Q.Blick, Q.H > 70.f ? EHalt::Hocker : EHalt::Sitz, V); } }
		if (Best > 1e8f) { const FOrt O = raum::Voran(Ich, BlickEr + 70.f, 90.f); P.Sitz = Hin(O, raum::Richtung(O, Er), EHalt::Stuhl, Ich); }
	}
	// Andere Leute der Geschichte: zuerst auf freie Stuehle, dann im Raum verteilt, mit Blick in die Mitte
	for (int I = 0; I < H.Sitze.N; ++I) if (const orte::FSitz& Q = H.Sitze[I]; I != SitzEr && I != SitzIch && Q.H < 90.f) { const FOrt O{Q.X, Q.Y}; FOrt V; if (S.Neben(O, Q.Blick, V)) P.Gaeste.push_back(Hin(Drauf(O, Q), Q.Blick, Q.H > 70.f ? EHalt::Hocker : EHalt::Sitz, V)); }
	std::vector<FOrt> Steht; for (const float Ring : {235.f, 300.f, 370.f, 450.f, 540.f, 650.f, 780.f}) for (int I = 0; I < 16 && P.Gaeste.size() < 14; ++I)
	{
		const FOrt O = raum::Voran(P.Mitte, BlickEr + 180.f + 22.5f * static_cast<float>((I + 1) / 2) * (I % 2 ? 1.f : -1.f), Ring); if (raum::Weite(O, S.Tuer) < 160.f || (std::abs(O.X) < 70.f && O.Y < P.Mitte.Y) || !S.Geht(O)) continue;
		if (std::any_of(Steht.begin(), Steht.end(), [O](FOrt Q) { return raum::Weite(O, Q) < 115.f; })) continue;
		bool bSitz = false; for (int K = 0; K < H.Sitze.N; ++K) bSitz = bSitz || raum::Weite(O, {H.Sitze[K].X, H.Sitze[K].Y}) < 85.f; if (bSitz) continue;
		Steht.push_back(O); P.Gaeste.push_back(Hin(O, raum::Richtung(O, P.Mitte), EHalt::Steht, O));
	}
	return P;
}

// ---------------------------------------------------------------- Auskunft
const FPlan* Zu(const std::string& Name, int Art)
{
	if (!ImHaus(Name)) return nullptr;
	static std::map<std::string, FPlan> Alle; const std::string Key = Name + (Art < 2 ? "/0" : Art == 3 ? "/3" : "/2"); const auto I = Alle.find(Key); if (I != Alle.end()) return I->second ? &I->second : nullptr;
	const orte::FHaus* H = orte::Finde(Name.substr(5)); FPlan& P = Alle[Key]; if (H) P = Plan(*H, Art, Name[0] == 'w'); return P ? &P : nullptr;
}
/** Tuer, Grenzen und Kamera haengen am Haus, nicht an der Art. Es gilt der Plan, der gerade offen ist. */
static int Offen = 2;
static const FPlan* Jetzt(const std::string& Name) { const FPlan* P = Zu(Name, Offen); return P ? P : Zu(Name, Offen == 2 ? 0 : 2); }
FPlatz Gastgeber(const std::string& Name, int Art) { if (const FPlan* P = Zu(Name, Art)) return P->Andere; return raum::Gastgeber(Name, Art); }
FPlatz Lucian(const std::string& Name, int Art) { if (const FPlan* P = Zu(Name, Art)) return P->Lucian; return raum::Lucian(Name, Art); }
FPlatz Sitzplatz(const std::string& Name, int Art) { if (const FPlan* P = Zu(Name, Art)) return P->Sitz; return raum::Sitzplatz(Name, Art); }
std::vector<FPlatz> Gaeste(const std::string& Name, int Art) { if (const FPlan* P = Zu(Name, Art)) return P->Gaeste; return raum::Gaeste(Name, Art); }
std::vector<FKasten> Hindernisse(const std::string& Name, int Art, bool bStufen)
{
	const FPlan* P = Zu(Name, Art); if (!P) return raum::Hindernisse(Name, Art, bStufen);
	std::vector<FKasten> K = P->Moebel; if (P->bTisch) for (const FPlatz& X : {P->Lucian, P->Andere}) K.push_back(Um(Stuhl(X), 21.f, 96.f)); else if (P->Sitz.Halt == EHalt::Stuhl) K.push_back(Um(Stuhl(P->Sitz), 21.f, 96.f)); return K;
}
std::vector<FKasten> Huelle(const std::string& Name)
{
	const FPlan* P = Jetzt(Name); if (!P) return raum::Huelle(Name);
	const float A = 40.f, X0 = P->X0 - A, X1 = P->X1 + A, Y0 = P->Y0 - A, Y1 = P->Y1 + A, H = 420.f; return {{X0, X1, Y0, Y1, -30.f, 0.f}, {X0, P->X0, Y0, Y1, 0.f, H}, {P->X1, X1, Y0, Y1, 0.f, H}, {X0, X1, Y0, P->Y0, 0.f, H}, {X0, X1, P->Y1, Y1, 0.f, H}};
}
std::vector<FKasten> Hohes(const std::string& Name)
{
	const FPlan* P = Jetzt(Name); if (!P) return raum::Hohes(Name);
	std::vector<FKasten> K = P->Moebel; std::erase_if(K, [](const FKasten& X) { return X.Z1 < 100.f || X.X0 > 1100.f || X.X1 < -1100.f || X.Y0 > 1100.f || X.Y1 < -1100.f; }); return K;
}
FPlatz Eingang(const std::string& Name) { if (const FPlan* P = Jetzt(Name)) return {P->Davor, P->TuerBlick, EHalt::Steht, P->Davor}; return {kDavor, 180.f, EHalt::Steht, kDavor}; }
FOrt Hinaus(const std::string& Name) { if (const FPlan* P = Jetzt(Name)) return Voran({0.f, 0.f}, P->TuerBlick + 180.f, 1.f); return {1.f, 0.f}; }
FOrt Tuer(const std::string& Name) { if (const FPlan* P = Jetzt(Name)) return P->Tuer; return {kX - 28.f, kTuer.Y}; }
bool AnTuer(const std::string& Name, FOrt Q, float Weit) { if (const FPlan* P = Jetzt(Name)) return Weite(Q, P->Tuer) < Weit + 60.f; return raum::AnTuer(Q, Weit); }
bool InTuer(const std::string& Name, FOrt Q) { if (const FPlan* P = Jetzt(Name)) { const FOrt H = P->Raus(Q); return H.Y < 62.f && std::abs(H.X) < 90.f; } return raum::InTuer(Q); }
static const orte::FTun* Hinten(const FPlan& P, orte::EArt Art) { for (const orte::FTun& T : P.Haus->Tun) if (static_cast<orte::EArt>(T.Art) == Art) return &T; return nullptr; }
bool AnTreppe(const std::string& Name, FOrt Q) { if (const FPlan* P = Jetzt(Name)) { const orte::FTun* T = Hinten(*P, orte::EArt::Schlafzimmer); return T && Weite(Q, P->Rein(FOrt{T->X, T->Y})) < 120.f; } return Name == "Bar" && raum::AnTreppe(Q); }
bool AnBuero(const std::string& Name, FOrt Q) { if (const FPlan* P = Jetzt(Name)) { const orte::FTun* T = Hinten(*P, orte::EArt::Buero); return T && Weite(Q, P->Rein(FOrt{T->X, T->Y})) < 120.f; } return false; }
FPlatz VorTreppe(const std::string& Name, bool bBuero)
{
	if (const FPlan* P = Jetzt(Name)) { if (const orte::FTun* T = Hinten(*P, bBuero ? orte::EArt::Buero : orte::EArt::Schlafzimmer)) { const FOrt O = P->Rein(FOrt{T->X, T->Y}); return {O, P->Winkel(T->Blick + 180.f), EHalt::Steht, O}; } return Eingang(Name); }
	return {kFuss, 48.f, EHalt::Steht, kFuss};
}
std::vector<FPlatz> Hausleute(const std::string& Name, int Art, int Hoechstens)
{
	std::vector<FPlatz> R; const FPlan* P = Zu(Name, Art); if (!P) return R;
	const auto Geht = [&](FOrt O) { for (const FPlatz& X : {P->Lucian, P->Andere, P->Sitz}) if (Weite(O, X.Ort) < 150.f || Weite(O, X.Vor) < 90.f) return false; if (Weite(O, P->Davor) < 150.f) return false; return std::none_of(R.begin(), R.end(), [O](const FPlatz& X) { return Weite(O, X.Ort) < 80.f; }); };
	for (const orte::FMensch& M : P->Haus->Leute) if (const FOrt O = P->Rein(FOrt{M.X, M.Y}); static_cast<int>(R.size()) < Hoechstens && std::abs(M.Z) < 3.f && Geht(O)) R.push_back({O, P->Winkel(M.Blick), EHalt::Steht, O});
	for (const orte::FSitz& X : P->Haus->Sitze) if (const FOrt O = P->Rein(FOrt{X.X, X.Y}); X.bGast && static_cast<int>(R.size()) < Hoechstens && std::abs(X.H - 47.f) < 6.f && Geht(O)) R.push_back({Voran(O, P->Winkel(X.Blick), 18.f), P->Winkel(X.Blick), EHalt::Sitz, O});
	return R;
}
static bool Platz(const FPlan& P, const std::vector<FKasten>& K, FOrt Q, float R)
{
	if (Q.X < P.X0 + R || Q.X > P.X1 - R || Q.Y < P.Y0 + R || Q.Y > P.Y1 - R) return false;
	return std::none_of(K.begin(), K.end(), [Q, R](const FKasten& C) { const float X = Q.X - std::clamp(Q.X, C.X0, C.X1), Y = Q.Y - std::clamp(Q.Y, C.Y0, C.Y1); return X * X + Y * Y < R * R; });
}
static std::vector<FOrt> Suche(const FPlan* P, const std::vector<FKasten>& K, FOrt Von, FOrt Nach, float Rand)
{
	const float R = kMensch - 1.f, G = 15.f; const auto Gerade = [&](FOrt A, FOrt B) { const int N = 1 + static_cast<int>(Weite(A, B) / 6.f); for (int I = 1; I <= N; ++I) { const float T = static_cast<float>(I) / static_cast<float>(N); if (!Platz(*P, K, {A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}, R)) return false; } return true; };
	if (Gerade(Von, Nach)) return {Nach};
	// Nur der Teil des Hauses, der dafuer in Frage kommt
	const float X0 = std::max(P->X0, std::min(Von.X, Nach.X) - Rand), X1 = std::min(P->X1, std::max(Von.X, Nach.X) + Rand), Y0 = std::max(P->Y0, std::min(Von.Y, Nach.Y) - Rand), Y1 = std::min(P->Y1, std::max(Von.Y, Nach.Y) + Rand);
	const int NX = static_cast<int>((X1 - X0) / G) + 1, NY = static_cast<int>((Y1 - Y0) / G) + 1; if (NX < 2 || NY < 2) return {};
	const auto Ort = [&](int I) { return FOrt{X0 + G * static_cast<float>(I % NX), Y0 + G * static_cast<float>(I / NX)}; };
	std::vector<signed char> Merk(static_cast<size_t>(NX * NY), -1); const auto Frei = [&](int I) { signed char& F = Merk[static_cast<size_t>(I)]; if (F < 0) F = Platz(*P, K, Ort(I), R) ? 1 : 0; return F > 0; }; // erst nachsehen, wenn der Weg dort vorbeikommt
	const auto Nah = [&](FOrt Q) { int Best = -1; float W = 75.f; for (int I = 0; I < NX * NY; ++I) if (const float D = Weite(Q, Ort(I)); D < W && Frei(I)) { W = D; Best = I; } return Best; };
	const int A = Nah(Nach), B = Nah(Von); if (A < 0 || B < 0) return {};
	std::vector<float> Lang(Merk.size(), 1e9f); std::vector<int> Weiter(Merk.size(), -1); using FEin = std::pair<float, int>; std::priority_queue<FEin, std::vector<FEin>, std::greater<FEin>> Q; Lang[static_cast<size_t>(A)] = 0.f; Q.push({0.f, A});
	while (!Q.empty())
	{
		const auto [L, I] = Q.top(); Q.pop(); if (I == B) break; if (L > Lang[static_cast<size_t>(I)]) continue;
		for (int DY = -1; DY <= 1; ++DY) for (int DX = -1; DX <= 1; ++DX) { const int X = I % NX + DX, Y = I / NX + DY, N = X + Y * NX; if ((!DX && !DY) || X < 0 || Y < 0 || X >= NX || Y >= NY || Lang[static_cast<size_t>(N)] <= L) continue; if (const float M = L + (DX && DY ? 1.42f : 1.f) * G; M < Lang[static_cast<size_t>(N)] && Frei(N)) { Lang[static_cast<size_t>(N)] = M; Weiter[static_cast<size_t>(N)] = I; Q.push({M, N}); } }
	}
	if (Lang[static_cast<size_t>(B)] > 1e8f) return {};
	std::vector<FOrt> Roh; for (int I = B; I >= 0; I = Weiter[static_cast<size_t>(I)]) Roh.push_back(Ort(I)); Roh.push_back(Nach);
	std::vector<FOrt> W; FOrt Ich = Von; for (size_t I = 0; I < Roh.size();) { size_t J = I; for (size_t N = I + 1; N < Roh.size() && N < I + 80; ++N) if (Gerade(Ich, Roh[N])) J = N; W.push_back(Roh[J]); Ich = Roh[J]; I = J + 1; } return W;
}
std::vector<FOrt> Weg(const std::string& Name, const std::vector<FKasten>& K, FOrt Von, FOrt Nach)
{
	const FPlan* P = Jetzt(Name); if (!P) return raum::Weg(K, Von, Nach);
	std::vector<FOrt> W = Suche(P, K, Von, Nach, 500.f); return W.empty() ? Suche(P, K, Von, Nach, 5000.f) : W;
}
FOrt Davor(const std::string& Name, const std::vector<FKasten>& K, const FPlatz& X, FOrt Von)
{
	const FPlan* P = Jetzt(Name); if (!P) return raum::Davor(K, X, Von);
	for (const float Weit : {165.f, 145.f, 125.f, 105.f, 90.f, 78.f}) for (int I = 0; I < 35; ++I) { const FOrt S = Voran(X.Ort, X.Blick + 7.5f * static_cast<float>((I + 1) / 2) * (I % 2 ? 1.f : -1.f), Weit); if (Platz(*P, K, S, kMensch) && !Weg(Name, K, Von, S).empty()) return S; }
	return Voran(X.Ort, X.Blick, 120.f);
}
bool Daneben(const std::string& Name, const std::vector<FKasten>& K, FOrt A, FOrt B, float Seite, FOrt Von, FOrt& Hin)
{
	const FPlan* P = Jetzt(Name); const FOrt M{(A.X + B.X) * .5f, (A.Y + B.Y) * .5f}; const float Quer = Richtung(A, B) + 90.f;
	for (const float S : {Seite, -Seite}) for (const float Weit : {118.f, 135.f, 102.f, 155.f, 180.f}) for (const float Dreh : {0.f, 16.f, -16.f, 32.f, -32.f, 48.f, -48.f, 62.f, -62.f})
	{
		const FOrt Q = Voran(M, Quer + (S > 0.f ? 0.f : 180.f) + Dreh, Weit); if (Weite(Q, A) < 78.f || Weite(Q, B) < 78.f || !(P ? Platz(*P, K, Q, kMensch) : Passt(K, Q))) continue;
		if (!Weg(Name, K, Von, Q).empty()) { Hin = Q; return true; }
	}
	return false;
}
bool Sichtbar(const std::vector<FKasten>& Hoch, const std::string& Name, FPunkt Q, float Rand)
{
	const FPlan* P = Jetzt(Name); if (!P) return raum::Sichtbar(Hoch, Name, Q, Rand);
	if (Q.X < P->X0 + Rand || Q.X > P->X1 - Rand || Q.Y < P->Y0 + Rand || Q.Y > P->Y1 - Rand || Q.Z < Rand || Q.Z > P->Hoch - Rand) return false;
	return std::none_of(Hoch.begin(), Hoch.end(), [Q, Rand](const FKasten& K) { return Q.X > K.X0 - Rand && Q.X < K.X1 + Rand && Q.Y > K.Y0 - Rand && Q.Y < K.Y1 + Rand && Q.Z < K.Z1 + Rand; });
}
/** Im Haus rueckt die Kamera auf der geraden Linie zum Gespraech heran, bis nichts mehr dazwischen ist. */
FPunkt Halte(const std::vector<FKasten>& Hoch, const std::string& Name, FPunkt Q)
{
	const FPlan* P = Jetzt(Name); if (!P) return raum::Halte(Hoch, Name, Q);
	const float R = kLinse + 1.f; Q.Z = std::clamp(Q.Z, R, P->Hoch - R); FPunkt Gut = Q; bool bGut = hausraum::Sichtbar(Hoch, Name, Q);
	for (float T = 0.f; T <= .8f; T += .04f) { const FPunkt N{Q.X * (1.f - T), Q.Y * (1.f - T), Q.Z}; if (!hausraum::Sichtbar(Hoch, Name, N)) bGut = false; else if (!bGut) { Gut = N; bGut = true; } } return Gut;
}
FArm Arm(const std::vector<FKasten>& Hohes, const std::string& Name, FPunkt Ich, float Blick, float Neig, float Wunsch, float Seite, float Hoeher)
{
	if (!Jetzt(Name)) return raum::Arm(Hohes, Name, Ich, Blick, Neig, Wunsch, Seite, Hoeher);
	const auto Gut = [&](float L, float S, float H) { return hausraum::Sichtbar(Hohes, Name, Verfolger(Ich, Blick, Neig, L, S, H)); };
	FArm A{0.f, Seite, Hoeher}; while (A.Seite > 0.f && !Gut(0.f, A.Seite, A.Hoch)) A.Seite = std::max(0.f, A.Seite - 6.f);
	while (A.Hoch > 0.f && !Gut(0.f, A.Seite, A.Hoch)) A.Hoch = std::max(0.f, A.Hoch - 6.f);
	while (A.Lang < Wunsch && Gut(std::min(Wunsch, A.Lang + 5.f), A.Seite, A.Hoch)) A.Lang = std::min(Wunsch, A.Lang + 5.f);
	raum::Fein(A, Gut, Wunsch, Seite, Hoeher); return A;
}
std::string Fuer(const std::string& Ort, const std::string& Wer, int Art)
{
	const orte::FHaus* H = orte::Finde(Ort); if (!H || !H->bBegehbar) return "";
	bool bWirt = false; for (const FShop& S : Shops()) bWirt = bWirt || (!Wer.empty() && S.Keeper == Wer && orte::HausVon(S) == H); Offen = Art;
	const std::string N = (bWirt ? "wirt:" : "haus:") + Ort; return Zu(N, Art) ? N : "";
}
}
