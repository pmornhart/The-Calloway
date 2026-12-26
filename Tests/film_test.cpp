// Filmszenen im wirklichen Haus: Niemand steht in Wand oder Moebel, wer dort sitzt, sitzt auf einem Stuhl des Hauses, und die Kamera bleibt im Raum. Dazu: Wer am Ende wo steht, und der Schub am Wagen.
#include "CallowayFilm.h"
#include "CallowayGriff.h"
#include "CallowayOrte.h"
#include <cmath>
#include <cstring>
#include <iostream>
using namespace calloway;
static int Schlecht = 0, Geprueft = 0;
static void Pruefe(bool bGut, const std::string& Was) { ++Geprueft; if (!bGut) { ++Schlecht; std::cerr << "FEHLER " << Was << '\n'; } }

int main()
{
	int Haeuser = 0;
	for (const film::FFilm& F : film::Filme())
	{
		const std::string Id = film::Haus(F); if (Id.empty()) continue;
		const orte::FHaus* H = orte::Finde(Id); Pruefe(H && H->bBegehbar, F.Id + ": Haus " + Id + " ist nicht begehbar"); if (!H) continue; ++Haeuser;
		const auto Kopf = [&](const std::string& Wer, size_t Bild) { return F.Id + ", Bild " + std::to_string(Bild + 1) + ", " + Wer; };
		const auto Steht = [&](const film::FRolle& R, const film::FPunkt& P, float Grad, const std::string& Wo)
		{
			if (P.Z < -3.f) return;
			const laden::FOrt O{P.X * 100.f, P.Y * 100.f}; Pruefe(orte::Drin(*H, O, 20.f), Wo + " steht nicht im Haus");
			if (R.Haltung != 2) { Pruefe(orte::Frei(*H, O, R.Haltung == 1 ? 24.f : 26.f), Wo + " steckt in Wand oder Moebel"); if (R.Haltung == 1) { const float A = Grad * 3.14159265f / 180.f; Pruefe(orte::Frei(*H, {O.X - 31.f * std::cos(A), O.Y - 31.f * std::sin(A)}, 23.f), Wo + ": Der Stuhl steckt in Wand oder Moebel"); } return; }
			bool bStuhl = false, bTisch = false; const float A = Grad * 3.14159265f / 180.f, TX = O.X + 66.f * std::cos(A), TY = O.Y + 66.f * std::sin(A);
			for (const orte::FMoebel& M : H->Moebel) { const char* N = orte::Modell(M.Modell); if (std::strstr(N, "Stuhl") && std::hypot(M.X - O.X, M.Y - O.Y) < 5.f) bStuhl = true; if (std::strstr(N, "Tisch_Rund") && std::hypot(M.X - TX, M.Y - TY) < 3.f) bTisch = true; }
			Pruefe(bStuhl, Wo + " sitzt auf keinem Stuhl des Hauses"); if (R.Rund) Pruefe(bTisch, Wo + " hat keinen runden Tisch vor sich");
		};
		for (const film::FRolle& R : F.Rollen) Steht(R, R.Ort, R.Grad, Kopf(R.Name, 0));
		for (size_t I = 0; I < F.Bilder.size(); ++I)
		{
			const film::FBild& B = F.Bilder[I]; for (const film::FWeg& W : B.Wege) for (const film::FRolle& R : F.Rollen) if (R.Kurz == W.Wer) Steht(R, W.Ziel, W.Grad, Kopf(R.Name, I) + " am Ziel");
			if (B.Schwarz) continue;
			for (int T = 0; T <= 10; ++T)
			{
				const film::FSicht V = film::Sicht(B, static_cast<float>(T) * .1f, 1.f); const float X = V.Auge.X * 100.f, Y = V.Auge.Y * 100.f, Z = V.Auge.Z * 100.f; bool bFrei = orte::Drin(*H, {X, Y}, 15.f);
				for (const auto* L : {&H->Huelle, &H->Hind}) for (const laden::FKasten& K : *L) if (X > K.X0 - 12.f && X < K.X1 + 12.f && Y > K.Y0 - 12.f && Y < K.Y1 + 12.f && Z > K.Z0 && Z < K.Z1 + 8.f) bFrei = false;
				Pruefe(bFrei, Kopf("Kamera", I) + " steckt in Wand oder Moebel"); if (!bFrei) break;
			}
		}
	}
	Pruefe(Haeuser >= 5, "zu wenige Filme im echten Haus");
	// Am Grab geht es genau dort weiter, wo der Film aufhoert
	{ const film::FFilm* F = film::Film("beerdigung"); film::FPunkt P; float G = 99.f; Pruefe(F && film::Zuletzt(*F, 0, P, G) && F->Rollen[0].Name == "Lucian" && std::abs(P.X + 9.75f) < .01f && std::abs(P.Y + 14.3f) < .01f && G == 0.f, "Lucian steht nach der Beerdigung nicht am Grab"); }
	{ const film::FFilm* F = film::Film("nacht"); Pruefe(F && film::Schlaeft(*F), "Lucian schlaeft in der Nacht nicht"); }
	// Beim Schieben liegen die Haende die ganze Zeit an derselben Stelle des Kofferraums
	if (const film::FFilm* F = film::Film("kaimauer"))
	{
		film::FPunkt I, W; for (const film::FRolle& R : F->Rollen) if (R.Name == "Isaak Brandt") I = R.Ort; for (const film::FDing& D : F->Dinge) if (D.Kurz == "W") W = D.Ort;
		bool bGefunden = false;
		for (const film::FBild& B : F->Bilder)
		{
			float Ab = -1.f, Bis = -1.f; for (const film::FTun& T : B.Tun) { if (T.Was == "schieben") Ab = T.Ab; if (T.Was == "loslassen") Bis = T.Ab; } if (Ab < 0.f) continue; bGefunden = true;
			const auto Bei = [&B](const char* Wer, film::FPunkt P, float T) { for (const film::FWeg& X : B.Wege) if (X.Wer == Wer && T >= X.Ab) P = film::Misch(P, X.Ziel, film::Weich((T - X.Ab) / X.Dauer)); return P; };
			for (float T = Ab + 1.1f; T < Bis; T += .05f) { const float D = Bei("W", W, T).Y - Bei("I", I, T).Y; Pruefe(std::abs(D - 2.66f - static_cast<float>(griff::kSchubWeit) * .01f) < .02f, "Isaaks Haende sind bei " + std::to_string(T) + " s nicht am Wagen: " + std::to_string(D)); }
		}
		Pruefe(bGefunden, "am Kai schiebt niemand");
	}
	if (Schlecht) { std::cerr << Schlecht << " Fehler\n"; return 1; }
	std::cout << "OK (film): " << Haeuser << " Filme im echten Haus, " << Geprueft << " Pruefungen\n"; return 0;
}
