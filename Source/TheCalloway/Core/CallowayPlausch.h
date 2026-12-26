// Gespraeche von Leuten, die Lucian heimlich beobachtet: wer wann was sagt. Ohne Unreal, geprueft in Tests/spaeh_test.cpp. Saetze in Story/plausch.txt.
#pragma once
#include <cstring>
#include <vector>

namespace calloway::plausch
{
struct FSatz { int Gespraech; int Wer; const char* Text; const char* Geste; };
inline const std::vector<FSatz>& Saetze()
{
	static const std::vector<FSatz> Alle = {
#include "PlauschData.inl"
	};
	return Alle;
}
inline int Gespraeche() { return Saetze().empty() ? 0 : Saetze().back().Gespraech + 1; }
/** So lange dauert ein Satz ohne Aufnahme. */
inline float Dauer(const char* Text) { return 1.3f + .055f * static_cast<float>(std::strlen(Text)); }

/** Zwei, die zusammenstehen. Weiter gibt den Satz zurueck, der jetzt beginnt, sonst nullptr. */
struct FPlausch
{
	int Satz = -1; float Naechster = 0.f; int Nummer = 0;
	/** Beginnt beim Gespraech Start. Die anderen folgen der Reihe nach, damit sich nichts bald wiederholt. */
	void Beginne(int Start, float Jetzt) { const int N = Gespraeche(); Nummer = N ? ((Start % N) + N) % N : 0; Satz = -1; Naechster = Jetzt; }
	/** Etwas hat sie gestoert: Danach fangen sie mit dem naechsten Thema an. */
	void Stoere(float Jetzt) { if (Satz >= 0) { Satz = -1; ++Nummer; } Naechster = Jetzt + 1.6f; }
	const FSatz* Weiter(float Jetzt)
	{
		const std::vector<FSatz>& Alle = Saetze(); if (Alle.empty() || Jetzt < Naechster) return nullptr;
		if (Satz < 0) { const int G = Nummer % Gespraeche(); for (Satz = 0; Alle[static_cast<size_t>(Satz)].Gespraech != G; ++Satz) {} }
		const FSatz& S = Alle[static_cast<size_t>(Satz)]; const size_t N = static_cast<size_t>(Satz) + 1; const bool bLetzter = N >= Alle.size() || Alle[N].Gespraech != S.Gespraech;
		Naechster = Jetzt + Dauer(S.Text) + (bLetzter ? 2.8f : .4f); if (bLetzter) { Satz = -1; ++Nummer; } else ++Satz;
		return &S;
	}
};
}
