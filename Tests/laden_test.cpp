// Prueft die Laeden von innen: Masse, Aussparung im Haus, freie Wege, Reichweite der Waren, Kunden und der Weg durch die Tuer.
#include "CallowayLaden.h"
#include "CallowayLage.h"
#include <cstdio>
#include <queue>
#include <set>
using namespace calloway; using namespace calloway::laden;

static int Fehler = 0;
static void Pruefe(bool bGut, const std::string& Was) { if (!bGut) { ++Fehler; std::printf("FEHLER: %s\n", Was.c_str()); } }
/** Alle Stellen, die man von der Tuer aus zu Fuss erreicht, im Raster von fuenf Zentimetern. */
struct FKarte
{
	static constexpr int NX = 180, NY = 180; std::vector<char> Da = std::vector<char>(NX * NY, 0);
	static FOrt Ort(int X, int Y) { return {-510.f + 5.f * static_cast<float>(X), -60.f + 5.f * static_cast<float>(Y)}; }
	explicit FKarte(const std::vector<FKasten>& K)
	{
		std::queue<int> Q; const auto Nimm = [&](int X, int Y) { if (X < 0 || Y < 0 || X >= NX || Y >= NY || Da[static_cast<size_t>(X + Y * NX)] || !Frei(K, Ort(X, Y))) return; Da[static_cast<size_t>(X + Y * NX)] = 1; Q.push(X + Y * NX); };
		Nimm(102, 10); while (!Q.empty()) { const int I = Q.front(); Q.pop(); Nimm(I % NX + 1, I / NX); Nimm(I % NX - 1, I / NX); Nimm(I % NX, I / NX + 1); Nimm(I % NX, I / NX - 1); }
	}
	bool Hin(FOrt P) const { const int X = static_cast<int>(std::lround((P.X + 510.f) / 5.f)), Y = static_cast<int>(std::lround((P.Y + 60.f) / 5.f)); return X >= 0 && Y >= 0 && X < NX && Y < NY && Da[static_cast<size_t>(X + Y * NX)]; }
};
static bool Ueberschneidet(const FKasten& A, const FKasten& B) { return A.X0 < B.X1 - .5f && B.X0 < A.X1 - .5f && A.Y0 < B.Y1 - .5f && B.Y0 < A.Y1 - .5f && A.Z0 < B.Z1 - .5f && B.Z0 < A.Z1 - .5f; }

