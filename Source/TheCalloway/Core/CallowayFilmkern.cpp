#include "CallowayFilm.h"
#include <algorithm>
#include <cstdlib>

namespace calloway::film
{
#include "FilmData.inl"

/** Liest die flache Liste aus FilmData.inl. Reihenfolge wie in Tools/filme_bauen.py. */
struct FFilmLeser
{
	size_t At = 0; std::vector<FFilm> Alle;
	std::string S() { return GFilm[At++]; }
	int N() { return std::atoi(GFilm[At++]); }
	float F() { return static_cast<float>(N()) * .001f; }
	FPunkt P() { FPunkt X; X.X = F(); X.Y = F(); X.Z = F(); return X; }
	template <class T> void Liste(T&& Lies) { for (int I = N(); I > 0; --I) Lies(); }
	FFilmLeser()
	{
		Liste([&] {
			FFilm X; X.Id = S(); X.Titel = S(); X.Raum = S(); X.Ort = N(); X.Uhr = N(); X.Wetter = N();
			Liste([&] { FRolle R; R.Kurz = S(); R.Name = S(); R.Look = S(); R.Ort = P(); R.Grad = F(); R.Haltung = N(); R.Hut = N() != 0; R.Jung = N() != 0; R.Trauer = N() != 0; R.Rund = N() != 0; X.Rollen.push_back(R); });
			Liste([&] { FDing D; D.Kurz = S(); D.Modell = S(); D.Ort = P(); D.Grad = F(); D.Gross = F(); X.Dinge.push_back(D); });
			Liste([&] { FLicht L; L.Kurz = S(); L.Ort = P(); L.Farbe = N(); L.Candela = F(); L.Radius = F(); X.Lichter.push_back(L); });
			Liste([&] {
				FBild B; B.Dauer = F(); B.Winkel = F(); B.WinkelBis = F(); B.Von = P(); B.Nach = P(); B.Auf = P(); B.AufBis = P(); B.Auf_ = N() != 0; B.Ab_ = N() != 0; B.Schwarz = N() != 0; B.SatzAb = F(); B.Satz = N(); B.Saetze = N(); B.Schrift = S(); B.Unterzeile = S();
				Liste([&] { FWeg W; W.Wer = S(); W.Ziel = P(); W.Grad = F(); W.Kipp = F(); W.Ab = F(); W.Dauer = F(); W.Art = N(); B.Wege.push_back(W); });
				Liste([&] { FTun T; T.Wer = S(); T.Was = S(); T.Ab = F(); B.Tun.push_back(T); });
				X.Bilder.push_back(B); });
			Liste([&] { FLine L; L.Cond = S(); L.Who = S(); L.Text = S(); L.Voice = S(); X.Zeilen.push_back(L); });
			Alle.push_back(X); });
	}
};
const std::vector<FFilm>& Filme() { static const FFilmLeser L; return L.Alle; }
const FFilm* Film(const std::string& Id) { for (const FFilm& F : Filme()) if (F.Id == Id) return &F; return nullptr; }
bool Zuletzt(const FFilm& F, int Nr, FPunkt& Ort, float& Grad)
{
	const FRolle& R = F.Rollen[static_cast<size_t>(Nr)]; Ort = R.Ort; Grad = R.Grad; for (const FBild& B : F.Bilder) for (const FWeg& W : B.Wege) if (W.Wer == R.Kurz) { Ort = W.Ziel; Grad = W.Grad; }
	return Ort.Z > -3.f;
}
bool Schlaeft(const FFilm& F) { for (const FBild& B : F.Bilder) for (const FTun& T : B.Tun) if (T.Was == "schlief") return true; return false; }
FSicht Sicht(const FBild& B, float Sek, float Lang)
{
	const float T = Weich(Sek / std::max(.1f, Lang)); return {Misch(B.Von, B.Nach, T), Misch(B.Auf, B.AufBis, T), B.Winkel + (B.WinkelBis - B.Winkel) * T};
}
float Helligkeit(const FBild& B, float Sek, float Lang)
{
	if (B.Schwarz) return 0.f;
	float H = 1.f; if (B.Auf_) H = std::min(H, Weich(Sek / kBlende)); if (B.Ab_) H = std::min(H, Weich((Lang - Sek) / kBlende)); return H;
}
}
