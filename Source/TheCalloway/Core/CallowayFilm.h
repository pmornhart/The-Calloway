// THE CALLOWAY - Filmszenen: kurze Szenen in der Grafik des Spiels, geschrieben in Story/filme.txt. Ohne Unreal, damit Tests/ sie pruefen kann.
#pragma once
#include "CallowayCore.h"

namespace calloway::film
{
/** Meter ab dem Mittelpunkt der Szene: X nach rechts, Y von der Strasse zum Haus, Z nach oben. Im Zimmer ab der Zimmermitte. */
struct FPunkt { float X = 0.f, Y = 0.f, Z = 0.f; };
/** Haltung: 0 steht, 1 sitzt auf einem Stuhl, 2 sitzt ohne eigenen Stuhl, 3 traegt einen Schirm. Trauer: schwarze Kleidung, im Stehen liegen die Haende uebereinander. Look: Figur aus Rohdaten/Modelle, leer = wie immer. Rund: sitzt an einem kleinen runden Tisch des Hauses (szene::kRundtisch). */
struct FRolle { std::string Kurz, Name, Look; FPunkt Ort; float Grad = 0.f; int Haltung = 0; bool Hut = false, Jung = false, Trauer = false, Rund = false; };
struct FDing { std::string Kurz, Modell; FPunkt Ort; float Grad = 0.f, Gross = 1.f; };
/** Kurz: nur bei Lichtern, die sich bewegen. */
struct FLicht { std::string Kurz; FPunkt Ort; int Farbe = 0xFFFFFF; float Candela = 5.f, Radius = 8.f; };
/** Weg waehrend eines Bildes, fuer Figuren und Dinge. Art: 1 laeuft schon, wenn er beginnt, 2 bleibt am Ziel nicht stehen (der naechste Weg schliesst an), 4 geht nach dem Schnitt und in der Blende weiter, 8 im selben Tritt wie das Ding, das er schiebt. */
struct FWeg { std::string Wer; FPunkt Ziel; float Grad = 0.f, Kipp = 0.f, Ab = 0.f, Dauer = 1.f; int Art = 0; };
/** Regiewort fuer eine Figur (siehe FSpiel::Tue), "blick KURZ" (schaut dorthin, ohne KURZ wieder geradeaus) oder ein Geraeusch, wenn Wer leer ist. */
struct FTun { std::string Wer, Was; float Ab = 0.f; };
struct FBild
{
	float Dauer = 4.f, Winkel = 40.f, WinkelBis = 40.f; FPunkt Von, Nach, Auf, AufBis;
	bool Auf_ = false, Ab_ = false;      // blendet auf, blendet ab
	bool Schwarz = false;                // nur Schrift und Ton
	float SatzAb = .6f; int Satz = 0, Saetze = 0; // Bereich in FFilm::Zeilen
	std::string Schrift, Unterzeile;
	std::vector<FWeg> Wege; std::vector<FTun> Tun;
};
struct FFilm
{
	std::string Id, Titel, Raum; int Ort = -1, Uhr = -1, Wetter = -1;
	std::vector<FRolle> Rollen; std::vector<FDing> Dinge; std::vector<FLicht> Lichter; std::vector<FBild> Bilder; std::vector<FLine> Zeilen;
};
const std::vector<FFilm>& Filme();
const FFilm* Film(const std::string& Id);
/** Kennung des Hauses, wenn der Film im wirklichen Inneren eines Ortes spielt (raum haus:KENNUNG), sonst leer. Meter ab der Mitte seiner Haustuer. */
inline std::string Haus(const FFilm& F) { return F.Raum.rfind("haus:", 0) == 0 ? F.Raum.substr(5) : std::string(); }
/** Wo Rolle Nr am Ende des Films steht. Z unter -3: Sie ist da schon aus dem Bild, dann false. */
bool Zuletzt(const FFilm& F, int Nr, FPunkt& Ort, float& Grad);
/** Beginnt der Film mit jemandem, der schon schlaeft? Dann faellt er im Schritt davor muede in den Sessel. */
bool Schlaeft(const FFilm& F);
/** 0 bis 1, weich angefahren und weich gebremst. */
inline float Weich(float T) { T = T < 0.f ? 0.f : T > 1.f ? 1.f : T; return T * T * (3.f - 2.f * T); }
/** Wie weit jemand nach Sek Sekunden auf seinem Weg ist, 0 bis 1. Ein Mensch geht zuegig an, dann gleichmaessig und bremst erst auf den letzten Schritten. */
inline float Gang(float Sek, float Dauer, int Art)
{
	const float D = Dauer > .1f ? Dauer : .1f, An = Art & 1 ? 0.f : D * .3f < .6f ? D * .3f : .6f, Aus = Art & 2 ? 0.f : D * .3f < .7f ? D * .3f : .7f, V = 1.f / (D - .5f * An - .5f * Aus);
	if (Sek <= 0.f) return 0.f;
	if (Sek >= D) return 1.f;
	if (Sek < An) return .5f * V * Sek * Sek / An;
	if (Sek <= D - Aus) return V * (Sek - .5f * An);
	const float R = D - Sek; return 1.f - .5f * V * R * R / Aus;
}
/** So lange bleibt jeder Film schwarz, bis alle ruhig dastehen, die Haende gefaltet und die Schirme offen sind. */
constexpr float kVorlauf = 1.6f;
inline FPunkt Misch(const FPunkt& A, const FPunkt& B, float T) { return {A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T, A.Z + (B.Z - A.Z) * T}; }
/** Kamera zur Zeit Sek des Bildes. Lang ist seine wirkliche Laenge, sie waechst mit den Aufnahmen. */
struct FSicht { FPunkt Auge, Auf; float Winkel = 40.f; };
FSicht Sicht(const FBild& B, float Sek, float Lang);
/** So hell ist das Bild: 0 schwarz, 1 ganz da. */
float Helligkeit(const FBild& B, float Sek, float Lang);
constexpr float kBlende = 1.1f;
}