int main()
{
	int Zahl = 0, Waren = 0;
	for (size_t I = 0; I < Shops().size(); ++I)
	{
		const FShop& S = Shops()[I]; if (!Begehbar(S.Kind)) { Pruefe(Plaetze(S).empty() && Moebel(S.Kind).empty(), S.Name + ": bleibt draussen, hat aber einen Raum"); continue; }
		++Zahl; const std::vector<FKasten> K = Hindernisse(S.Kind); const FKarte Karte(K);
		for (size_t A = 0; A < K.size(); ++A)
		{
			Pruefe(K[A].X0 >= kLinks && K[A].X1 <= kRechts && K[A].Y0 >= laden::kVorn && K[A].Y1 <= kHinten && K[A].Z1 < kHoch, S.Name + ": Moebel ragt aus dem Raum, Nummer " + std::to_string(A));
			for (size_t B = A + 1; B < K.size(); ++B) Pruefe(!Ueberschneidet(K[A], K[B]), S.Name + ": Moebel " + std::to_string(A) + " und " + std::to_string(B) + " stehen ineinander");
		}
		Pruefe(Karte.Hin(kThekenplatz) && AnTheke(kThekenplatz), S.Name + ": die Theke ist nicht zu erreichen"); Pruefe(!Karte.Hin(kInhaber), S.Name + ": man kann hinter die Theke laufen"); Pruefe(Frei(K, kInhaber), S.Name + ": der Inhaber steckt fest");
		// Jede Ware steht im Regal, ist zu Fuss erreichbar und wird von ihrem Platz aus auch gewaehlt
		const std::vector<FPlatz> P = Plaetze(S); Pruefe(P.size() == S.Goods.size(), S.Name + ": nicht jede Ware hat einen Platz"); std::set<int> Alle;
		for (size_t W = 0; W < P.size(); ++W)
		{
			const FPlatz& Q = P[W]; const std::string Name = S.Name + ", " + Goods()[static_cast<size_t>(Q.Gut)].Name; ++Waren; Alle.insert(Q.Gut); Pruefe(Karte.Hin(Q.Steh), Name + ": der Platz davor ist nicht zu erreichen");
			const float Weit = std::hypot(Q.X - Q.Steh.X, Q.Y - Q.Steh.Y); Pruefe(Naechste(P, Q.Steh, {(Q.X - Q.Steh.X) / Weit, (Q.Y - Q.Steh.Y) / Weit}) == static_cast<int>(W), Name + ": davor wird eine andere Ware gewaehlt"); Pruefe(!AnTheke(Q.Steh), Name + ": steht im Bereich der Theke");
			Pruefe(Naechste(P, Q.Steh, {1.f, 0.f}) < 0, Name + ": wird auch mit dem Ruecken dazu gewaehlt"); Pruefe(Drin({Q.X, Q.Y}) && Q.Z > 20.f && Q.Z < 220.f, Name + ": liegt ausserhalb");
			for (size_t V = W + 1; V < P.size(); ++V) Pruefe(std::hypot(P[V].Steh.X - Q.Steh.X, P[V].Steh.Y - Q.Steh.Y) > 45.f, Name + ": Waren stehen zu dicht");
			const FWare M = Ware(Goods()[static_cast<size_t>(Q.Gut)]); Pruefe(!M.Modell.empty() || S.Kind == EShop::Barbier, Name + ": hat kein Modell");
		}
		Pruefe(Alle.size() == S.Goods.size(), S.Name + ": eine Ware steht doppelt da");
		// Kunden stehen frei, nie auf dem einzigen Weg, und laufen geradeaus zwischen ihren Plaetzen
		for (const FGast& G : Gaeste(S.Kind))
		{
			if (G.bSitzt) { Pruefe(Frei(K, G.A, 20.f), S.Name + ": der Stuhl steht in einem Moebel"); std::vector<FKasten> Mehr = K; Mehr.push_back({G.A.X - 25.f, G.A.X + 25.f, G.A.Y - 25.f, G.A.Y + 25.f, 0.f, 90.f}); Pruefe(FKarte(Mehr).Hin(kThekenplatz), S.Name + ": der sitzende Gast versperrt den Weg"); continue; }
			for (int T = 0; T <= 20; ++T) { const float Q = static_cast<float>(T) / 20.f; Pruefe(Karte.Hin({G.A.X + (G.B.X - G.A.X) * Q, G.A.Y + (G.B.Y - G.A.Y) * Q}), S.Name + ": der Kunde laeuft gegen ein Moebel"); }
			for (const FOrt& O : {G.A, G.B}) { std::vector<FKasten> Mehr = K; Mehr.push_back({O.X - 34.f, O.X + 34.f, O.Y - 34.f, O.Y + 34.f, 0.f, 180.f}); Pruefe(FKarte(Mehr).Hin(kThekenplatz), S.Name + ": der Kunde versperrt den Weg zur Theke"); }
		}
		// Aussparung: Das Haus drumherum bleibt vollstaendig, der Raum ist leer, und die Glasfront passt an die Wand
		const FPoint D = ShopDoor(static_cast<int>(I)); const float Mass = Lage(D).Mass, Mitte = D.X * 100.f; const bool bHof = Friedhof(S.CellX, S.CellY); const float CX = Feldmitte(S.CellX, S.CellY).X * 100.f;
		for (const float Hoch : {1000.f, 2100.f})
		{
			const FOrtshaus Feld = Feldhaus(S.CellX, S.CellY, Hoch); const float CY = Feldmitte(S.CellX, S.CellY).Y * 100.f;
			const FTeil Haus = bHof ? FTeil{ETeil::Wand, CX + kHofladen.X, 0.f, 16.f, kHofladen.W, kHofladen.D, 460.f} : FTeil{ETeil::Wand, CX, CY + Feld.Y, 16.f, Feld.W, Feld.D, Feld.H}; const float Vorn = Haus.Y - Haus.D * .5f, Boden = bHof ? 24.f : 16.f;
			const std::vector<FTeil> T = Aussparung(Haus, Mitte, Mass, Boden); if (T.empty()) std::printf("  %s: Haus %.1f x %.1f m, Tuer bei %.1f, kein Platz fuer den Raum\n", S.Id.c_str(), static_cast<double>(Haus.W * .01f), static_cast<double>(Haus.D * .01f), static_cast<double>((Mitte - Haus.X) * .01f)); double Voll = 0.; std::vector<FKasten> Teile;
			for (const FTeil& Q : T) { Voll += static_cast<double>(Q.W) * Q.D * Q.H; Teile.push_back({Q.X - Q.W * .5f, Q.X + Q.W * .5f, Q.Y - Q.D * .5f, Q.Y + Q.D * .5f, Q.Z, Q.Z + Q.H}); Pruefe(Q.Art == Haus.Art, S.Name + ": falsche Wandart"); }
			for (size_t A = 0; A < Teile.size(); ++A) for (size_t B = A + 1; B < Teile.size(); ++B) Pruefe(!Ueberschneidet(Teile[A], Teile[B]), S.Name + ": Hausteile ueberschneiden sich");
			const double Loch = static_cast<double>(kRechts - kLinks + 2.f * kRand) / Mass * ((kHinten + kRand - laden::kVorn + 1.f) / Mass) * (Boden + kHoch + kRand - 16.f) + 2. * kGlasHalb / Mass * (laden::kVorn - 1.f) / Mass * (Boden + kHoch + kRand - 16.f), Ganz = static_cast<double>(Haus.W) * Haus.D * Haus.H;
			Pruefe(std::abs(Voll + Loch - Ganz) < Ganz * 1e-4, S.Name + ": die Aussparung passt nicht ins Haus"); Pruefe(Haus.Z + Haus.H > Boden + kHoch + 60.f, S.Name + ": das Haus ist zu niedrig");
			for (const FOrt& O : {FOrt{0.f, 5.f}, FOrt{0.f, 400.f}, FOrt{kLinks + 1.f, 30.f}, FOrt{kRechts - 1.f, 790.f}}) { const float X = Mitte + O.X / Mass, Y = Vorn + O.Y / Mass; for (const FKasten& C : Teile) Pruefe(!(X > C.X0 && X < C.X1 && Y > C.Y0 && Y < C.Y1 && 100.f > C.Z0 && 100.f < C.Z1), S.Name + ": im Raum steckt noch Mauerwerk"); }
		}
	}
	// Durch die Tuer: von ueberall draussen nach ueberall drinnen und zurueck, nie durch die Glasfront
	const std::vector<FKasten> F = Front();
	for (int A = 0; A < 24; ++A) for (int B = 0; B < 12; ++B) for (const bool bRein : {true, false})
	{
		const FOrt Aussen{-900.f + 78.f * static_cast<float>(A), A % 3 == 0 ? -72.f : A % 3 == 1 ? -300.f : -900.f}, Innen{-440.f + 65.f * static_cast<float>(B), B % 3 == 0 ? 55.f + laden::kVorn : B % 3 == 1 ? 130.f : 540.f}; FOrt P = bRein ? Aussen : Innen; const FOrt Ziel = bRein ? Innen : Aussen; int N = 0; bool bWand = false;
		for (; N < 900 && std::hypot(P.X - Ziel.X, P.Y - Ziel.Y) > 12.f; ++N)
		{
			const FOrt W = Weg(P, Ziel); const float DX = W.X - P.X, DY = W.Y - P.Y, L = std::max(1.f, std::hypot(DX, DY)); P = {P.X + DX / L * std::min(8.f, L), P.Y + DY / L * std::min(8.f, L)};
			for (const FKasten& C : F) if (C.Z0 < 100.f) { const float X = P.X - std::clamp(P.X, C.X0, C.X1), Y = P.Y - std::clamp(P.Y, C.Y0, C.Y1); bWand = bWand || std::hypot(X, Y) < 33.f; }
		}
		Pruefe(N < 900 && !bWand, "Weg durch die Tuer: " + std::to_string(A) + "/" + std::to_string(B) + (bRein ? " hinein" : " hinaus"));
	}
	for (int I = 0; I < 6; ++I) { const FOrt P = Posten(I); Pruefe(!Drin(P) && std::abs(P.X) - 34.f > kTuerHalb, "Ein Leibwaechter steht in der Tuer"); }
	Pruefe(TuerAuf({0.f, -200.f}) && TuerAuf({0.f, 180.f}) && !TuerAuf({0.f, -300.f}) && !TuerAuf({300.f, 100.f}), "Die Tuer geht zur falschen Zeit auf");
	std::printf("%s: %d Laeden zum Hineingehen, %d Waren im Regal\n", Fehler ? "GESCHEITERT" : "OK", Zahl, Waren); return Fehler > 0;
}
