// Prueft die Deckung: Platz am Wagen, nichts steckt im Blech, Schuesse werden nur von der anderen Seite aufgehalten.
#include "CallowayDeckung.h"
#include <iostream>
using namespace calloway::deckung;
#define PRUEFE(X) do { if (!(X)) { std::cerr << "FEHLER Zeile " << __LINE__ << ": " << #X << '\n'; return 1; } } while (false)
int main()
{
	const double L = 235, B = 92;
	for (int I = -90; I <= 90; ++I) for (int J = -70; J <= 70; ++J)
	{
		const double X = I * 6., Y = J * 6., DX = std::max(0., std::abs(X) - L), DY = std::max(0., std::abs(Y) - B); const FPlatz P = AnKasten(X, Y, L, B);
		PRUEFE(P.bDa == (std::hypot(DX, DY) <= Reichweite)); if (!P.bDa) continue;
		PRUEFE(std::abs(std::hypot(P.NX, P.NY) - 1) < 1e-9 && (std::abs(P.X) > L + 40 || std::abs(P.Y) > B + 40));
		// Der Platz haelt still: Wer dort steht, wird nicht weitergeschoben
		const FPlatz Z = AnKasten(P.X, P.Y, L, B); PRUEFE(Z.bDa && Z.Weg < 1e-6 && Z.NX == P.NX && Z.NY == P.NY);
		// Ein Schuetze weit drueben schiesst durch den Wagen, einer auf derselben Seite nicht
		PRUEFE(Schneidet(P.X - P.NX * 1500, P.Y - P.NY * 1500, P.X, P.Y, L, B) && !Schneidet(P.X + P.NX * 1500, P.Y + P.NY * 1500, P.X, P.Y, L, B));
	}
	PRUEFE(!Schneidet(-500, 200, 500, 200, L, B) && Schneidet(-500, 0, 500, 0, L, B) && Schneidet(0, 0, 10, 10, L, B) && !Schneidet(-900, 0, -500, 0, L, B));
	PRUEFE(TrifftMensch(10, 120) && !TrifftMensch(40, 120) && !TrifftMensch(5, 190) && TrifftMensch(5, 160) && !TrifftMensch(5, 160, true));
	std::cout << "OK (deckung): Platz am Wagen, Schuesse von drueben und von der eigenen Seite, Treffer an Leuten\n"; return 0;
}
