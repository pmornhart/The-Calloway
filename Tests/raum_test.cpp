// Prueft die Zimmer der Geschichte: Moebel, Plaetze, Wege, Treppe, Kamera und ob fuer alle Gaeste Platz ist. Uebersetzen: siehe Tests/pruefen.sh
#include "CallowayRaum.h"
#include "CallowaySzene.h"
#include <cstdio>
#include <set>
#include <string>

using namespace calloway; using namespace calloway::raum;
static int Fehler = 0;
static void Pruefe(bool bGut, const std::string& Was) { if (!bGut) { ++Fehler; std::printf("FEHLER: %s\n", Was.c_str()); } }
static bool Ueberschneidet(const FKasten& A, const FKasten& B) { return A.X0 < B.X1 - .5f && B.X0 < A.X1 - .5f && A.Y0 < B.Y1 - .5f && B.Y0 < A.Y1 - .5f && A.Z0 < B.Z1 - .5f && B.Z0 < A.Z1 - .5f; }
static std::string Zahl(size_t I) { return std::to_string(I); }

/** Weg dorthin, und er fuehrt wirklich nirgends durch ein Moebel. */
static bool Hin(const std::vector<FKasten>& K, FOrt Von, FOrt Nach)
{
	const std::vector<FOrt> W = Weg(K, Von, Nach); if (W.empty() || Weite(W.back(), Nach) > .1f) return false;
	FOrt Ich = Von; for (const FOrt& P : W) { if (!Gerade(K, Ich, P, kMensch - 6.f)) return false; Ich = P; } return true;
}

