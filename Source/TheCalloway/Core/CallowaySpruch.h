// Lucians Sprueche zwischendurch: wann er etwas sagt und was. Ohne Unreal, geprueft in Tests/core_test.cpp (sprueche). Die Saetze stehen in Story/sprueche.txt.
#pragma once
#include "CallowayCore.h"
#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace calloway::spruch
{
constexpr double kAbstand = 45., kJeAnlass = 240.;   // Sekunden zwischen zwei Spruechen, und bis zum selben Anlass
constexpr double kStille = 1.5;                      // so lange muss vorher keiner geredet haben
/** Was gerade passiert ist, geht vor. Umschauen und Herumstehen koennen warten. */
inline int Rang(EAnlass A)
{
	switch (A)
	{
	case EAnlass::Unfall: case EAnlass::Weg: return 4;
	case EAnlass::Nass: case EAnlass::Platt: case EAnlass::Sturz: case EAnlass::Entkommen: return 3;
	case EAnlass::Kratzer: case EAnlass::Kampf: case EAnlass::Geklaut: return 2;
	case EAnlass::Wahrzeichen: case EAnlass::Rueckkehr: return 1;
	default: return 0;
	}
}
/** Merkt sich, was er schon gesagt hat, und wartet auf eine ruhige Sekunde. Kommt keine, bleibt der Spruch weg. */
class FMund
{
public:
	/** Etwas ist passiert. Nach: so lange wartet er damit. Frist: danach passt es nicht mehr. */
	void Melde(EAnlass A, double Now, double Nach = 1., double Frist = 6., const std::string& Ort = "")
	{
		if (bWill && Now <= Bis && Rang(Was) > Rang(A)) return;
		bWill = true; Was = A; Wo = Ort; Ab = Now + Nach; Bis = Now + Nach + Frist;
	}
	/** bFrei: Es ist wirklich still, siehe ACallowayMode::MaySpeak. nullptr: nichts zu sagen. Zufall: irgendeine Zahl. */
	const FSpruch* Sag(double Now, bool bFrei, bool bJung, unsigned Zufall)
	{
		if (!bWill) return nullptr;
		if (Now > Bis) { bWill = false; return nullptr; }
		if (Now < Ab || !bFrei) return nullptr;
		const size_t I = static_cast<size_t>(Was); if (Now < Zuletzt + kAbstand || Now < JeAnlass[I] + kJeAnlass) { bWill = false; return nullptr; }
		std::vector<const FSpruch*> Passt, Neu;
		for (const FSpruch& X : Quips(Was)) if ((X.When == 2 || (X.When == 0) == bJung) && X.Place == Wo) { Passt.push_back(&X); if (!Gesagt.count(X.Text)) Neu.push_back(&X); }
		bWill = false;
		// Alles durch: von vorn, aber nie zweimal hintereinander dasselbe. Zu einem Ort faellt ihm nur einmal etwas ein.
		if (Neu.empty() && Wo.empty() && Passt.size() > 1) for (const FSpruch* X : Passt) { Gesagt.erase(X->Text); if (X->Text != Letzter[I]) Neu.push_back(X); }
		if (Neu.empty()) return nullptr;
		const FSpruch* X = Neu[Zufall % Neu.size()]; Gesagt.insert(X->Text); Letzter[I] = X->Text; Zuletzt = JeAnlass[I] = Now; return X;
	}
	/** Neues Spiel oder geladen: vergessen, was gerade war, aber nicht, was er schon gesagt hat. */
	void Vergiss() { bWill = false; }
	bool Will() const { return bWill; }
	/** Lohnt es sich, danach zu suchen? */
	bool Bereit(EAnlass A, double Now) const { return Now >= Zuletzt + kAbstand && Now >= JeAnlass[static_cast<size_t>(A)] + kJeAnlass; }
private:
	bool bWill = false; EAnlass Was = EAnlass::Unfall; std::string Wo; double Ab = 0., Bis = 0., Zuletzt = -1e9;
	std::vector<double> JeAnlass = std::vector<double>(static_cast<size_t>(kAnlaesse), -1e9);
	std::vector<std::string> Letzter = std::vector<std::string>(static_cast<size_t>(kAnlaesse));
	std::set<std::string> Gesagt;
};
/** Alles, was ihn schweigen laesst. Einzeln, damit der Test jedes davon prueft. */
struct FLage { bool bSpielt = false, bRedet = false, bKlingelt = false, bKampf = false, bLauert = false, bMitfahrer = false, bWeg = false; double Still = 0.; };
/** bSpielt: das normale Spiel laeuft, kein Film, Menue, Laden oder Telefon. bLauert: beobachtet oder verfolgt gerade jemanden. bWeg: bewusstlos, im Wasser, festgenommen oder schwarzes Bild. */
inline bool Darf(const FLage& L) { return L.bSpielt && !L.bRedet && !L.bKlingelt && !L.bKampf && !L.bLauert && !L.bMitfahrer && !L.bWeg && L.Still >= kStille; }
}
