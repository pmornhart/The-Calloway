// Verkehr und Fussgaenger auf dem Strassennetz: Fahrspuren, Boegen ueber die Kreuzungen, Ampeln, Haltelinien und Wege auf dem Gehsteig.
// Meter in der echten Stadt, ohne Unreal, geprueft in Tests/fluss_test.cpp. Arm: Nummer in netz::Knoten()[K].Arme.
#pragma once
#include "CallowayNetz.h"

namespace calloway::fluss
{
/** Mitte der rechten Fahrspur, Meter rechts der Strassenmitte. */
float Spur(const netz::FStrasse& G);
/** Gassen und Treppen gehoeren den Fussgaengern. */
bool Faehrt(const netz::FStrasse& G);
/** So weit vor dem Knoten enden Spur und Gehsteig auf diesem Arm, dahinter liegt die Kreuzung. */
float Ecke(int Knoten, int Arm);
/** Hat die Kreuzung Ampeln? Gruppe: 0 oder 1, fuer ampel::Bild. */
bool Ampel(int Knoten);
int Gruppe(int Knoten, int Arm);
/** Mitte der Haltelinie auf der Strassenmitte, V zeigt zum Knoten. Zwischen ihr und der Kreuzung liegt der Ueberweg. */
struct FHalt { FPoint P, V; };
FHalt Halt(int Knoten, int Arm);
constexpr float kLinie = 4.4f, kUeberweg = 2.f; // Haltelinie und Mitte des Ueberwegs hinter der Ecke

/** Unterwegs auf einer Strasse, bVor: von A nach B. */
struct FFahrt { int Strasse = -1; bool bVor = true; bool Da() const { return Strasse >= 0; } bool operator==(const FFahrt& X) const { return Strasse == X.Strasse && bVor == X.bVor; } };
const netz::FStrasse& Auf(FFahrt F);
/** Knoten am Ende und der Arm, auf dem er dort ankommt. */
int Ziel(FFahrt F);
int Zielarm(FFahrt F);
int Startarm(FFahrt F);
/** Wohin es am Ende weitergeht. Zurueck nur, wenn es keine andere Strasse gibt. */
std::vector<FFahrt> Weiter(FFahrt F);
/** Bleibt auf dieser Strasse nur das Wenden? Sackgassen meidet, wer dort nichts zu tun hat. */
bool Sackgasse(FFahrt F);
/** 0 geradeaus, 1 rechts, 3 links wie verkehr::EWende. */
int Wende(FFahrt Von, FFahrt Nach);
/** Punkte auf der Fahrspur bis zur Ecke am Ende, ab Weg Meter nach dem Anfang der Strasse. */
std::vector<FPoint> Spurweg(FFahrt F, float Ab = 0.f);
/** Bogen ueber die Kreuzung, ohne den ersten Punkt. */
std::vector<FPoint> Bogen(FFahrt Von, FFahrt Nach);
/** Naechste befahrbare Strasse in Blickrichtung. Ab: Meter seit ihrem Anfang, so gewaehlt, dass er nicht in der Kreuzung steht. */
FFahrt Nahe(FPoint P, FPoint Blick, float& Ab, float Weit = 150.f);
/** Autobahn, Rampe oder Zubringer. Schnell: die Autobahn selbst. Diese Strassen stehen hinter denen aus netz::Strassen() und gehoeren nur den Wagen. */
bool Bahn(FFahrt F);
bool Schnell(FFahrt F);
/** Naechste Stelle auf der Autobahn. Ab: Meter seit dem Anfang des Stuecks. */
FFahrt NaheBahn(FPoint P, float& Ab, float Weit = 60.f);
/** Kommen beide auf dieselbe Kreuzung zu: Muss Ich warten, bis Er vorbei ist? An Ampeln nur beim Linksabbiegen, sonst gilt die groessere Strasse, dann rechts vor links. */
bool Wartet(FFahrt Ich, int IchWende, FFahrt Er, int ErWende);
/** Auf der Jagd: die naechste Strasse auf dem kuerzesten Weg zu diesem Punkt. */
FFahrt Jagd(FFahrt F, FPoint Wohin);
/** Hoechsttempo in cm/s fuer einen Knick um Winkel (Bogenmass) auf Lang Metern Weg. */
float Kurventempo(float Winkel, float Lang);

/** Stelle auf der Strasse, die man gerade entlangfaehrt, rund Weit Meter voraus und immer moeglichst geradeaus. bEntgegen: Fahrt in der Gegenrichtung, auf der Autobahn drueben auf der anderen Seite. */
FFahrt Voraus(FPoint P, FPoint Blick, float Weit, bool bEntgegen, float& Ab, bool bBahn = false);

/** Zu Fuss auf dem Gehsteig. bRechts: in Laufrichtung auf der rechten Seite. Breite 0 bis 1: vom Bordstein zur Hauswand. */
struct FGang { int Strasse = -1; bool bVor = true, bRechts = true; float Breite = .4f; };
/** Abstand von der Strassenmitte. In Gassen und auf Treppen laeuft man auf der Strasse selbst. */
float Gehquer(const netz::FStrasse& G, float Breite);
/** Punkte bis zum Ueberweg am Ende der Strasse, ab Weg Meter nach ihrem Anfang. */
std::vector<FPoint> Gehweg(const FGang& G, float Ab = 0.f);
/** Um die Hausecke in die naechste Strasse. Punkte: der Weg um die Ecke. */
FGang Umecke(const FGang& G, std::vector<FPoint>& Punkte);
/** Am Ende der Strasse hinueber auf die andere Seite. */
FGang Hinueber(const FGang& G, FPoint& Drueben);
/** Gibt es dort einen Bordstein, oder ist es eine Gasse, die man einfach quert? */
bool Uebergang(const FGang& G);
/** Naechster Gehsteig. Ab: Meter seit dem Anfang in Laufrichtung. */
FGang NaheZuFuss(FPoint P, bool bVor, float& Ab, float Weit = 400.f);
/** Steht P auf einer Fahrbahn? Rand: von dort der naechste Punkt auf dem Gehsteig derselben Seite. */
bool AufFahrbahn(FPoint P, FPoint& Rand);
/** Wohin jemand rennt, der weg will. Weg: Richtung mit Laenge 1. In der Naehe einer Strasse immer den Gehsteig entlang und um die Ecke, nie auf die Fahrbahn. */
FPoint Flucht(FPoint P, FPoint Weg, float Weit = 8.f);
/** Wo der Bogen von einer Strasse in die naechste endet und wohin es dort geht. */
void Ausfahrt(FFahrt Von, FFahrt Nach, FPoint& Ort, FPoint& Richtung);
/** Wo Leute beisammenstehen: neben den Tueren von Orten, Laeden, Clubs und bei den Kisten am Kai. Nie auf der Fahrbahn, nie im Weg zur Tuer. */
struct FTreff { FPoint P; bool bHafen; };
constexpr float kTreffRund = .62f; // so weit stehen sie von der Mitte
const std::vector<FTreff>& Treffs();
}
