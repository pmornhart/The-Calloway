// Jede Aufgabe jeder Mission ist erklaert: nicht leer, nicht zu lang, mit Ort und nur mit Tasten, die das Spiel kennt.
#include "CallowayAnleitung.h"
#include "CallowayCore.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#define PRUEFE(x) do { ++GChecks; if (!(x)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
using namespace calloway;
static int GChecks = 0;
static size_t GLang = 0;
static void Eine(const FMission& M)
{
	static const std::set<std::string> Tasten = {"{tun}", "{wagen}", "{zielen}", "{schuss}", "{deckung}", "{ducken}"}; int Ort = -1;
	for (const FStep& S : M.Steps)
	{
		if (S.Location >= 0) Ort = S.Location;
		for (int Lage = 0; Lage < 4; ++Lage)
		{
			const std::string T = anleitung::Text(S, Ort, S.Amount, (Lage & 1) != 0, (Lage & 2) != 0); if (S.Kind == EStep::Film || S.Kind == EStep::Free) { PRUEFE(T.empty()); continue; }
			PRUEFE(T.size() > 30 && T.size() < 260); PRUEFE(T.back() == '.'); GLang = std::max(GLang, T.size());
			for (size_t P = T.find('{'); P != std::string::npos; P = T.find('{', P + 1)) { const size_t E = T.find('}', P); PRUEFE(E != std::string::npos && Tasten.count(T.substr(P, E - P + 1)) == 1); }
			if (S.Kind == EStep::Goto || S.Kind == EStep::Race || S.Kind == EStep::Ride) PRUEFE(Ort >= 0 && T.find(Locations()[static_cast<size_t>(Ort)].Name) != std::string::npos);
			if (S.Kind == EStep::Talk || S.Kind == EStep::Ride) PRUEFE(!S.Who.empty() && T.find(S.Who) != std::string::npos);
		}
	}
}
int main()
{
	for (const FMission& M : Missions()) Eine(M);
	for (const FMission& M : Jobs()) Eine(M);
	std::printf("OK (anleitung): %d Pruefungen, laengste Erklaerung %zu Zeichen\n", GChecks, GLang); return 0;
}
