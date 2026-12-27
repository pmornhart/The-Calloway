#pragma once
#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"

/** Misst, womit das Spiel sein Bild verbringt. Dauert eins zu lange, steht hinterher in Saved/Logs/Ruckler.txt, woran es lag. */
struct FCallowayTakt
{
	enum ETeil : int32 { Kacheln, Welt, Lampen, Haeuser, Verkehr, Fussgaenger, Laeden, Navi, Figuren, Menschen, Aufraeumen, Rest, Viele };
	/** Ab dem Aufruf bis zum Ende des Blocks zaehlt die Zeit fuer diesen Teil. Eine Messung darin zaehlt nur fuer sich. */
	struct FMessung
	{
		explicit FMessung(ETeil In) : Teil(In), Seit(FPlatformTime::Seconds()), Davor(Innen) { Innen = 0.; }
		~FMessung() { const double T = FPlatformTime::Seconds() - Seit; Dauer[Teil] += T - Innen; Innen = Davor + T; }
		FMessung(const FMessung&) = delete; FMessung& operator=(const FMessung&) = delete;
		ETeil Teil; double Seit, Davor;
	};
	static void Neu(const TCHAR* Was);
	/** Einmal je Bild, bevor irgendetwas gerechnet wird. Sekunden: so lange hat das vorige gedauert. */
	static void Bild(float Sekunden, bool bZaehlt, const FVector& Wo, int32 Wagen, int32 Leute);
	/** Raeumt den Speicher auf, solange das Bild ohnehin schwarz ist. */
	static void Schwarz();
	static double Dauer[Viele], Innen;
};
