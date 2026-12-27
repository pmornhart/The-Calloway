// Was beim Beobachten wirklich passiert: Wer geht wann wohin, was traegt er, was sieht Lucian daran. Ohne Unreal, siehe Tests/spaeh_test.cpp.
#pragma once
#include <string>
#include <vector>

namespace calloway::vorgang
{
/** Alle Orte in cm vor der Tuer: X laengs der Strasse, Y zum Haus hin. */
enum class ETat { Steht, Redet, Streife, Schleppt, Notiert, Foto, Telefon, Zeigt, Reicht, Packt, Wehrt, Legt, Drinnen, Hinein, Einsteigen, Weg };
enum class EDing { Nichts, Kiste, Koffer, Geige, Umschlag, Akten, Buch, Schluessel, Eule, Paket, Schirm };
/** Blickziele: 0 bis 3 die Leute, 4 um wen es geht, dazu Lucian, die Tuer oder geradeaus. */
constexpr int Gast = 4, Lucian = 9, Tuer = 8, Niemand = -1;
/** Ab: Anteil der Beobachtungszeit, ab dem er das tut, bis zu seinem naechsten Eintrag. Schleppt geht von (X,Y) nach (X2,Y2) und zurueck. Notiz: was Lucian daran erkennt. */
struct FAkt { double Ab; int Wer; ETat Tat; double X, Y; int Zu; EDing Ding; const char* Notiz; double X2 = 0, Y2 = 0; };
/** Von, Bis: gilt fuer Schritte dieser Laenge in Sekunden. Rolle: Name der Leute, leer = wie die Bande. RedeAb: vorher faellt kein Satz der Geschichte. bWagen: Ihr Wagen steht bereit. */
struct FVorgang { const char* Name; const char* Ort; int Von, Bis, Leute; const char* Rolle; double RedeAb; bool bWagen; std::vector<FAkt> Akte; };

inline const std::vector<FVorgang>& Alle()
{
	using enum ETat; using D = EDing;
	static const std::vector<FVorgang> V =
	{
		{"kisten", "hafen", 0, 99, 3, "", 0.0, false,
		{
			{0.00, 0, Zeigt, -40, 390, Gast, D::Nichts, ""},
			{0.00, Gast, Schleppt, -430, 560, Niemand, D::Kiste, "Isaak schleppt Kisten. Der Mann im Anzug treibt ihn an.", 330, 560},
			{0.00, 1, Steht, 480, 400, Gast, D::Nichts, ""},
			{0.00, 2, Streife, 0, 0, Niemand, D::Nichts, ""},
			{0.34, 1, Notiert, 480, 400, Gast, D::Buch, "Einer z\303\244hlt jede Kiste mit."},
			{0.50, Gast, Steht, 40, 560, 0, D::Nichts, ""},
			{0.52, 0, Packt, 0, 0, Gast, D::Nichts, "Er schubst Isaak. Isaak wehrt sich nicht."},
			{0.66, 0, Zeigt, -40, 390, Gast, D::Nichts, ""},
			{0.66, Gast, Schleppt, -430, 560, Niemand, D::Kiste, "", 330, 560},
			{0.80, 0, Telefon, -190, 330, Niemand, D::Nichts, "Drei Leute. Isaak steht allein bei den Kisten."},
		}},
		{"notizbuecher", "uhrmacher", 0, 99, 2, "", 0.0, false,
		{
			{0.00, 0, Redet, -275, 300, 1, D::Nichts, ""},
			{0.00, 1, Redet, -145, 300, 0, D::Nichts, "Zwei M\303\244nner. Sie warten auf niemanden, sie beobachten."},
			{0.28, 0, Notiert, -275, 300, Niemand, D::Buch, "Der eine schreibt alles in ein Notizbuch."},
			{0.40, 1, Foto, 40, 240, Niemand, D::Nichts, "Der andere macht Fotos vom Laden."},
			{0.56, 1, Notiert, -60, 300, 0, D::Buch, ""},
			{0.70, 0, Legt, -325, -230, Niemand, D::Buch, "Sie lassen die Notizb\303\274cher f\303\274r jemanden liegen."},
			{0.72, 1, Legt, 325, 230, Niemand, D::Buch, ""},
			{0.88, 0, Weg, 0, 0, Niemand, D::Nichts, ""},
			{0.90, 1, Weg, 0, 0, Niemand, D::Nichts, "Sie gehen. Die B\303\274cher sind noch da."},
		}},
		{"frachtbriefe", "zollamt", 0, 99, 4, "", 0.0, false,
		{
			{0.00, 0, Redet, -275, 300, 1, D::Nichts, ""},
			{0.00, 1, Redet, -145, 300, 0, D::Nichts, ""},
			{0.00, 2, Streife, 0, 0, Niemand, D::Nichts, "Vier Wachen. Eine l\303\244uft Streife."},
			{0.00, 3, Schleppt, 620, 420, Niemand, D::Kiste, "", 200, 640},
			{0.36, 0, Reicht, -275, 300, 1, D::Umschlag, "Ein Umschlag wechselt den Besitzer. Das ist Geld."},
			{0.36, 1, Reicht, -145, 300, 0, D::Nichts, ""},
			{0.42, 0, Steht, -275, 300, 1, D::Nichts, ""},
			{0.42, 1, Steht, -145, 300, 0, D::Umschlag, ""},
			{0.50, 1, Hinein, 0, 0, Niemand, D::Umschlag, ""},
			{0.52, 0, Telefon, -275, 300, Niemand, D::Nichts, ""},
			{0.68, 1, Steht, -60, 330, 0, D::Akten, "Er kommt mit einem Stapel Papiere zur\303\274ck: die Frachtbriefe."},
			{0.80, 0, Reicht, -200, 330, 1, D::Akten, ""},
			{0.80, 1, Steht, -60, 330, 0, D::Nichts, ""},
			{0.86, 0, Zeigt, -200, 330, 3, D::Akten, "Die Papiere bleiben hier. Noch."},
		}},
		{"buchhalter", "hotel", 0, 99, 3, "Saals Mann", 0.0, true,
		{
			{0.00, 0, Telefon, -275, 300, Niemand, D::Nichts, "Drei M\303\244nner vor dem Hotel, der Wagen steht bereit."},
			{0.00, 1, Steht, 300, 330, Tuer, D::Nichts, ""},
			{0.00, 2, Streife, 0, 0, Niemand, D::Nichts, ""},
			{0.00, Gast, Drinnen, 0, 0, Niemand, D::Koffer, ""},
			{0.32, 0, Steht, -150, 300, Gast, D::Nichts, "Sie sehen alle zur T\303\274r."},
			{0.40, Gast, Steht, 30, 330, Niemand, D::Koffer, "Da ist er: der Buchhalter, mit Koffer."},
			{0.58, 0, Packt, 0, 0, Gast, D::Nichts, "Sie packen ihn!"},
			{0.58, 1, Packt, 0, 0, Gast, D::Nichts, ""},
			{0.60, Gast, Wehrt, 30, 330, 0, D::Koffer, ""},
			{0.70, Gast, Einsteigen, 0, 0, Niemand, D::Koffer, "Sie zerren ihn in den Wagen."},
			{0.90, 0, Einsteigen, 0, 0, Niemand, D::Nichts, ""},
			{0.90, 1, Einsteigen, 0, 0, Niemand, D::Nichts, ""},
		}},
		{"angebot", "oper", 0, 40, 3, "", 0.0, false,
		{
			{0.00, 0, Zeigt, -90, 430, Gast, D::Nichts, ""},
			{0.00, Gast, Steht, 40, 520, 0, D::Geige, "Die Frau hat einen Koffer dabei. Keine Geige, da wette ich."},
			{0.00, 1, Steht, -420, 330, Gast, D::Nichts, ""},
			{0.00, 2, Streife, 0, 0, Niemand, D::Nichts, ""},
			{0.36, 0, Reicht, -90, 430, Gast, D::Umschlag, "Er h\303\244lt ihr Geld hin."},
			{0.44, Gast, Wehrt, 40, 520, 0, D::Geige, "Sie nimmt es nicht."},
			{0.56, 0, Zeigt, -90, 430, Gast, D::Nichts, ""},
			{0.66, 1, Steht, 160, 390, Gast, D::Nichts, ""},
			{0.68, 2, Steht, 220, 640, Gast, D::Nichts, "Jetzt stellen sie sich um sie herum."},
			{0.82, 0, Packt, 0, 0, Gast, D::Nichts, "Er packt sie am Arm. Das geht nicht gut aus."},
		}},
		{"unterschrift", "grandhotel", 0, 99, 4, "", 0.6, false,
		{
			{0.00, 0, Redet, -120, 400, Gast, D::Akten, ""},
			{0.00, Gast, Redet, 30, 400, 0, D::Nichts, "Der B\303\274rgermeister, ganz ohne Begleitung."},
			{0.00, 1, Steht, -420, 330, Niemand, D::Nichts, ""},
			{0.00, 2, Streife, 0, 0, Niemand, D::Nichts, ""},
			{0.00, 3, Steht, 480, 330, Niemand, D::Nichts, ""},
			{0.22, 0, Reicht, -120, 400, Gast, D::Akten, "Der Maskierte h\303\244lt ihm Papiere hin."},
			{0.28, 0, Steht, -120, 400, Gast, D::Nichts, ""},
			{0.28, Gast, Notiert, 30, 400, Niemand, D::Buch, "Wendt unterschreibt, ohne zu lesen."},
			{0.48, Gast, Reicht, 30, 400, 0, D::Akten, ""},
			{0.54, Gast, Steht, 30, 400, 0, D::Nichts, ""},
			{0.54, 0, Steht, -120, 400, Gast, D::Akten, "Der Maskierte hat, was er wollte."},
			{0.62, 1, Steht, -60, 560, Gast, D::Nichts, ""},
			{0.64, 3, Steht, 170, 470, Gast, D::Nichts, ""},
			{0.74, 1, Packt, 0, 0, Gast, D::Nichts, "Sie halten ihn fest!"},
			{0.74, 3, Packt, 0, 0, Gast, D::Nichts, ""},
			{0.76, Gast, Wehrt, 30, 400, 0, D::Nichts, ""},
		}},
		{"pause", "botschaft", 0, 99, 3, "Wache", 0.0, false,
		{
			{0.00, 0, Steht, -190, 300, Niemand, D::Nichts, "Drei Wachen vor der T\303\274r."},
			{0.00, 1, Steht, 190, 300, Niemand, D::Nichts, ""},
			{0.00, 2, Streife, 0, 0, Niemand, D::Nichts, ""},
			{0.25, 0, Foto, -190, 300, Niemand, D::Nichts, "Einer schaut dauernd auf die Uhr."},
			{0.42, 0, Redet, -60, 330, 1, D::Nichts, ""},
			{0.42, 1, Redet, 70, 330, 0, D::Nichts, ""},
			{0.62, 0, Zeigt, -60, 330, 2, D::Nichts, "Er winkt die anderen zu sich."},
			{0.62, 2, Steht, 10, 210, 0, D::Nichts, ""},
			{0.76, 0, Weg, 0, 0, Niemand, D::Nichts, "Pause. Der Weg ist gleich frei."},
			{0.79, 1, Weg, 0, 0, Niemand, D::Nichts, ""},
			{0.82, 2, Weg, 0, 0, Niemand, D::Nichts, ""},
		}},
		{"eule", "oper", 41, 99, 4, "Gast", 0.0, false,
		{
			{0.00, 0, Redet, -275, 300, 1, D::Nichts, "Lauter Masken und keiner stellt sich vor."},
			{0.00, 1, Redet, -145, 300, 0, D::Nichts, ""},
			{0.00, 2, Drinnen, 0, 0, Niemand, D::Eule, ""},
			{0.00, 3, Telefon, 560, 520, Niemand, D::Nichts, ""},
			{0.26, 2, Steht, 200, 330, Niemand, D::Eule, "Einer kommt allein heraus. Eine Eulenmaske."},
			{0.42, 2, Steht, 200, 330, Lucian, D::Eule, "Er schaut her. Die ganze Zeit."},
			{0.55, 0, Hinein, 0, 0, Niemand, D::Nichts, ""},
			{0.57, 1, Hinein, 0, 0, Niemand, D::Nichts, "Drinnen f\303\244ngt es an."},
			{0.72, 2, Zeigt, 200, 330, Lucian, D::Eule, ""},
			{0.80, 2, Hinein, 0, 0, Niemand, D::Eule, "Er geht hinein, ganz langsam. Als sollst du mitkommen."},
		}},
		{"schluessel", "garage", 0, 99, 4, "Fahrer", 0.0, false,
		{
			{0.00, 0, Redet, -275, 300, 1, D::Nichts, ""},
			{0.00, 1, Redet, -145, 300, 0, D::Nichts, "Vier Fahrer von den Neuen."},
			{0.00, 2, Schleppt, 620, 420, Niemand, D::Kiste, "", 260, 560},
			{0.00, 3, Telefon, 560, 180, Niemand, D::Nichts, ""},
			{0.34, 3, Steht, 60, 330, 1, D::Schluessel, "Jeder hat einen eigenen Schl\303\274ssel."},
			{0.52, 0, Legt, -975, -230, Niemand, D::Schluessel, "Feierabend: Sie legen die Schl\303\274ssel ab."},
			{0.52, 1, Legt, -325, 230, Niemand, D::Schluessel, ""},
			{0.54, 3, Legt, 325, -230, Niemand, D::Schluessel, ""},
			{0.56, 2, Legt, 975, 230, Niemand, D::Schluessel, ""},
			{0.84, 0, Weg, 0, 0, Niemand, D::Nichts, "Sie gehen schlafen. Die Schl\303\274ssel bleiben."},
			{0.86, 1, Weg, 0, 0, Niemand, D::Nichts, ""},
			{0.86, 3, Weg, 0, 0, Niemand, D::Nichts, ""},
			{0.88, 2, Weg, 0, 0, Niemand, D::Nichts, ""},
		}},
		{"feierabend", "verlag", 0, 99, 2, "Kollege", 0.0, false,
		{
			{0.00, 0, Redet, -275, 300, 1, D::Nichts, "Zwei Kollegen machen Pause."},
			{0.00, 1, Redet, -145, 300, 0, D::Nichts, ""},
			{0.00, Gast, Drinnen, 0, 0, Niemand, D::Akten, ""},
			{0.40, 1, Weg, 0, 0, Niemand, D::Nichts, "Der Erste geht nach Hause."},
			{0.42, 0, Foto, -275, 300, Niemand, D::Nichts, ""},
			{0.66, 0, Weg, 0, 0, Niemand, D::Nichts, ""},
			{0.70, Gast, Steht, 40, 330, Niemand, D::Akten, "Da kommt Reuter, mit einer Mappe unter dem Arm."},
		}},
		{"nachtwaechter", "museum", 0, 99, 1, "Nachtw\303\244chter", 0.0, false,
		{
			{0.00, 0, Steht, -120, 330, Niemand, D::Nichts, "Ein Nachtw\303\244chter, ganz allein."},
			{0.25, 0, Telefon, -120, 330, Niemand, D::Nichts, ""},
			{0.45, 0, Notiert, 60, 360, Tuer, D::Buch, "Er tr\303\244gt etwas ein. Gleich geht er los."},
			{0.70, 0, Weg, 0, 0, Niemand, D::Nichts, "Er dreht seine Runde. Die T\303\274r ist frei."},
		}},
	};
	return V;
}
/** Der Vorgang zu einem Ort und der Laenge des Schrittes. nullptr: keiner, dann stehen sie nur beieinander. */
inline const FVorgang* Fuer(const std::string& Ort, int Sekunden) { for (const FVorgang& X : Alle()) if (Ort == X.Ort && Sekunden >= X.Von && Sekunden <= X.Bis) return &X; return nullptr; }
/** Was Wer zu diesem Zeitpunkt tut (Anteil 0 bis 1), nullptr = kommt nicht vor. */
inline const FAkt* Jetzt(const FVorgang& X, int Wer, double Anteil) { const FAkt* A = nullptr; for (const FAkt& B : X.Akte) if (B.Wer == Wer && (!A || B.Ab <= Anteil)) A = &B; return A; }
/** Die letzte Erkenntnis bis zu diesem Zeitpunkt. */
inline const char* Notiz(const FVorgang& X, double Anteil) { const char* N = ""; double Ab = -1; for (const FAkt& B : X.Akte) if (B.Notiz[0] && B.Ab <= Anteil && B.Ab >= Ab) { N = B.Notiz; Ab = B.Ab; } return N; }
/** Modell in der Hand, leer = keins. */
inline const char* Modell(EDing D) { switch (D) { case EDing::Kiste: return "SM_Beute_HandKiste"; case EDing::Koffer: return "SM_Beute_HandKoffer"; case EDing::Geige: return "SM_Beute_HandGeige"; case EDing::Umschlag: return "SM_Beute_HandUmschlag"; case EDing::Akten: return "SM_Beute_HandMappe"; case EDing::Buch: return "SM_Beute_HandBuch"; case EDing::Schluessel: return "SM_Beute_HandSchluessel"; case EDing::Paket: return "SM_Beute_HandPaket"; case EDing::Schirm: return "SM_Beute_HandSchirm"; default: return ""; } }
/** Worte der Regie: "gibt_paket", "traegt_koffer". Nichts: kenne ich nicht. */
inline EDing Heisst(const std::string& Wort)
{
	const size_t N = Wort.find('_'); const std::string W = N == std::string::npos ? Wort : Wort.substr(N + 1);
	return W == "kiste" ? EDing::Kiste : W == "koffer" ? EDing::Koffer : W == "umschlag" ? EDing::Umschlag : W == "akten" ? EDing::Akten : W == "buch" ? EDing::Buch : W == "schluessel" ? EDing::Schluessel : W == "paket" ? EDing::Paket : W == "schirm" ? EDing::Schirm : EDing::Nichts;
}
/** Was dann am Boden liegt: dasselbe Stueck, das Lucian danach einsammelt. */
inline const char* Liegt(EDing D) { switch (D) { case EDing::Kiste: return "SM_Beute_HandKiste"; case EDing::Buch: return "SM_Beute_Buecher"; case EDing::Schluessel: return "SM_Beute_Schluessel"; case EDing::Akten: return "SM_Beute_Akten"; default: return ""; } }
}
