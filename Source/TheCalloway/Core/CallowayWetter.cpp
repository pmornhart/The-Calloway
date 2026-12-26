#include "CallowayWetter.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace calloway
{
namespace
{
	constexpr float Pi = 3.14159265f;
	float Klemm(float V) { return std::clamp(V, 0.f, 1.f); }
	float Weich(float A, float B, float V) { const float Q = Klemm((V - A) / (B - A)); return Q * Q * (3.f - 2.f * Q); }
	float Misch(float A, float B, float Q) { return A + (B - A) * Q; }
	FTon Misch(const FTon& A, const FTon& B, float Q) { return {Misch(A.R, B.R, Q), Misch(A.G, B.G, Q), Misch(A.B, B.B, Q)}; }
	struct FWetterlage { float Wolken, Regen, Nebel, Gewitter; };
	FWetterlage Lage(EWetter Art)
	{
		switch (Art)
		{
		case EWetter::Klar: return {.12f, 0.f, 0.f, 0.f};
		case EWetter::Wolken: return {.62f, 0.f, .06f, 0.f};
		case EWetter::Regen: return {.88f, .75f, .22f, 0.f};
		case EWetter::Gewitter: return {1.f, 1.f, .28f, 1.f};
		default: return {.55f, 0.f, 1.f, 0.f};
		}
	}
	/** Das letzte Drittel eines Abschnitts geht weich ins naechste Wetter ueber. */
	FWetterlage LageUm(double Stunden)
	{
		const double Q = Stunden / kWetterStunden; const int N = static_cast<int>(std::floor(Q)); const float W = Weich(.67f, 1.f, static_cast<float>(Q - N));
		const FWetterlage A = Lage(WetterAm(N)), B = Lage(WetterAm(N + 1));
		return {Misch(A.Wolken, B.Wolken, W), Misch(A.Regen, B.Regen, W), Misch(A.Nebel, B.Nebel, W), Misch(A.Gewitter, B.Gewitter, W)};
	}
	FWelt Baue(double Stunden, const FWetterlage& L, float Nass)
	{
		FWelt W{}; const double TagNr = std::floor(Stunden / 24.0); const float H = static_cast<float>(Stunden - TagNr * 24.0);
		W.Wolken = L.Wolken; W.Regen = L.Regen; W.Nebel = L.Nebel; W.Gewitter = L.Gewitter; W.Nass = Nass;
		// Sonne von 6 bis 18.5 Uhr: Aufgang im Osten (+X), mittags von unten auf der Karte (+Y), Untergang im Westen
		const float D = (H - 6.f) / 12.5f; W.SonneHoch = D > -.12f && D < 1.12f ? 46.f * std::sin(Pi * D) : -30.f; W.SonneSeit = -180.f + 180.f * std::clamp(D, -.1f, 1.1f);
		const float N = Klemm((H > 12.f ? H - 18.f : H + 6.f) / 12.5f); W.MondHoch = 16.f + 24.f * std::sin(Pi * N); W.MondSeit = 20.f + 70.f * N;
		W.MondPhase = .32f + .04f * static_cast<float>(((static_cast<int>(TagNr) % 10) + 10) % 10);
		W.Tag = Weich(-7.f, 13.f, W.SonneHoch); const float Glut = Weich(-9.f, 1.f, W.SonneHoch) * (1.f - Weich(5.f, 20.f, W.SonneHoch)), Grau = Weich(.35f, .95f, L.Wolken);
		W.Sterne = (1.f - Weich(-14.f, -3.f, W.SonneHoch)) * (1.f - .85f * Grau) * (1.f - .8f * L.Nebel);
		W.Laternen = 1.f - Weich(0.f, 9.f, W.SonneHoch) * (1.f - .35f * Grau - .35f * L.Nebel);
		// Gegen Abend gehen die Fenster nach und nach an, spaet in der Nacht wieder aus
		const float HN = H > 12.f ? H - 24.f : H, Spaet = Weich(-1.5f, 3.f, HN) * (1.f - Weich(4.2f, 7.f, HN)); W.Fenster = std::max(.06f + .22f * Grau, 1.f - Weich(-4.f, 12.f, W.SonneHoch)) * (1.f - .5f * Spaet);
		// Beim Wechsel zwischen Mond und Sonne ist das Licht fast aus, deshalb springt nichts
		W.bSonne = W.SonneHoch > -1.f; W.Hoch = W.bSonne ? std::max(W.SonneHoch, 1.5f) : W.MondHoch; W.Seit = W.bSonne ? W.SonneSeit : W.MondSeit;
		if (W.bSonne) { W.LichtStark = 7.5f * Weich(-1.f, 16.f, W.SonneHoch) * (1.f - .86f * Grau) * (1.f - .6f * L.Nebel); W.LichtTon = Misch(FTon{1.f, .46f, .18f}, FTon{1.f, .93f, .82f}, Weich(1.f, 24.f, W.SonneHoch)); }
		else { W.LichtStark = 1.1f * (1.f - Weich(-6.f, -1.f, W.SonneHoch)) * (1.f - .12f * Grau) * (1.f - .4f * L.Nebel); W.LichtTon = {.46f, .61f, 1.f}; }
		// Himmel: Nacht, Daemmerung, Tag. Wolken ziehen alles ins Graue, nachts mit dem Schein der Stadt.
		const FTon NachtZ{.0016f, .0040f, .0135f}, NachtH{.0075f, .0170f, .0480f}, GlutZ{.050f, .060f, .150f}, GlutH{.62f, .235f, .085f}, TagZ{.075f, .19f, .50f}, TagH{.40f, .52f, .66f};
		const FTon GrauNachtZ{.0060f, .0085f, .0170f}, GrauNachtH{.0110f, .0210f, .0520f}, GrauTagZ{.185f, .205f, .235f}, GrauTagH{.33f, .355f, .385f};
		const float Hell = W.Tag; FTon Z = Misch(NachtZ, TagZ, Hell), HT = Misch(NachtH, TagH, Hell); Z = Misch(Z, GlutZ, Glut * .75f); HT = Misch(HT, GlutH, Glut * .85f);
		W.Zenit = Misch(Z, Misch(GrauNachtZ, GrauTagZ, Hell), Grau); W.Horizont = Misch(HT, Misch(GrauNachtH, GrauTagH, Hell), Grau * .9f);
		return W;
	}
}

double UhrWeiter(double Stunden, float Sekunden)
{
	const double H = Stunden - std::floor(Stunden / 24.0) * 24.0; const bool bTag = H >= 7.0 && H < 18.0;
	return Stunden + static_cast<double>(Sekunden) / 60.0 * (bTag ? 11.0 / static_cast<double>(kTagMinuten) : 13.0 / static_cast<double>(kNachtMinuten));
}
double UhrBis(double Stunden, double Uhr) { double Z = std::floor(Stunden / 24.0) * 24.0 + Uhr; if (Z <= Stunden + .01) Z += 24.0; return Z; }
EWetter WetterAm(int Abschnitt)
{
	// Der Anfang steht fest: Regen in der ersten Nacht, danach reisst es auf und der erste Morgen ist klar
	static const EWetter Anfang[] = {EWetter::Regen, EWetter::Regen, EWetter::Wolken, EWetter::Klar};
	const int Erster = static_cast<int>(kErsteStunde / kWetterStunden); if (Abschnitt <= Erster) return EWetter::Regen; if (Abschnitt - Erster < 4) return Anfang[Abschnitt - Erster];
	uint32_t N = static_cast<uint32_t>(Abschnitt) * 1597334677u ^ 0x5bd1e995u; N = (N ^ (N >> 15u)) * 2246822519u; N ^= N >> 13u; const uint32_t W = N % 100u;
	return W < 30u ? EWetter::Regen : W < 55u ? EWetter::Klar : W < 78u ? EWetter::Wolken : W < 89u ? EWetter::Gewitter : EWetter::Nebel;
}
EWetter Wetter(double Stunden)
{
	const FWetterlage L = LageUm(Stunden); return L.Gewitter > .5f ? EWetter::Gewitter : L.Regen > .3f ? EWetter::Regen : L.Nebel > .5f ? EWetter::Nebel : L.Wolken > .4f ? EWetter::Wolken : EWetter::Klar;
}
const char* WetterName(EWetter Art)
{
	static const char* Namen[] = {"Klar", "Wolkig", "Regen", "Gewitter", "Nebel"}; return Namen[static_cast<int>(Art)];
}
FWelt Welt(double Stunden)
{
	float Nass = 0.f; for (int I = 0; I <= 10; ++I) Nass = std::max(Nass, Klemm(LageUm(Stunden - I * .5).Regen * 1.35f) * (1.f - static_cast<float>(I) / 11.f));
	const FWetterlage L = LageUm(Stunden); return Baue(Stunden, L, std::max(Nass, .35f * L.Nebel));
}
FWelt WeltMit(double Stunden, EWetter Art) { const FWetterlage L = Lage(Art); return Baue(Stunden, L, std::max(Klemm(L.Regen * 1.35f), Art == EWetter::Klar ? .12f : .35f)); }
}
