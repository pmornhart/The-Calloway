// Eigene Haeuser: Nachschlagen, Platz der Waren und Wege. Die Tabelle selbst macht Tools/orte_bauen.py.
#include "CallowayOrte.h"
#include "CallowayLage.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace calloway::orte
{
namespace
{
#include "OrteData.inl"
}
bool Stoesst(const FKasten& K, FOrt P, float R) { if (K.Z1 <= 40.f || K.Z0 >= 185.f) return false; const float X = P.X - std::clamp(P.X, K.X0, K.X1), Y = P.Y - std::clamp(P.Y, K.Y0, K.Y1); return X * X + Y * Y < R * R; }
const std::vector<FHaus>& Haeuser() { static const std::vector<FHaus> Alle(std::begin(kHaeuser), std::end(kHaeuser)); return Alle; }
const char* Modell(int Nummer) { return kModelle[Nummer]; }
const FHaus* Finde(const std::string& Id) { for (const FHaus& H : Haeuser()) if (Id == H.Id) return &H; return nullptr; }
const FHaus* AufFeld(int CellX, int CellY)
{
	for (const FLocation& L : Locations()) if (L.CellX == CellX && L.CellY == CellY) return Finde(L.Id);
	for (const FShop& S : Shops()) if (S.Location < 0 && S.CellX == CellX && S.CellY == CellY) return Finde(S.Id);
	for (const FEstate& E : Estates()) if (E.CellX == CellX && E.CellY == CellY) return Finde(E.Id);
	return nullptr;
}
const FHaus* HausVon(const FShop& S) { if (Friedhof(S.CellX, S.CellY)) return Finde(S.Id); return S.Location >= 0 ? Finde(Locations()[static_cast<size_t>(S.Location)].Id) : Finde(S.Id); }
FPoint Tuerpunkt(const FHaus& H, int CellX, int CellY)
{
	if (std::strcmp(H.Id, "blumen") == 0) { const FPoint C = Feldmitte(CellX, CellY); return {C.X + laden::kHofladen.X * .01f, C.Y - 19.5f}; } // eigenes kleines Haus neben dem Friedhofstor
	return Vordertuer(CellX, CellY);
}
float Bodenhoehe(const FHaus& H) { return std::strcmp(H.Id, "friedhof") == 0 || std::strcmp(H.Id, "blumen") == 0 ? 25.5f : 17.5f; }

bool Drin(const FHaus& H, FOrt P, float Luft) { if (P.Y < Luft) return false; for (const FFlur& F : H.Flur) if (P.X > F.X0 - 6.f && P.X < F.X1 + 6.f && P.Y > F.Y0 - 6.f && P.Y < F.Y1 + 6.f) return true; return false; }
bool UnterDach(const FHaus& H, FOrt P) { for (const FFlur& F : H.Flur) if (F.bDach && P.X > F.X0 && P.X < F.X1 && P.Y > F.Y0 && P.Y < F.Y1) return true; return false; }
bool Frei(const FHaus& H, FOrt P, float R) { for (const FKasten& K : H.Huelle) if (Stoesst(K, P, R)) return false; for (const FKasten& K : H.Hind) if (Stoesst(K, P, R)) return false; return true; }
bool AnTheke(const FHaus& H, FOrt P) { return H.bTheke && std::hypot(P.X - H.Kunde.X, P.Y - H.Kunde.Y) < 135.f; }
std::vector<laden::FPlatz> Plaetze(const FHaus& H, const FShop& S)
{
	std::vector<laden::FPlatz> Aus; if (!H.bBegehbar || S.Kind == EShop::Auto) return Aus;
	// Anzuege haengen frei, alles andere braucht eine Flaeche. Die Regale kommen zuerst, dann die Theke.
	for (size_t I = 0; I < S.Goods.size() && static_cast<int>(I) < H.Waren.N; ++I)
	{
		const FWare& W = H.Waren[static_cast<int>(I)]; const float A = W.Blick * 3.14159265f / 180.f, DX = std::cos(A), DY = std::sin(A); laden::FPlatz P; P.Gut = S.Goods[I]; P.X = W.X; P.Y = W.Y; P.Z = W.Z; P.Blick = W.Blick;
		float Weit = 55.f; while (Weit < 175.f && !Frei(H, {W.X + DX * Weit, W.Y + DY * Weit})) Weit += 5.f; // so nah heran, wie das Moebel es zulaesst
		P.Steh = {W.X + DX * Weit, W.Y + DY * Weit}; bool bTheke = static_cast<int>(I) >= H.Regal;
		// Liegt die Ware auf einer Theke statt im Regal, steht das Schild davor auf der Platte. Sonst steckte es im Marmor.
		for (const FKasten& K : H.Hind) bTheke = bTheke || (K.Z1 > 80.f && K.Z1 < 140.f && std::fabs(K.Z1 - W.Z) < 16.f && W.X > K.X0 && W.X < K.X1 && W.Y > K.Y0 && W.Y < K.Y1);
		P.SchildX = W.X + DX * (bTheke ? 15.f : 17.f); P.SchildY = W.Y + DY * (bTheke ? 15.f : 17.f); P.SchildZ = W.Z + (bTheke ? 4.6f : -5.f); Aus.push_back(P);
	}
	return Aus;
}

FWege::FWege(const FHaus& H)
{
	X0 = -H.Breit * .5f - 200.f; Y0 = -std::max(H.Vor, 200.f) - 200.f; NX = static_cast<int>((H.Breit + 400.f) / kRaster) + 1; NY = static_cast<int>((H.Tief + 100.f - Y0) / kRaster) + 1; Frei0.assign(static_cast<size_t>(NX) * static_cast<size_t>(NY), 0);
	for (int I = 0; I < NX * NY; ++I) Frei0[static_cast<size_t>(I)] = Frei(H, Ort(I), 32.f);
}
int FWege::Zelle(FOrt P) const { const int X = static_cast<int>(std::lround((P.X - X0) / kRaster)), Y = static_cast<int>(std::lround((P.Y - Y0) / kRaster)); return X < 0 || Y < 0 || X >= NX || Y >= NY ? -1 : X + Y * NX; }
int FWege::Naechste(FOrt P, float Such) const
{
	int Best = Zelle(P); if (Best >= 0 && Frei0[static_cast<size_t>(Best)]) return Best;
	Best = -1; float Klein = Such; const int R = static_cast<int>(Such / kRaster) + 1, CX = static_cast<int>(std::lround((P.X - X0) / kRaster)), CY = static_cast<int>(std::lround((P.Y - Y0) / kRaster));
	for (int Y = std::max(0, CY - R); Y <= std::min(NY - 1, CY + R); ++Y) for (int X = std::max(0, CX - R); X <= std::min(NX - 1, CX + R); ++X) if (Frei0[static_cast<size_t>(X + Y * NX)]) { const FOrt O = Ort(X + Y * NX); if (const float D = std::hypot(O.X - P.X, O.Y - P.Y); D < Klein) { Klein = D; Best = X + Y * NX; } }
	return Best;
}
void FWege::Fuelle(int Von)
{
	if (Ziel == Von) return;
	Ziel = Von; Weit.assign(Frei0.size(), -1); std::vector<int> Q; Q.reserve(Frei0.size()); Q.push_back(Von); Weit[static_cast<size_t>(Von)] = 0;
	for (size_t K = 0; K < Q.size(); ++K) { const int I = Q[K], X = I % NX; const auto Nimm = [&](int J, bool bGut) { if (bGut && Frei0[static_cast<size_t>(J)] && Weit[static_cast<size_t>(J)] < 0) { Weit[static_cast<size_t>(J)] = Weit[static_cast<size_t>(I)] + 1; Q.push_back(J); } }; Nimm(I + 1, X < NX - 1); Nimm(I - 1, X > 0); Nimm(I + NX, I + NX < NX * NY); Nimm(I - NX, I >= NX); }
}
bool FWege::Gerade(FOrt A, FOrt B) const { const float L = std::hypot(B.X - A.X, B.Y - A.Y); for (float T = 12.f; T < L; T += 12.f) if (!Offen({A.X + (B.X - A.X) * T / L, A.Y + (B.Y - A.Y) * T / L})) return false; return true; }
bool FWege::Kommt(FOrt Von, FOrt Nach, float Nah) { const int A = Naechste(Von, 60.f), B = Naechste(Nach, Nah); if (A < 0 || B < 0) return false; Fuelle(A); return Weit[static_cast<size_t>(B)] >= 0; }
std::vector<FOrt> ZumSitz(const FHaus& H, const FTun& T, FOrt Von)
{
	const auto Voran = [&T](float Grad, float Weit) { const float A = (T.Blick + Grad) * 3.14159265f / 180.f; return FOrt{T.X + std::cos(A) * Weit, T.Y + std::sin(A) * Weit}; };
	const FOrt Fuss = Voran(0.f, kVorSitz); FWege W(H);
	// Die letzten Schritte gehen von vorn oder von der Seite heran, an allem vorbei, was hoeher ist als ein Knie
	const auto Zu = [&](FOrt A) { for (int I = 0; I <= 10; ++I) { const float N = static_cast<float>(I) / 10.f; const FOrt P{A.X + (Fuss.X - A.X) * N, A.Y + (Fuss.Y - A.Y) * N}; for (const TStueck<FKasten>* L : {&H.Huelle, &H.Hind}) for (const FKasten& K : *L) if (Stoesst(K, P, 6.f) && !Stoesst(K, Fuss, 6.f)) return true; } return false; };
	FOrt Ab{}; float Best = 1e9f; for (int I = 0; I < W.NX * W.NY; ++I)
	{
		const FOrt P = W.Ort(I); const float D = std::hypot(P.X - Fuss.X, P.Y - Fuss.Y); if (D > 175.f || !W.Frei0[static_cast<size_t>(I)]) continue;
		const float Seit = std::abs(std::remainder(std::atan2(P.Y - T.Y, P.X - T.X) * 180.f / 3.14159265f - T.Blick, 360.f)), Wert = D + Seit * .4f + .15f * std::hypot(P.X - Von.X, P.Y - Von.Y); if (Seit > 100.f || Wert >= Best || Zu(P) || !W.Kommt(Von, P, 30.f)) continue; Best = Wert; Ab = P;
	}
	std::vector<FOrt> R; if (Best > 1e8f) return R;
	FOrt Ich = Von; for (int I = 0; I < 60 && std::hypot(Ab.X - Ich.X, Ab.Y - Ich.Y) > 12.f; ++I) { Ich = W.Schritt(Ich, Ab); R.push_back(Ich); }
	if (std::hypot(Ab.X - Ich.X, Ab.Y - Ich.Y) > 40.f) return {};
	R.push_back(Fuss); return R;
}
FOrt FWege::Schritt(FOrt Von, FOrt Nach)
{
	const int A = Naechste(Von, 120.f), B = Naechste(Nach, 150.f); if (A < 0 || B < 0) return Nach;
	Fuelle(B); if (Weit[static_cast<size_t>(A)] < 0) return Nach;
	int I = A; FOrt Best = Ort(A); if (Weit[static_cast<size_t>(A)] < 3) return Nach;
	for (int K = 0; K < 10 && Weit[static_cast<size_t>(I)] > 0; ++K)
	{
		const int X = I % NX, W = Weit[static_cast<size_t>(I)]; int J = -1; for (const int C : {X < NX - 1 ? I + 1 : -1, X > 0 ? I - 1 : -1, I + NX < NX * NY ? I + NX : -1, I >= NX ? I - NX : -1}) if (C >= 0 && Weit[static_cast<size_t>(C)] == W - 1) { J = C; break; }
		if (J < 0) break;
		I = J; if (!Gerade(Ort(A), Ort(I))) break;
		Best = Ort(I);
	}
	return Best;
}
}
