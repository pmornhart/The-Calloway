// Uhr und Wetter von Port Halden. Rechnet nur aus der Spielzeit: gleiche Uhrzeit, gleicher Himmel. Kennt Unreal nicht.
#pragma once

namespace calloway
{
enum class EWetter { Klar, Wolken, Regen, Gewitter, Nebel, Anzahl };
struct FTon { float R, G, B; };
/** Alles, was Himmel, Licht, Boden und Klang wissen muessen. Anteile laufen von 0 bis 1. */
struct FWelt
{
	float Tag;                    // 0 Nacht, 1 heller Tag
	float Wolken, Regen, Nebel, Gewitter;
	float Nass;                   // Pfuetzen, trocknen erst Stunden nach dem Regen
	float Fenster;                // Anteil der sonst hellen Fenster, die gerade leuchten
	float Laternen;               // Strassenlicht
	float Sterne;
	bool bSonne;                  // Das grosse Licht ist die Sonne, sonst der Mond
	float Hoch, Seit;             // Hoehe ueber dem Horizont und Laufrichtung des Lichts in Grad
	float LichtStark; FTon LichtTon;
	FTon Zenit, Horizont;         // Himmelsfarben, der Horizont ist auch die Farbe des Nebels
	float SonneHoch, SonneSeit, MondHoch, MondSeit, MondPhase; // Phase 0 Neumond, .5 Vollmond
};
constexpr double kErsteStunde = 21.75;       // Ein neues Spiel beginnt nachts im Regen
constexpr float kTagMinuten = 16.f, kNachtMinuten = 32.f; // echte Minuten fuer 7 bis 18 Uhr und fuer den Rest
constexpr double kWetterStunden = 3.0;

/** Stunden seit Mitternacht des ersten Tages, um echte Sekunden weitergedreht. Nachts vergeht die Zeit langsamer. */
double UhrWeiter(double Stunden, float Sekunden);
/** Schlafen: bis zur naechsten Stunde Uhr (0 bis 24). */
double UhrBis(double Stunden, double Uhr);
EWetter WetterAm(int Abschnitt);
EWetter Wetter(double Stunden);
const char* WetterName(EWetter Art);
FWelt Welt(double Stunden);
/** Fuer Fotos: festes Wetter statt des gewuerfelten. */
FWelt WeltMit(double Stunden, EWetter Art);
}
