// Zimmer der Geschichte zum Herumlaufen: Moebel, Plaetze fuer Leute, Wege, Treppe und Kamera. Ohne Unreal, geprueft in Tests/raum_test.cpp.
// Alles zaehlt in Zentimetern ab der Mitte des Zimmers, wie in Unreal: Y und Winkel sind gegen Tools/requisiten_bauen.py (raum, treppe, zimmer) gespiegelt.
#pragma once
#include "CallowayLaden.h"
#include <algorithm>
#include <cmath>
#include <queue>
#include <string>
#include <utility>
#include <vector>

namespace calloway::raum
{
using laden::FKasten; using laden::FOrt;
constexpr float kX = 380.f, kY = 330.f, kHoch = 330.f, kMensch = laden::kMensch, kGrad = 3.14159265f / 180.f;
/** In allen Zimmern sitzt die Tuer an derselben Stelle der +X-Wand. Davor steht, wer gerade hereinkommt, und schaut ins Zimmer. */
constexpr FOrt kTuer{380.f, -175.f}, kDavor{312.f, -175.f};
/** Hintertreppe zwischen Buero und Schlafzimmer: im Buero eine Tuer in der Wand hinter dem Sofa, im Schlafzimmer eine zweite in der +X-Wand. */
constexpr FOrt kHinterBuero{-275.f, -330.f}, kHinterZimmer{380.f, 45.f};
/** Treppe in der Bar: Antritt bei X = -90, sechs Stufen nach -X, dann verschwindet sie im Treppenhaus. Am Fuss steht, wer herunterkommt. */
constexpr FOrt kFuss{-34.f, -278.f};
constexpr float kAntritt = -90.f, kTritt = 25.f, kStieg = 18.5f, kTreppeInnen = -240.f;
/** So viel hoeher als auf einem Stuhl sitzt man auf einem Barhocker. */
constexpr float kHocker = 38.f;
/** Die Kamera bleibt so weit von Wand und Schrank weg. */
constexpr float kLinse = 14.f;

enum class EHalt { Steht, Stuhl, Hocker, Sitz }; // Sitz: Sessel, Bank oder Bettkante, der eigene Stuhl bleibt weg
/** Platz einer Figur. Ort: Mitte der Figur, Blick in Grad. Vor: hierhin geht, wer sich dort hinsetzen will. */
struct FPlatz { FOrt Ort; float Blick = 0.f; EHalt Halt = EHalt::Steht; FOrt Vor; };
inline FOrt Voran(FOrt P, float Blick, float Weit) { return {P.X + std::cos(Blick * kGrad) * Weit, P.Y + std::sin(Blick * kGrad) * Weit}; }
/** So weit vor seinem Sitz steht, wer sich in einen Sessel setzt: Dort stehen spaeter auch die Fuesse, denn beim Hinsetzen geht nur der Koerper zurueck. */
constexpr float kVorSitz = 21.f;
inline FOrt Fussstelle(const FPlatz& P) { return P.Halt == EHalt::Sitz ? Voran(P.Ort, P.Blick, kVorSitz) : P.Ort; }
inline float Weite(FOrt A, FOrt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
inline float Richtung(FOrt Von, FOrt Nach) { return std::atan2(Nach.Y - Von.Y, Nach.X - Von.X) / kGrad; }
inline float Drehung(float Von, float Nach) { return std::remainder(Nach - Von, 360.f); }

// ---------------------------------------------------------------- Moebel
/** Grundriss aus den Massen des Blender-Skripts: Mitte und Groesse in Metern. */
inline FKasten Aus(float X, float Y, float L, float B, float H) { return {X * 100.f - L * 50.f, X * 100.f + L * 50.f, -Y * 100.f - B * 50.f, -Y * 100.f + B * 50.f, 0.f, H}; }
/** Stuhl hinter jemandem, der an seinem Platz steht. */
inline FOrt Stuhl(const FPlatz& P) { return Voran(P.Ort, P.Blick, -31.f); }
inline FKasten Um(FOrt P, float Halb, float H) { return {P.X - Halb, P.X + Halb, P.Y - Halb, P.Y + Halb, 0.f, H}; }
/** Zweiter Tisch in der Bar, dort sitzen Gaeste. */
constexpr FOrt kEcktisch{-245.f, 5.f};
inline FPlatz Hocker(float X, float Blick) { const FOrt H{X, 158.f}; return {Voran(H, Blick, 14.f), Blick, EHalt::Hocker, {X, 97.f}}; }
/** Lucians Platz am Tisch in der Mitte. Der andere sitzt ihm gegenueber. */
constexpr FPlatz kAmTisch{{60.f, 0.f}, 180.f, EHalt::Stuhl, {80.f, -74.f}}, kGegenueber{{-60.f, 0.f}, 0.f, EHalt::Stuhl, {-80.f, -74.f}};

/** Freie Moebel des Zimmers. Art wie in szene::FRaum: 0 und 1 mit Tisch in der Mitte, 2 ohne. */
inline std::vector<FKasten> Moebel(const std::string& Name, int Art)
{
	std::vector<FKasten> K; const auto Stell = [&K](float X, float Y, float L, float B, float H) { K.push_back(Aus(X, Y, L, B, H)); };
	if (Name == "Bar")
	{
		Stell(0.f, -2.13f, 4.8f, .68f, 112.f); Stell(0.f, -3.14f, 5.f, .32f, 290.f); for (int I = -2; I <= 2; ++I) Stell(.9f * static_cast<float>(I), -1.58f, .35f, .35f, 84.f);
		Stell(-.825f, 2.41f, .11f, .11f, 120.f); K.push_back(Um(kEcktisch, 40.f, 74.f));
	}
	else if (Name == "Salon") { Stell(0.f, -2.98f, 2.f, .64f, 320.f); for (const float X : {-2.35f, 2.35f}) Stell(X, -3.13f, 2.5f, .34f, 270.f); }
	else if (Name == "Theater") for (const float X : {-1.5f, 1.5f}) Stell(X, -3.f, 1.7f, .55f, 77.f);
	else if (Name == "Halle") { for (const float X : {-2.2f, 2.2f}) Stell(X, -2.72f, 1.9f, .45f, 47.f); Stell(0.f, -3.25f, 7.6f, .2f, 44.f); }
	else if (Name == "Turm") { Stell(-2.55f, -2.3f, 1.5f, .75f, 77.f); for (const float X : {2.7f, 3.2f}) Stell(X, -2.6f, .34f, .34f, 74.f); }
	else if (Name == "Zimmer")
	{
		Stell(-2.72f, -2.52f, 2.15f, 1.6f, 60.f); Stell(-3.52f, -1.52f, .46f, .44f, 60.f); Stell(-3.42f, .95f, .72f, 1.5f, 77.f); Stell(-2.8f, .89f, .55f, .45f, 90.f); Stell(2.42f, -2.2f, .84f, .84f, 110.f);
		Stell(1.62f, -2.72f, .46f, .46f, 57.f); Stell(3.32f, -2.88f, .48f, .48f, 160.f); Stell(.6f, -3.19f, 1.15f, .15f, 58.f); Stell(-1.75f, 2.98f, 1.43f, .69f, 210.f); Stell(.55f, 3.12f, 1.5f, .36f, 180.f); Stell(3.4f, 2.86f, .48f, .48f, 180.f);
	}
	else if (Name == "Buero" || Name == "Kontor")
	{	// Schreibtisch und Sessel, Tresor mit offener Tuer, Buecher, Hausbar, Ohrensessel, Stehlampe, Sofa mit Tisch, Hutstaender
		Stell(0.f, -1.55f, 2.04f, .94f, 80.f); Stell(0.f, -2.44f, .66f, .70f, 116.f); Stell(-3.42f, -2.02f, .70f, .86f, 168.f); Stell(-2.65f, -2.62f, .80f, .44f, 142.f); Stell(-3.61f, .62f, .38f, 2.66f, 264.f);
		Stell(3.52f, -.38f, .52f, 1.44f, 85.f); Stell(2.42f, -2.02f, .84f, .84f, 110.f); Stell(3.34f, -2.86f, .48f, .48f, 160.f); Stell(.18f, 2.80f, 2.14f, .86f, 82.f); Stell(.18f, 1.86f, 1.02f, .52f, 44.f); Stell(3.36f, 2.86f, .48f, .48f, 182.f);
	}
	if (Art < 2 && Name != "Zimmer") K.push_back(Um({0.f, 0.f}, 40.f, 74.f));
	return K;
}
/** Die Treppe als ganzer Block, fuer Wege und Kamera. */
inline std::vector<FKasten> Treppenblock() { return {{-242.f, kAntritt, -kY, kTreppeInnen, 0.f, 120.f}, {-kX, -242.f, -kY, -234.f, 0.f, kHoch}}; }
/** Dieselbe Treppe zum Hinaufgehen: sechs Stufen, dazu das Gelaender. */
inline std::vector<FKasten> Stufen()
{
	std::vector<FKasten> K; for (int I = 0; I < 6; ++I) { const float X = kAntritt - kTritt * static_cast<float>(I); K.push_back({X - kTritt - (I == 5 ? 2.f : 0.f), X, -kY, kTreppeInnen, 0.f, kStieg * static_cast<float>(I + 1)}); }
	K.push_back({-242.f, -92.f, kTreppeInnen, kTreppeInnen + 6.f, 0.f, 148.f}); K.push_back({-kX, -242.f, -kY, -234.f, 0.f, kHoch}); return K;
}

// ---------------------------------------------------------------- Plaetze
/** Mara steht hinter ihrem Tresen, solange kein Tisch gedeckt ist. */
inline bool AmTresen(const std::string& Name, int Art) { return Name == "Bar" && Art >= 2; }
/** Wo die wichtigste Person des Zimmers wartet. */
inline FPlatz Gastgeber(const std::string& Name, int Art) { return Art < 2 ? kGegenueber : AmTresen(Name, Art) ? FPlatz{{45.f, 273.f}, -90.f, EHalt::Steht, {}} : FPlatz{{-84.f, 0.f}, 0.f, EHalt::Steht, {}}; }
/** Wo Lucian steht oder sitzt, wenn er mit ihr redet: 168 cm gegenueber, wie draussen. */
inline FPlatz Lucian(const std::string& Name, int Art) { return Art < 2 ? kAmTisch : AmTresen(Name, Art) ? FPlatz{{45.f, 105.f}, 90.f, EHalt::Steht, {45.f, 105.f}} : FPlatz{{84.f, 0.f}, 180.f, EHalt::Steht, {84.f, 0.f}}; }
/** Wo sich Lucian hinsetzt, um durchzuatmen. Im Zimmer ueber der Bar ist es der Sessel. */
inline FPlatz Sitzplatz(const std::string& Name, int Art)
{
	if (Name == "Zimmer") { const FOrt S{242.f, 220.f}; return {Voran(S, -150.f, 18.f), -150.f, EHalt::Sitz, Voran(S, -150.f, 98.f)}; }
	if (Name == "Buero") return {{0.f, 226.f}, -90.f, EHalt::Sitz, {76.f, 249.f}}; // sein Sessel hinter dem Schreibtisch
	if (Art < 2) return kAmTisch;
	if (Name == "Kontor") { const FOrt S{242.f, 202.f}; return {Voran(S, -150.f, 18.f), -150.f, EHalt::Sitz, Voran(S, -150.f, 98.f)}; } // der Ohrensessel am Fenster
	if (Name == "Bar") return Hocker(90.f, -75.f);
	if (Name == "Halle") return {{-220.f, 254.f}, -90.f, EHalt::Sitz, {-220.f, 206.f}};
	return {{-275.f, 45.f}, -10.f, EHalt::Stuhl, {-226.f, 36.f}};
}
/** Die Bettkante im Zimmer: hinsetzen, dann wird es Morgen. */
constexpr FPlatz kBett{{-262.f, 168.f}, -90.f, EHalt::Sitz, {-250.f, 128.f}};
/** Plaetze fuer Gaeste, die geselligsten zuerst. Je zwei aufeinander folgende stehen oder sitzen beieinander. */
inline std::vector<FPlatz> Gaeste(const std::string& Name, int Art)
{
	const auto Steht = [](float X, float Y, float Blick) { return FPlatz{{X, Y}, Blick, EHalt::Steht, {X, Y}}; };
	if (Name == "Bar")
	{
		std::vector<FPlatz> P = {Hocker(-180.f, 22.f), Hocker(-90.f, 158.f), {{kEcktisch.X + 60.f, kEcktisch.Y}, 180.f, EHalt::Stuhl, {kEcktisch.X + 80.f, kEcktisch.Y - 74.f}}, {{kEcktisch.X - 60.f, kEcktisch.Y}, 0.f, EHalt::Stuhl, {kEcktisch.X - 80.f, kEcktisch.Y - 74.f}},
			Steht(292.f, 212.f, -50.f), Steht(336.f, 112.f, 115.f), Steht(140.f, -288.f, 5.f), Steht(236.f, -284.f, 178.f), Steht(-336.f, 168.f, -8.f), Steht(-342.f, -150.f, 40.f), Hocker(180.f, 158.f)};
		if (!AmTresen(Name, Art)) { P.push_back(Hocker(90.f, 22.f)); P.push_back(Hocker(0.f, -90.f)); }
		return P;
	}
	if (Name == "Zimmer") return {};
	if (Name == "Kontor" && Art < 2) return {Steht(-275.f, -130.f, 5.f), Steht(-190.f, -130.f, 176.f), Steht(222.f, 92.f, -66.f), Steht(262.f, -5.f, 112.f)};
	if (Name == "Buero" || Name == "Kontor") return {Steht(-274.f, -95.f, 19.f), Steht(-174.f, -60.f, -161.f), Steht(222.f, 92.f, -66.f), Steht(262.f, -5.f, 112.f)};
	return {Steht(-275.f, -165.f, 5.f), Steht(-172.f, -172.f, 176.f), Steht(262.f, 95.f, 118.f), Steht(212.f, 180.f, -60.f)};
}
/** Alles, wogegen man laeuft: Moebel, Stuehle, Treppe. Ohne die Menschen. */
inline std::vector<FKasten> Hindernisse(const std::string& Name, int Art, bool bStufen = false)
{
	std::vector<FKasten> K = Moebel(Name, Art); std::vector<FPlatz> P = Gaeste(Name, Art); if (Name != "Zimmer") { if (Art < 2) { P.push_back(kAmTisch); P.push_back(kGegenueber); } else P.push_back(Sitzplatz(Name, Art)); }
	for (const FPlatz& X : P) if (X.Halt == EHalt::Stuhl) K.push_back(Um(Stuhl(X), 21.f, 96.f));
	if (Name == "Bar") for (const FKasten& X : bStufen ? Stufen() : Treppenblock()) K.push_back(X);
	return K;
}
/** Boden, Waende und Decke. Oben im Zimmer haelt eine Dachschraege die Kamera ab. */
inline std::vector<FKasten> Huelle(const std::string& Name)
{
	const float A = kX + 30.f, B = kY + 30.f; std::vector<FKasten> K = {{-A, A, -B, B, -30.f, 0.f}, {-A, A, -B, B, kHoch, kHoch + 30.f}, {-A, -kX, -B, B, 0.f, kHoch}, {kX, A, -B, B, 0.f, kHoch}, {-A, A, -B, -kY, 0.f, kHoch}, {-A, A, kY, B, 0.f, kHoch}};
	if (Name == "Zimmer") for (int I = 0; I < 3; ++I) { const float X = -kX + 45.f * static_cast<float>(I); K.push_back({X, X + 45.f, -kY, kY, 205.f + 41.6f * static_cast<float>(I), kHoch}); }
	return K;
}

// ---------------------------------------------------------------- Wege
inline bool Passt(const std::vector<FKasten>& K, FOrt P, float Radius = kMensch)
{
	if (std::abs(P.X) > kX - Radius || std::abs(P.Y) > kY - Radius) return false;
	return std::none_of(K.begin(), K.end(), [P, Radius](const FKasten& C) { const float X = P.X - std::clamp(P.X, C.X0, C.X1), Y = P.Y - std::clamp(P.Y, C.Y0, C.Y1); return X * X + Y * Y < Radius * Radius; });
}
/** Wer im Zimmer steht, ist beim Vorbeigehen auch im Weg. */
inline FKasten Mensch(FOrt P) { return Um(P, 27.f, 184.f); }
inline bool Gerade(const std::vector<FKasten>& K, FOrt A, FOrt B, float Radius)
{
	const int N = 1 + static_cast<int>(Weite(A, B) / 5.f); for (int I = 1; I <= N; ++I) { const float T = static_cast<float>(I) / static_cast<float>(N); if (!Passt(K, {A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}, Radius)) return false; } return true;
}
/** Weg um die Moebel herum als Reihe von Knickpunkten, der letzte ist Nach. Leer: kein Weg. */
inline std::vector<FOrt> Weg(const std::vector<FKasten>& K, FOrt Von, FOrt Nach, float Radius = kMensch - 1.f)
{
	if (Gerade(K, Von, Nach, Radius)) return {Nach};
	constexpr int NX = 69, NY = 59; const auto Punkt = [](int I) { return FOrt{-340.f + 10.f * static_cast<float>(I % NX), -290.f + 10.f * static_cast<float>(I / NX)}; };
	std::vector<char> Offen(static_cast<size_t>(NX * NY)); for (int I = 0; I < NX * NY; ++I) Offen[static_cast<size_t>(I)] = Passt(K, Punkt(I), Radius);
	const auto Nah = [&](FOrt P) { int Best = -1; float Weit = 60.f; for (int I = 0; I < NX * NY; ++I) if (const float D = Weite(P, Punkt(I)); Offen[static_cast<size_t>(I)] && D < Weit) { Weit = D; Best = I; } return Best; };
	const int A = Nah(Nach), B = Nah(Von); if (A < 0 || B < 0) return {};
	// Rueckwaerts vom Ziel, damit am Ende jeder Punkt schon weiss, wohin es weitergeht
	std::vector<float> Lang(Offen.size(), 1e9f); std::vector<int> Weiter(Offen.size(), -1); using FEintrag = std::pair<float, int>; std::priority_queue<FEintrag, std::vector<FEintrag>, std::greater<FEintrag>> Q; Lang[static_cast<size_t>(A)] = 0.f; Q.push({0.f, A});
	while (!Q.empty())
	{
		const auto [L, I] = Q.top(); Q.pop(); if (I == B) break; if (L > Lang[static_cast<size_t>(I)]) continue;
		for (int DY = -1; DY <= 1; ++DY) for (int DX = -1; DX <= 1; ++DX)
		{
			const int X = I % NX + DX, Y = I / NX + DY, N = X + Y * NX; if ((!DX && !DY) || X < 0 || Y < 0 || X >= NX || Y >= NY || !Offen[static_cast<size_t>(N)]) continue;
			if (const float M = L + (DX && DY ? 14.2f : 10.f); M < Lang[static_cast<size_t>(N)]) { Lang[static_cast<size_t>(N)] = M; Weiter[static_cast<size_t>(N)] = I; Q.push({M, N}); }
		}
	}
	if (Lang[static_cast<size_t>(B)] > 1e8f) return {};
	std::vector<FOrt> Roh; for (int I = B; I >= 0; I = Weiter[static_cast<size_t>(I)]) Roh.push_back(Punkt(I)); Roh.push_back(Nach);
	std::vector<FOrt> R; FOrt Ich = Von; for (size_t I = 0; I < Roh.size();) { size_t J = I; for (size_t N = I + 1; N < Roh.size(); ++N) if (Gerade(K, Ich, Roh[N], Radius)) J = N; R.push_back(Roh[J]); Ich = Roh[J]; I = J + 1; } return R;
}
/** Wo sich Lucian zum Reden hinstellt: moeglichst dorthin, wohin der andere schaut, mit Abstand fuer die Kamera. K enthaelt auch die anderen Menschen. */
inline FOrt Davor(const std::vector<FKasten>& K, const FPlatz& P, FOrt Von)
{
	for (const float Weit : {165.f, 145.f, 125.f, 105.f, 95.f, 85.f, 78.f, 72.f}) for (int I = 0; I < 35; ++I) { const FOrt S = Voran(P.Ort, P.Blick + 7.5f * static_cast<float>((I + 1) / 2) * (I % 2 ? 1.f : -1.f), Weit); if (Passt(K, S) && !Weg(K, Von, S).empty()) return S; }
	return Voran(P.Ort, P.Blick, 120.f);
}
inline bool AnTuer(FOrt P, float Weit = 100.f) { return Weite(P, {kX - kMensch, kTuer.Y}) < Weit; }
/** Vor der Tuer zur Hintertreppe steht, wer dort herauskommt, und schaut ins Zimmer. Nur Buero und Schlafzimmer haben eine. */
inline bool HatHinter(const std::string& Name) { return Name == "Buero" || Name == "Zimmer"; }
inline FPlatz Hinter(const std::string& Name) { return Name == "Buero" ? FPlatz{{kHinterBuero.X, -262.f}, 90.f, EHalt::Steht, {kHinterBuero.X, -262.f}} : FPlatz{{312.f, kHinterZimmer.Y}, 180.f, EHalt::Steht, {312.f, kHinterZimmer.Y}}; }
inline bool AnHinter(const std::string& Name, FOrt P, float Weit = 90.f) { return HatHinter(Name) && Weite(P, Name == "Buero" ? FOrt{kHinterBuero.X, kMensch - kY} : FOrt{kX - kMensch, kHinterZimmer.Y}) < Weit; }
/** Steht so dicht in der Tuer, dass er hindurchgeht, wenn er weiterlaeuft. */
inline bool InTuer(FOrt P) { return P.X > kX - kMensch - 10.f && std::abs(P.Y - kTuer.Y) < 50.f; }
inline bool AnTreppe(FOrt P) { return Weite(P, {kAntritt + 30.f, -285.f}) < 105.f; }
/** Ist er schon auf der zweiten Stufe? Dann geht es nach oben. */
inline bool Hinauf(FOrt P) { return P.X < kAntritt - 30.f && P.Y < kTreppeInnen; }

// ---------------------------------------------------------------- Kamera
struct FPunkt { float X = 0.f, Y = 0.f, Z = 0.f; };
/** So hoch ist es an dieser Stelle bis zur Decke. */
inline float Decke(const std::string& Name, float X) { return Name == "Zimmer" ? std::min(kHoch, 205.f + (X + kX) * (125.f / 135.f)) : kHoch; }
/** Schraenke und Regale, hinter denen die Kamera nichts saehe. */
inline std::vector<FKasten> Hohes(const std::string& Name) { std::vector<FKasten> K = Moebel(Name, 2); if (Name == "Bar") for (const FKasten& X : Treppenblock()) K.push_back(X); std::erase_if(K, [](const FKasten& X) { return X.Z1 < 100.f; }); return K; }
inline bool Sichtbar(const std::vector<FKasten>& Hoch, const std::string& Name, FPunkt P, float Rand = kLinse)
{
	if (std::abs(P.X) > kX - Rand || std::abs(P.Y) > kY - Rand || P.Z < Rand || P.Z > Decke(Name, P.X) - Rand) return false;
	return std::none_of(Hoch.begin(), Hoch.end(), [P, Rand](const FKasten& K) { return P.X > K.X0 - Rand && P.X < K.X1 + Rand && P.Y > K.Y0 - Rand && P.Y < K.Y1 + Rand && P.Z < K.Z1 + Rand; });
}
/** Holt eine Filmkamera ins Zimmer zurueck, wenn sie sonst in der Wand oder im Schrank stuende. */
inline FPunkt Halte(const std::vector<FKasten>& Hoch, const std::string& Name, FPunkt P)
{
	const float R = kLinse + 1.f; P.X = std::clamp(P.X, R - kX, kX - R); P.Y = std::clamp(P.Y, R - kY, kY - R); P.Z = std::clamp(P.Z, R, Decke(Name, P.X) - R);
	if (Sichtbar(Hoch, Name, P)) return P;
	// Sonst an die naechste Kante, hinter der wirklich Platz ist
	std::vector<float> XX{P.X}, YY{P.Y}; for (const FKasten& K : Hoch) for (const float V : {-R, R}) { XX.push_back(V < 0.f ? K.X0 + V : K.X1 + V); YY.push_back(V < 0.f ? K.Y0 + V : K.Y1 + V); }
	float Best = 1e9f; FPunkt N = P; for (const float X : XX) for (const float Y : YY) { const FPunkt T{X, Y, std::min(P.Z, Decke(Name, X) - R)}; const float D = std::hypot(X - P.X, Y - P.Y); if (D < Best && Sichtbar(Hoch, Name, T)) { Best = D; N = T; } }
	return N;
}
/** Hebt die Kamera ueber Tresen und Theken, bis sie frei steht und das Gesicht dahinter sieht. In einem Tresen waere das Bild schwarz. */
inline float Blickhoehe(const std::vector<FKasten>& Alle, FPunkt P, FPunkt Ziel)
{
	const float R = kLinse + 2.f; const auto Frei = [&]
	{
		for (const FKasten& K : Alle)
		{
			if (K.Z1 < 98.f || K.Z1 > 150.f) continue;
			if (P.X > K.X0 - R && P.X < K.X1 + R && P.Y > K.Y0 - R && P.Y < K.Y1 + R && P.Z > K.Z0 - R && P.Z < K.Z1 + R) return false;
			float A = 0.f, B = .86f; const float O[] = {P.X, P.Y, P.Z}, D[] = {Ziel.X - P.X, Ziel.Y - P.Y, Ziel.Z - P.Z}, Von[] = {K.X0, K.Y0, K.Z0}, Bis[] = {K.X1, K.Y1, K.Z1 + 4.f};
			for (int I = 0; I < 3; ++I) { if (std::fabs(D[I]) < 1e-3f) { if (O[I] < Von[I] || O[I] > Bis[I]) B = -1.f; continue; } const float S = (Von[I] - O[I]) / D[I], T = (Bis[I] - O[I]) / D[I]; A = std::max(A, std::min(S, T)); B = std::min(B, std::max(S, T)); }
			if (A < B) return false;
		}
		return true;
	};
	while (P.Z < 176.f && !Frei()) P.Z += 6.f;
	return P.Z;
}
/** Ort der Verfolgerkamera wie in Unreal: Arm nach hinten, dazu der Versatz ueber die Schulter. */
inline FPunkt Verfolger(FPunkt Ich, float Blick, float Neig, float Lang, float Seite, float Hoch)
{
	const float C = std::cos(Blick * kGrad), S = std::sin(Blick * kGrad), CN = std::cos(Neig * kGrad), SN = std::sin(Neig * kGrad);
	return {Ich.X - C * CN * Lang - S * Seite - C * SN * Hoch, Ich.Y - S * CN * Lang + C * Seite - S * SN * Hoch, Ich.Z - SN * Lang + CN * Hoch};
}
/** Laenge des Kameraarms, bei der die Kamera noch vor der Wand steht. Seite wird mitgekuerzt, wenn er dicht an einer Wand steht. */
struct FArm { float Lang, Seite, Hoch; };
/** Die groben Schritte von 5 und 6 cm auf Bruchteile verfeinern. Sonst springt die Kamera beim Gehen in Stufen, und das ganze Bild zittert. */
template <class TGut> void Fein(FArm& A, const TGut& Gut, float Wunsch, float Seite, float Hoeher)
{
	const auto Halb = [](float Ja, float Nein, const auto& Ok) { for (int I = 0; I < 7; ++I) { const float M = (Ja + Nein) * .5f; if (Ok(M)) Ja = M; else Nein = M; } return Ja; };
	if (A.Seite < Seite && Gut(0.f, A.Seite, A.Hoch)) A.Seite = Halb(A.Seite, std::min(Seite, A.Seite + 6.f), [&](float S) { return Gut(0.f, S, A.Hoch) && Gut(A.Lang, S, A.Hoch); });
	if (A.Hoch < Hoeher && Gut(0.f, A.Seite, A.Hoch)) A.Hoch = Halb(A.Hoch, std::min(Hoeher, A.Hoch + 6.f), [&](float H) { return Gut(0.f, A.Seite, H) && Gut(A.Lang, A.Seite, H); });
	if (A.Lang < Wunsch) A.Lang = Halb(A.Lang, std::min(Wunsch, A.Lang + 5.f), [&](float L) { return Gut(L, A.Seite, A.Hoch); });
}
inline FArm Arm(const std::vector<FKasten>& Hohes, const std::string& Name, FPunkt Ich, float Blick, float Neig, float Wunsch, float Seite, float Hoeher)
{
	const auto Gut = [&](float L, float S, float H) { return Sichtbar(Hohes, Name, Verfolger(Ich, Blick, Neig, L, S, H)); };
	FArm A{0.f, Seite, Hoeher}; while (A.Seite > 0.f && !Gut(0.f, A.Seite, A.Hoch)) A.Seite = std::max(0.f, A.Seite - 6.f);
	while (A.Hoch > 0.f && !Gut(0.f, A.Seite, A.Hoch)) A.Hoch = std::max(0.f, A.Hoch - 6.f);
	while (A.Lang < Wunsch && Gut(std::min(Wunsch, A.Lang + 5.f), A.Seite, A.Hoch)) A.Lang = std::min(Wunsch, A.Lang + 5.f);
	raum::Fein(A, Gut, Wunsch, Seite, Hoeher); return A;
}

// ---------------------------------------------------------------- Leute
/** "Isaak Brandt, Jonas Voss" in einzelne Namen. */
inline std::vector<std::string> Namen(const std::string& Liste)
{
	std::vector<std::string> R; std::string N; const auto Fertig = [&] { while (!N.empty() && N.back() == ' ') N.pop_back(); if (!N.empty() && std::find(R.begin(), R.end(), N) == R.end()) R.push_back(N); N.clear(); };
	for (const char C : Liste) { if (C == ',') Fertig(); else if (C != ' ' || !N.empty()) N += C; }
	Fertig(); return R;
}
/** Alle, die seit dem letzten Hineingehen im Zimmer sind, ohne Lucian und ohne die Person, um die es gerade geht. Wer spaeter hier noch redet, ist von Anfang an da. */
inline std::vector<std::string> Anwesende(const FGame& G)
{
	std::vector<std::string> R; if (!G.Inside()) return R; const std::vector<FStep>& S = G.Mission().Steps; const std::string Haupt = G.RoomPerson(); const auto Dazu = [&R, &Haupt](const std::string& N) { if (N != "Lucian" && N != Haupt && std::find(R.begin(), R.end(), N) == R.end()) R.push_back(N); };
	int Von = std::min(G.StepIndex, static_cast<int>(S.size()) - 1); while (Von > 0 && S[static_cast<size_t>(Von)].Kind != EStep::Enter) --Von;
	for (const std::string& N : Namen(S[static_cast<size_t>(Von)].Who)) Dazu(N);
	for (size_t I = static_cast<size_t>(Von) + 1; I < S.size(); ++I) { const EStep K = S[I].Kind; if (K == EStep::Talk) { if (G.Holds(S[I].Cond)) Dazu(S[I].Who); } else if (K != EStep::Sit && K != EStep::Call && K != EStep::Film) break; }
	return R;
}
/** Ein Schritt, der sofort draussen weitergeht. Bei allen anderen darf Lucian in Ruhe zur Tuer gehen. */
inline bool Eilig(EStep K) { return K == EStep::Fight || K == EStep::Defend || K == EStep::Chase || K == EStep::Race || K == EStep::Film; }
/** Der Blaue Reiher gehoert ihm und die Tuer steht offen, auch ohne Auftrag. */
inline int Reiher() { for (int I = 0; I < kLocations; ++I) if (Locations()[static_cast<size_t>(I)].Id == "reiher") return I; return -1; }
inline bool Zuhause(const FGame& G) { const int L = Reiher(); return L >= 0 && !G.InPast() && G.Businesses.count(L) != 0; }
}
