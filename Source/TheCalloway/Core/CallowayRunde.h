// Zusammensitzen: Wer sich zu jemandem setzt, redet auch mit ihm. Was gerade dran ist und was der Hinweis sagt. Ohne Unreal und ohne Wissen ueber den Raum, geprueft in Tests/core_test.cpp (runde).
#pragma once
#include "CallowayCore.h"
#include <algorithm>
#include <string>
#include <vector>

namespace calloway::runde
{
using FLeute = std::vector<std::string>;
/** So viele Sekunden sitzt man still beieinander, dann faengt das naechste Gespraech von selbst an. */
constexpr float kBisGespraech = 4.f;
/** Allein: keiner da. Spricht: Saetze des Schritts laufen noch. Gleich: Wer am Tisch sitzt, will als Naechstes reden. Still: Es ist alles gesagt, man sitzt nur zusammen. */
enum class ELage { Allein, Spricht, Gleich, Still };

inline bool Sitzt(const FGame& G) { return G.Step().Kind == EStep::Sit; }
inline bool Dabei(const FLeute& Da, const std::string& Wer) { return !Wer.empty() && std::find(Da.begin(), Da.end(), Wer) != Da.end(); }
/** Wer gleich nach dem Hinsetzen redet, sonst leer. Schritte, die gerade nicht gelten, zaehlen nicht. */
inline std::string Naechster(const FGame& G)
{
	if (!Sitzt(G)) return "";
	const std::vector<FStep>& S = G.Mission().Steps; for (size_t I = static_cast<size_t>(G.StepIndex) + 1; I < S.size(); ++I) if (G.Holds(S[I].Cond)) return S[I].Kind == EStep::Talk ? S[I].Who : "";
	return "";
}
/** Draussen: Nennt der Auftrag den Naechsten schon beim Namen ("Setz dich zu Noor"), wartet er bereits dort. */
inline std::string Wartet(const FGame& G)
{
	const std::string N = Naechster(G); const std::string& Ziel = G.Step().Goal; for (size_t A = 0; A < N.size();) { const size_t E = std::min(N.find(' ', A), N.size()); if (E - A >= 4 && Ziel.find(N.substr(A, E - A)) != std::string::npos) return N; A = E + 1; } return "";
}
/** Unterwegs: Wer am Ziel gleich angesprochen wird, steht dort schon, bevor man ihn sehen kann. Mara nicht, sie ist im Reiher hinter ihrem Tresen. */
inline std::string Voraus(const FGame& G)
{
	const EStep K = G.Step().Kind; if (K != EStep::Ride && K != EStep::Goto && K != EStep::Race) return "";
	const std::vector<FStep>& S = G.Mission().Steps;
	for (size_t I = static_cast<size_t>(G.StepIndex) + 1; I < S.size(); ++I)
		if (G.Holds(S[I].Cond)) return S[I].Kind == EStep::Talk && (S[I].Who != "Mara Voss" || G.InPast()) ? S[I].Who : "";
	return "";
}
/** Wer mitgefahren ist, bleibt dabei, solange er hier mitredet oder gleich wieder mitfaehrt. In Auftraegen auch, waehrend Lucian dazwischen etwas erledigt. */
inline bool Begleitet(const FGame& G, const std::string& Wer)
{
	const std::vector<FStep>& S = G.Mission().Steps;
	for (size_t I = static_cast<size_t>(G.StepIndex); I < S.size(); ++I)
	{
		if (!G.Holds(S[I].Cond)) continue;
		const EStep K = S[I].Kind; if (K == EStep::Ride) return S[I].Who == Wer;
		if (G.Mission().Kind != 0 && (K == EStep::Chase || K == EStep::Collect || K == EStep::Fight || K == EStep::Defend)) continue;
		if (K != EStep::Talk && K != EStep::Call) return false;
		for (const FLine& L : S[I].Lines) if (L.Who == Wer) return true;
	}
	return false;
}
/** Da: alle, die gerade bei ihm sind, ohne Lucian. bSaetze: Es laeuft noch ein Satz oder es kommt noch einer. */
inline ELage Lage(const FGame& G, const FLeute& Da, bool bSaetze) { return bSaetze ? ELage::Spricht : Dabei(Da, Naechster(G)) ? ELage::Gleich : Da.empty() ? ELage::Allein : ELage::Still; }
/** Hinweis vor dem Hinsetzen, ohne die Taste. */
inline std::string Einladung(const FGame& G, const FLeute& Da)
{
	if (const std::string N = Naechster(G); Dabei(Da, N)) return "Zu " + N + " setzen";
	return Da.empty() ? "Hinsetzen" : Da.size() == 1 ? "Zu " + Da[0] + " setzen" : Da.size() == 2 ? "Zu " + Da[0] + " und " + Da[1] + " setzen" : "Zu den anderen setzen";
}
/** Hinweis im Sitzen: Vorweg steht vor der Taste, Tut dahinter. */
struct FHinweis { std::string Vorweg, Tut; };
inline FHinweis ImSitzen(const FGame& G, ELage L)
{
	switch (L)
	{
	case ELage::Spricht: return {"", "Weiter"};
	case ELage::Gleich: return {"", "Mit " + Naechster(G) + " sprechen"};
	case ELage::Still: return {"Eine Weile zusammensitzen.  ", "Aufstehen"};
	default: return {"Kurz durchatmen.  ", "Aufstehen"};
	}
}
}