int main()
{
	size_t Plaetze = 0, Kameras = 0;
	for (const char* Name : {"Bar", "Salon", "Theater", "Halle", "Turm", "Zimmer", "Buero", "Kontor"}) for (int Art = HatHinter(Name) ? 2 : 1; Art <= 2; ++Art)
	{
		const std::string Wo = std::string(Name) + (Art < 2 ? " mit Tisch" : ""); const std::vector<FKasten> K = Hindernisse(Name, Art), M = Moebel(Name, Art), H = Hohes(Name); const std::vector<FPlatz> G = Gaeste(Name, Art); const bool bOben = std::string(Name) == "Zimmer";
		for (size_t A = 0; A < K.size(); ++A)
		{
			Pruefe(K[A].X0 >= -kX - 6.f && K[A].X1 <= kX + 6.f && K[A].Y0 >= -kY - 6.f && K[A].Y1 <= kY + 6.f && K[A].Z1 <= kHoch, Wo + ": Moebel " + Zahl(A) + " ragt aus dem Raum");
			// Regale duerfen sich beruehren, die Bruestung laeuft hinter den Baenken entlang, der Stuhl steckt im Zimmer halb unter dem Schreibtisch
			if (!bOben) for (size_t B = A + 1; B < K.size(); ++B) Pruefe(!Ueberschneidet(K[A], K[B]) || std::string(Name) == "Halle", Wo + ": Moebel " + Zahl(A) + " und " + Zahl(B) + " stehen ineinander");
		}
		Pruefe(Passt(K, kDavor), Wo + ": in der Tuer steht etwas"); Pruefe(AnTuer(kDavor) && !InTuer(kDavor) && InTuer({kX - kMensch, kTuer.Y}), Wo + ": die Tuer liegt falsch"); Pruefe(Hin(K, kDavor, {kX - kMensch - 2.f, kTuer.Y}), Wo + ": man kommt nicht mehr hinaus");
		// Menschen: keiner steckt im Moebel oder im anderen
		std::vector<FPlatz> Alle = G; if (!bOben) Alle.push_back(Gastgeber(Name, Art));
		for (size_t A = 0; A < Alle.size(); ++A)
		{
			const FPlatz& P = Alle[A]; ++Plaetze; const std::string Wer = Wo + ", Platz " + Zahl(A);
			if (P.Halt == EHalt::Steht) Pruefe(Passt(K, P.Ort, A == G.size() && AmTresen(Name, Art) ? 24.f : 32.f), Wer + ": steht im Moebel");
			else if (P.Halt == EHalt::Stuhl) Pruefe(Passt(M, P.Ort, 18.f), Wer + ": der Stuhl steckt im Moebel");
			Pruefe(std::abs(P.Ort.X) < kX - 25.f && std::abs(P.Ort.Y) < kY - 25.f, Wer + ": steckt in der Wand"); Pruefe(Weite(P.Ort, kDavor) > 95.f, Wer + ": versperrt die Tuer");
			for (size_t B = A + 1; B < Alle.size(); ++B) Pruefe(Weite(P.Ort, Alle[B].Ort) > 64.f, Wer + ": steht in Platz " + Zahl(B));
			if (std::string(Name) == "Bar") Pruefe(Weite(P.Ort, kFuss) > 90.f, Wer + ": steht auf der Treppe");
		}
		// Zwei nebeneinander schauen sich ungefaehr an
		for (size_t A = 0; A + 1 < G.size(); A += 2) for (const auto& [I, J] : {std::pair{A, A + 1}, std::pair{A + 1, A}}) Pruefe(std::abs(Drehung(G[I].Blick, Richtung(G[I].Ort, G[J].Ort))) < 75.f || Weite(G[I].Ort, G[J].Ort) > 200.f, Wo + ": Gast " + Zahl(I) + " kehrt seinem Nachbarn den Ruecken zu");
		// Mit allen Leuten darin kommt Lucian ueberall hin
		std::vector<FKasten> Voll = K; for (const FPlatz& P : Alle) Voll.push_back(Mensch(P.Ort));
		std::vector<FOrt> Ziele = {Sitzplatz(Name, Art).Vor}; if (!bOben) Ziele.push_back(Lucian(Name, Art).Vor); else Ziele.push_back(kBett.Vor); if (std::string(Name) == "Bar") Ziele.push_back(kFuss); if (HatHinter(Name)) Ziele.push_back(Hinter(Name).Ort);
		std::vector<FKasten> Ohne = K; const FPlatz Sitz = Sitzplatz(Name, Art); for (const FPlatz& P : Alle) if (Weite(P.Ort, Sitz.Ort) > 20.f) Ohne.push_back(Mensch(P.Ort)); // auf seinen Hocker setzt sich keiner, solange er dort hin soll
		for (size_t I = 0; I < Ziele.size(); ++I) { Pruefe(Passt(Ohne, Ziele[I], kMensch - 1.f), Wo + ": Ziel " + Zahl(I) + " ist verstellt"); Pruefe(Hin(Ohne, kDavor, Ziele[I]) && Hin(Ohne, Ziele[I], kDavor), Wo + ": Ziel " + Zahl(I) + " ist nicht zu erreichen"); }
		if (std::string(Name) == "Bar") Pruefe(AnTreppe(kFuss) && !Hinauf(kFuss) && Hinauf({kAntritt - 45.f, -285.f}) && !Hinauf({kAntritt - 45.f, -190.f}), "Bar: die Treppe liegt falsch");
		if (HatHinter(Name)) { const FOrt P = Hinter(Name).Ort; Pruefe(AnHinter(Name, P) && !AnTuer(P) && !AnHinter(Name, kDavor) && !InTuer(P), Wo + ": die Tuer zur Hintertreppe liegt falsch"); for (const FPlatz& X : G) Pruefe(Weite(X.Ort, P) > 90.f, Wo + ": ein Gast versperrt die Hintertreppe"); }
		for (size_t A = 0; A < G.size(); ++A)
		{
			std::vector<FKasten> Rest = K; for (size_t B = 0; B < Alle.size(); ++B) if (A != B) Rest.push_back(Mensch(Alle[B].Ort));
			const FOrt S = Davor(Rest, G[A], kDavor); const float D = Weite(S, G[A].Ort); Rest.push_back(Mensch(G[A].Ort)); Pruefe(Passt(Rest, S, kMensch - 1.f) && D > 70.f && D < 170.f && Hin(Rest, kDavor, S), Wo + ": mit Gast " + Zahl(A) + " kann man nicht reden");
		}
		if (!bOben) { const float D = Weite(Lucian(Name, Art).Ort, Gastgeber(Name, Art).Ort); Pruefe(D > 115.f && D < 172.f, Wo + ": Lucian steht zum Reden zu nah oder zu weit weg"); }
		// Filmkamera und Verfolgerkamera bleiben im Zimmer und stecken in keinem Schrank
		for (float X = -520.f; X <= 520.f; X += 26.f) for (float Y = -470.f; Y <= 470.f; Y += 26.f) for (const float Z : {-20.f, 90.f, 190.f, 320.f, 400.f}) { ++Kameras; Pruefe(Sichtbar(H, Name, Halte(H, Name, {X, Y, Z})), Wo + ": Filmkamera steckt fest bei " + std::to_string(X) + " " + std::to_string(Y) + " " + std::to_string(Z)); }
		for (float X = -340.f; X <= 340.f; X += 34.f) for (float Y = -290.f; Y <= 290.f; Y += 29.f) if (Passt(K, {X, Y})) for (float B = 0.f; B < 360.f; B += 30.f) for (const float N : {-50.f, -20.f, 0.f, 35.f})
		{
			++Kameras; const FPunkt Ich{X, Y, 94.f}; const FArm A = Arm(H, Name, Ich, B, N, 205.f, 48.f, 46.f); const FPunkt P = Verfolger(Ich, B, N, A.Lang, A.Seite, A.Hoch); Pruefe(A.Lang >= 0.f && A.Lang <= 205.f && Sichtbar(H, Name, P), Wo + ": Verfolgerkamera steckt in der Wand"); if (Fehler > 40) return 1;
		}
		const FArm Mitte = Arm(H, Name, {100.f, -60.f, 94.f}, 180.f, -10.f, 205.f, 48.f, 46.f); Pruefe(Mitte.Lang > 190.f && Mitte.Seite > 47.f, Wo + ": mitten im Zimmer ist die Kamera zu nah");
	}
	// Treppe: Stufen, die man wirklich steigen kann, bis hinter die Schwelle
	const std::vector<FKasten> S = Stufen(); float Vorige = 0.f; for (size_t I = 0; I < 6; ++I) { Pruefe(S[I].Z1 - Vorige > 5.f && S[I].Z1 - Vorige < 25.f && (I == 0 || std::abs(S[I].X1 - S[I - 1].X0) < .1f), "Treppe: Stufe " + Zahl(I) + " passt nicht"); Vorige = S[I].Z1; }
	// Alle Szenen der Geschichte: Wer hineingeht, findet einen Platz, und das Zimmer gibt es
	Pruefe(Namen("Isaak Brandt,  Jonas Voss ,Anselm, Anselm,") == std::vector<std::string>({"Isaak Brandt", "Jonas Voss", "Anselm"}) && Namen("").empty() && Namen(" , ").empty(), "Namen werden falsch getrennt");
	size_t Zimmer = 0, Voll = 0; FGame Spiel; for (const FMission& J : Jobs()) Spiel.Done.insert(J.Id); bool bOben = false;
	for (size_t I = 0; I < Missions().size(); ++I)
	{
		Spiel.MissionIndex = static_cast<int>(I); Pruefe(Spiel.Mission().Id == Missions()[I].Id, Missions()[I].Id + ": laeuft nicht"); const auto& Schritte = Missions()[I].Steps;
		for (size_t J = 0; J < Schritte.size(); ++J)
		{
			Spiel.StepIndex = static_cast<int>(J); bOben |= Schritte[J].Kind == EStep::Sit && Schritte[J].Gang == 1; if (!Spiel.Inside()) { Pruefe(Anwesende(Spiel).empty(), Missions()[I].Id + ": Gaeste auf der Strasse"); continue; }
			Zimmer += Schritte[J - 1].Kind == EStep::Enter; const std::string Wer = Spiel.RoomPerson(); const szene::FRaum* R = szene::Raum(Missions()[I].Id, Wer); const std::string Name = R ? R->Name : "Bar"; const int Art = R ? R->Art : 0; const std::vector<std::string> A = Anwesende(Spiel); Voll = std::max(Voll, A.size());
			Pruefe(A.size() <= Gaeste(Name, Art).size(), Missions()[I].Id + ": zu wenig Plaetze fuer " + Zahl(A.size()) + " Gaeste"); Pruefe(std::find(A.begin(), A.end(), Wer) == A.end() && std::find(A.begin(), A.end(), "Lucian") == A.end(), Missions()[I].Id + ": jemand steht doppelt da"); Pruefe(std::set<std::string>(A.begin(), A.end()).size() == A.size(), Missions()[I].Id + ": ein Gast steht doppelt da");
		}
	}
	Pruefe(Zimmer > 20 && Voll >= 7 && bOben, "Die Szenen drinnen fehlen in der Geschichte");
	// Der Reiher: erst nach der Heimkehr offen
	FGame Neu; Pruefe(!Zuhause(Neu) && Reiher() >= 0, "Der Reiher steht zu frueh offen"); for (size_t I = 0; I < Missions().size(); ++I) if (Missions()[I].Id == "heimkehr") Neu.MissionIndex = static_cast<int>(I) + 1; Neu.StepIndex = 0; Neu.Businesses[Reiher()] = 1; Pruefe(Zuhause(Neu), "Der Reiher bleibt nach der Heimkehr zu");
	if (Fehler) std::printf("GESCHEITERT: %d Fehler\n", Fehler); else std::printf("OK: 7 Zimmer, %zu Plaetze, %zu Kameras, %zu Szenen drinnen, hoechstens %zu Gaeste\n", Plaetze, Kameras, Zimmer, Voll);
	return Fehler ? 1 : 0;
}
