// Prueft Verkehr und Passanten ohne Unreal.
#include "CallowayVerkehr.h"
#include "CallowayPassant.h"
#include "CallowayAmpel.h"
#include <cstdio>
#include <cstdlib>
namespace V = calloway::verkehr; using calloway::fahrt::V2; using calloway::fahrt::Lang; using calloway::fahrt::Punkt;
static void Pruefe(bool Gut, const char* Was) { if (!Gut) { std::printf("FEHLER (verkehr): %s\n", Was); std::exit(1); } }
int main()
{
	// Bogen: beginnt und endet auf der rechten Spur, ohne Knick, nie ueber den Gehweg und links nie auf der Gegenspur der Ausfahrt
	for (int R = 0; R < 4; ++R) for (const int W : {V::Geradeaus, V::Rechts, V::Links})
	{
		const V2 M{8000, -16000}, A = V::AufSpur(M, R, -V::kEcke); const auto Weg = V::Bogen(M, R, W); const int N = (R + W) & 3; V2 Von = A, Vor = V::Vorn(R);
		Pruefe(Lang(Weg.back() - V::AufSpur(M, N, V::kEcke)) < 1e-6, "Bogen endet auf der Spur");
		for (const V2 P : Weg)
		{
			const V2 D = calloway::fahrt::Eins(P - Von); Pruefe(Punkt(D, Vor) > std::cos(16. / 57.3), "Bogen ohne Knick"); Von = P; Vor = D;
			const V2 Q = P - M; const double E = 1000.; // die vier Hausbloecke beginnen 10 m neben der Mitte
			const double X = std::max(0., E - std::abs(Q.X)), Y = std::max(0., E - std::abs(Q.Y)); Pruefe(X > 0. || Y > 0., "Bogen bleibt auf der Strasse");
			if (X == 0. || Y == 0.) Pruefe((X == 0. ? Y : X) > 300., "Wagen streift den Gehweg nicht");
		}
		Pruefe(Punkt(Vor, V::Vorn(N)) > .99, "faehrt gerade aus dem Bogen");
	}
	// Vor dem Bogen langsamer, weit davor frei
	Pruefe(V::TempoVorBogen(0., V::Rechts) < 440. && V::TempoVorBogen(4000., V::Links) > 1050. && V::TempoVorBogen(0., V::Geradeaus) > 1e6, "Tempo vor dem Bogen");
	// Zehn Wagen hintereinander: der erste bremst, steht und faehrt wieder. Niemand faehrt auf, alle kommen wieder in Fahrt.
	double X[10], T[10], P[10] = {}; for (int I = 0; I < 10; ++I) { X[I] = -1900. * I; T[I] = 900.; } double Eng = 1e9, HartBremst = 0.;
	for (int K = 0; K < 60 * 60; ++K)
	{
		const double Zeit = K / 60.; const bool bHalt = Zeit > 8. && Zeit < 25.;
		for (int I = 0; I < 10; ++I)
		{
			const double A = I == 0 ? (bHalt ? -420. : V::Folge(T[0], 950., 1e9, 0.)) : V::Folge(T[I], 950. + 20. * (I % 3), X[I - 1] - X[I] - 480., T[I - 1]);
			P[I] = V::Fuss(P[I], A, 1 / 60.); T[I] = std::max(0., T[I] + P[I] / 60.); HartBremst = std::min(HartBremst, A);
		}
		for (int I = 0; I < 10; ++I) { X[I] += T[I] / 60.; if (I) Eng = std::min(Eng, X[I - 1] - X[I] - 480.); }
		if (std::abs(Zeit - 24.9) < .005) for (int I = 0; I < 8; ++I) Pruefe(T[I] < 25., "Schlange steht");
	}
	Pruefe(Eng > 120., "niemand faehrt auf"); Pruefe(HartBremst > -1300., "Schlange bremst sanft"); for (const double Z : T) Pruefe(Z > 700., "Schlange faehrt wieder");
	// Ploetzliches Hindernis 12 m vor ihm bei 34 km/h: haelt davor
	double L = 1200., G = 950., F1 = 0.; for (int K = 0; K < 600; ++K) { F1 = V::Fuss(F1, V::Folge(G, 950., L, 0.), 1 / 60.); G = std::max(0., G + F1 / 60.); L -= G / 60.; } Pruefe(L > 60. && L < 400. && G < 15., "haelt vor dem Hindernis");
	// Sieht er den stehenden Wagen rechtzeitig, bremst er sanft, ohne Ruck, und steht mit gutem Abstand
	L = 2700.; G = 950.; F1 = 0.; double Haerteste = 0., Ruck = 0.; for (int K = 0; K < 900; ++K) { const double Vorher = F1; F1 = V::Fuss(F1, V::Folge(G, 950., L, 0.), 1 / 60.); if (G > 60.) { Haerteste = std::min(Haerteste, F1); Ruck = std::max(Ruck, std::abs(F1 - Vorher) * 60.); } G = std::max(0., G + F1 / 60.); L -= G / 60.; } Pruefe(L > 180. && L < 420. && G < 15. && Haerteste > -420. && Ruck < 4000., "bremst frueh und weich");
	// Vorfahrt
	Pruefe(V::Gegenverkehr(2500., -720., 900.) && !V::Gegenverkehr(2500., 0., 900.) && !V::Gegenverkehr(6500., -720., 900.) && !V::Gegenverkehr(-500., -720., 900.), "Linksabbieger wartet auf Gegenverkehr");
	Pruefe(V::VonRechts(1500., 1400., 700.) && !V::VonRechts(1500., -1400., 700.) && !V::VonRechts(1500., 4000., 700.), "rechts vor links");
	// Vorbei: Hindernis in der Spur links umfahren, am rechten Rand stehend auch, in der Mitte stehend rechts daran vorbei
	Pruefe(V::Vorbei(0.) < -300. && V::Vorbei(150.) < -120. && V::Vorbei(-200.) > 100. && V::Vorbei(-600.) == 0., "Vorbeifahren");
	double Quer = 0., Weit = 0.; while (Quer > -310.) { Quer = V::Schwenk(Quer, -310., 300., 1 / 60.); Weit += 300. / 60.; } Pruefe(Weit > 450. && Weit < 900., "schwenkt weich aus");
	// Fussgaenger: Wer bei Gruen losgeht, ist nach 11 Sekunden drueben, vorher faehrt quer niemand an
	for (double Z = 0.; Z < 30.; Z += .1) if (V::FussgaengerGruen(Z)) for (double W = 0.; W < 10.4; W += .1)
	{
		Pruefe(calloway::ampel::Bild(Z, 0) == calloway::ampel::EBild::Gruen || Z < 1., "Fussgaenger nur bei Gruen"); Pruefe(calloway::ampel::Bild(Z + W, 1) != calloway::ampel::EBild::Gruen, "Querverkehr wartet, bis alle drueben sind");
	}
	int An = 0; for (int K = 0; K < 6800; ++K) An += V::BlinktAn(K * .001); Pruefe(An > 3300 && An < 4100, "Blinker");
	// Geduld: erst etwas sagen, dann schimpfen, dann wegrennen. Wer ihn in Ruhe laesst, faengt von vorn an.
	calloway::passant::FGeduld F; int Rufe = 0; double Letzte = 0.; for (int K = 0; K < 60 * 20; ++K) if (const int S = F.Schritt(1 / 60., true)) { Pruefe(S == ++Rufe, "Stufen der Reihe nach"); Letzte = K / 60.; } Pruefe(Rufe == 3 && Letzte > 11. && Letzte < 14., "drei Stufen");
	for (int K = 0; K < 60 * 40; ++K) F.Schritt(1 / 60., false);
	Pruefe(F.Stufe == 0 && F.Folgt == 0., "vergisst es wieder");
	for (unsigned W = 0; W < 40; ++W) for (const bool bFrau : {false, true})
	{
		using namespace calloway::passant; Pruefe(!Einmalig(Gesicht(bFrau, W, {})), "Niemand sieht aus wie Elias oder Mara"); const std::string Wer = Gesicht(bFrau, W, {"Mann4", "Frau2"}); Pruefe(Wer != "Mann4" && Wer != "Frau2" && !Einmalig(Wer), "Kein Doppelgaenger neben jemandem aus der Geschichte");
		Pruefe(!Einmalig(Gesicht(bFrau, W, {"Mann2", "Mann3", "Mann4", "Gang1", "Gang2", "Frau1", "Frau2", "Frau3", "Frau5"})), "Auch wenn alle da sind");
	}
	Pruefe(calloway::passant::Folgt(300, -.9, .9, 200, 150) && !calloway::passant::Folgt(300, .9, -.9, 200, 150) && !calloway::passant::Folgt(900, -.9, .9, 200, 150), "Folgen erkannt"); Pruefe(calloway::passant::Rempler(90, 200) && !calloway::passant::Rempler(90, 20) && !calloway::passant::Rempler(150, 300), "Rempler erkannt");
	// Kreuzung frei halten: ohne Stau immer, mit Stau nur, wenn dahinter noch ein ganzer Wagen samt Ueberweg Platz hat
	Pruefe(V::Ausfahrtfrei(1e9, 5) && !V::Ausfahrtfrei(500., 0) && !V::Ausfahrtfrei(1200., 0) && V::Ausfahrtfrei(1500., 0) && !V::Ausfahrtfrei(1500., 1) && V::Ausfahrtfrei(2700., 2), "Kreuzung frei halten");
	std::puts("OK: Verkehr und Passanten"); return 0;
}
