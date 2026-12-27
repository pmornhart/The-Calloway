// Das kleine Stueck auf der Buehne des Stadttheaters: Der Koenig vergisst seinen Text, der Narr nicht. Laeuft von vorn, sobald es zu Ende ist.
// Ohne Unreal, geprueft in Tests/raum_test.cpp. Orte in Zentimetern im Rahmen des Hauses (Core/CallowayOrte.h): X laengs, Y ins Haus hinein, das Publikum sitzt bei kleinem Y. Musik und Beifall liegen in Buehne.ogg, genau so lang (Tools/sounds_bauen.py).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>

namespace calloway::buehne
{
constexpr float kDauer = 56.f, kHoch = 100.f, kX = 540.f, kY0 = 2640.f, kY1 = 3010.f; // Bretter: Hoehe, halbe Breite, vorn und hinten
constexpr float kVorhang = 400.f; // dahinter sieht das Publikum niemanden mehr
/** Kleidung in 0 bis 1, Hut: 5 Krone, 6 Narrenkappe, -1 nichts. */
struct FRolle { const char* Figur; bool bFrau; float R, G, B; int Hut; };
inline constexpr int kRollen = 3;
inline const FRolle Rollen[kRollen] = {{"Leib2", false, .20f, .010f, .016f, 5}, {"Mann4", false, .015f, .085f, .045f, 6}, {"Frau3", true, .16f, .10f, .025f, -1}};
/** Um Ab geht er los, um An ist er dort. Ab gleich An: Er steht schon da und dreht sich nur. */
struct FWeg { int Wer; float Ab, An, X, Y, Blick; };
inline const FWeg Wege[] = {
	{0, 0.f, 0.f, -520.f, 2790.f, 0.f}, {0, .8f, 6.6f, -40.f, 2715.f, -90.f}, {0, 15.4f, 15.4f, -40.f, 2715.f, -14.f}, {0, 19.f, 19.f, -40.f, 2715.f, -90.f}, {0, 24.6f, 27.f, -150.f, 2745.f, 0.f}, {0, 39.4f, 39.4f, -150.f, 2745.f, -90.f}, {0, 46.f, 50.6f, -520.f, 2790.f, 180.f},
	{1, 0.f, 0.f, 520.f, 2840.f, 180.f}, {1, 10.6f, 15.f, 85.f, 2780.f, 150.f}, {1, 18.8f, 18.8f, 85.f, 2780.f, -80.f}, {1, 23.6f, 26.8f, 330.f, 2880.f, -120.f}, {1, 38.6f, 40.6f, 215.f, 2735.f, -90.f}, {1, 46.4f, 50.f, 520.f, 2840.f, 0.f},
	{2, 0.f, 0.f, 520.f, 2745.f, 180.f}, {2, 24.8f, 30.4f, 20.f, 2745.f, 180.f}, {2, 39.6f, 39.6f, 20.f, 2745.f, -90.f}, {2, 46.8f, 52.4f, 520.f, 2745.f, 0.f}};
/** Worte der Regie, dieselben wie in Story/szenen.txt. */
struct FTat { int Wer; float T; const char* Was; };
inline const FTat Taten[] = {
	{0, .2f, "ernst"}, {0, 7.f, "beide"}, {0, 9.6f, "zeig"}, {0, 12.4f, "kinn"}, {0, 13.f, "staunen"}, {0, 18.9f, "laecheln"}, {0, 19.4f, "beide"}, {0, 23.4f, "arme_runter"}, {0, 27.2f, "hand"}, {0, 30.6f, "schraeg"}, {0, 35.4f, "beide"}, {0, 38.8f, "gerade"}, {0, 39.6f, "gefaltet"}, {0, 41.4f, "verbeugt"}, {0, 45.f, "aufrecht"}, {0, 45.8f, "arme_runter"},
	{1, .2f, "schmunzeln"}, {1, 15.2f, "schraeg"}, {1, 15.6f, "hand"}, {1, 18.6f, "gerade"}, {1, 19.f, "achseln"}, {1, 21.f, "arme_runter"}, {1, 27.f, "gefaltet"}, {1, 33.f, "kinn"}, {1, 36.6f, "beide"}, {1, 38.4f, "arme_runter"}, {1, 40.6f, "gefaltet"}, {1, 41.5f, "verbeugt"}, {1, 44.8f, "aufrecht"}, {1, 46.2f, "arme_runter"},
	{2, .2f, "gefasst"}, {2, 31.f, "hand"}, {2, 33.6f, "achseln"}, {2, 35.f, "gefaltet"}, {2, 38.f, "laecheln"}, {2, 41.4f, "verbeugt"}, {2, 45.f, "aufrecht"}, {2, 46.4f, "arme_runter"}};
/** Wer wann spricht. Zu hoeren ist nur das Gemurmel der Saiten, die Lippen lesen den Text mit. */
struct FSatz { int Wer; float T, Lang; const char* Text; };
inline const FSatz Saetze[] = {{0, 7.f, 5.2f, "Mein Reich reicht vom Hafen bis hinauf zu den Bergen, und kein Mann in dieser Stadt wagt es"}, {1, 15.6f, 3.f, "Und kein Mann in dieser Stadt wagt es, mich anzulügen."}, {0, 19.4f, 3.8f, "Kein Mann in dieser Stadt wagt es, mich anzulügen!"}, {2, 31.f, 4.f, "Dann frag deinen Narren, mein König. Er lügt nur, wenn du ihn bezahlst."}, {0, 35.4f, 3.2f, "So sei der Narr von heute an mein Richter."}};

struct FStand { float X = 0, Y = 0, Blick = 0; bool bGeht = false; };
inline float Dreh(float Von, float Nach) { float D = std::fmod(Nach - Von, 360.f); if (D > 180.f) D -= 360.f; if (D < -180.f) D += 360.f; return D; }
/** Wo er zu dieser Zeit steht. Er geht an, geht gleichmaessig und haelt weich an. */
inline FStand Stand(int Wer, float T)
{
	T = std::clamp(T, 0.f, kDauer); FStand S; bool bErst = true; const auto Weich = [](float A) { A = std::clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); };
	for (const FWeg& W : Wege)
	{
		if (W.Wer != Wer || T < W.Ab) continue;
		if (bErst) { S = {W.X, W.Y, W.Blick, false}; bErst = false; continue; }
		const float DX = W.X - S.X, DY = W.Y - S.Y, Weit = std::hypot(DX, DY), Lang = W.An - W.Ab, Hin = Weit > 1.f ? std::atan2(DY, DX) * 57.29578f : W.Blick, An = .55f;
		if (Weit <= 1.f || Lang <= 0.f) { S.Blick += Dreh(S.Blick, W.Blick) * Weich((T - W.Ab) / .8f); continue; }
		// Er dreht sich erst in den Weg, und am Ziel wieder zu den anderen
		const float Auf = Weich((T - W.Ab) / .7f), Zu = Weich((T - W.An + .35f) / .8f), Z = std::clamp(T - W.Ab, 0.f, Lang), Tempo = 1.f / (Lang - An);
		const float Teil = Z < An ? .5f * Tempo * Z * Z / An : Z > Lang - An ? 1.f - .5f * Tempo * (Lang - Z) * (Lang - Z) / An : Tempo * (Z - .5f * An);
		const float Weg0 = S.Blick + Dreh(S.Blick, Hin) * Auf; S.Blick = Weg0 + Dreh(Weg0, W.Blick) * Zu; S.X += DX * Teil; S.Y += DY * Teil; S.bGeht = Teil > 0.f && Teil < 1.f;
	}
	return S;
}
/** Hat dieses Haus eine Buehne, auf der das Stueck laeuft? */
inline bool Spielt(const std::string& Haus) { return Haus == "theater"; }
}
