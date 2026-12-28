// Boden der Stadt: Platte, Bloecke mit Bordstein, Strassen, Kaimauern und Gleise, dazu das Gelaende rings herum und alle Autobahnen. Gerechnet wird in Core/CallowayNetz.h, CallowayLand.h und CallowayRing.h.
#include "CallowayCity.h"
#include "CallowayInstance.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayBruecke.h"
#include "Core/CallowayFluss.h"
#include "Core/CallowayLand.h"
#include "Core/CallowayNetz.h"
#include "Core/CallowayRing.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include <map>

/** Ende einer Strasse an einer Kreuzung */
struct FCrossArm { FVector L, R, V; bool bStone = false; double Turn = 0.; };

namespace
{
	FVector Spot(const calloway::FPoint& P, double Z) { return FVector(P.X * 100.0, P.Y * 100.0, Z); }
	/** Stuecke von 320 Metern, damit nur gezeichnet wird, was man sieht. */
	constexpr int32 SheetsX = 17, SheetsY = 16;
	int32 SheetAt(const calloway::FPoint& P) { return FMath::Clamp(FMath::FloorToInt32(P.X / 320.f + SheetsX * .5f), 0, SheetsX - 1) + FMath::Clamp(FMath::FloorToInt32(P.Y / 320.f + SheetsY * .5f), 0, SheetsY - 1) * SheetsX; }
}

void ACallowayCity::Slope(UPrimitiveComponent* Part) { if (Part) Part->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore); }
void ACallowayCity::BuildShore()
{
	namespace Ne = calloway::netz; BuildGround(); const FVector Up(0, 0, 1);
	// Alle Stuecke eines Stoffs teilen sich dasselbe Material, dann aendern Wetter und Uhrzeit es nur einmal
	const auto Build = [this](TArray<FPanels>& Sheets, const TCHAR* Material, bool bSolid, bool bShadow = false) { UMaterialInstanceDynamic* Shared = nullptr; for (FPanels& Sheet : Sheets) if (Sheet.Points.Num() > 0) { Finish(Sheet, Material, bSolid, bShadow); if (Shared) PanelMeshes.Last()->SetMaterial(0, Shared); else Shared = Mood(PanelMeshes.Last()); } };
	// Fertige Dreiecke mit Blick nach oben
	const auto Lay = [&Up](FPanels& To, const std::vector<calloway::FPoint>& P, const std::vector<int>& Corners, double Z)
	{
		const int32 First = To.Points.Num(); for (const calloway::FPoint& Q : P) { To.Points.Add(Spot(Q, Z)); To.Normals.Add(Up); To.Uv.Add(FVector2D(Q.X, Q.Y)); To.Info.Add(FVector2D(0, 0)); To.Size.Add(FVector2D(1, 1)); To.Tint.Add(FColor::White); }
		for (size_t I = 0; I + 2 < Corners.size(); I += 3)
		{
			const calloway::FPoint A = P[static_cast<size_t>(Corners[I])], B = P[static_cast<size_t>(Corners[I + 1])], C = P[static_cast<size_t>(Corners[I + 2])]; const bool bTurn = (B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X) > 0.f;
			To.Corners.Append({First + Corners[I], First + Corners[bTurn ? I + 2 : I + 1], First + Corners[bTurn ? I + 1 : I + 2]});
		}
	};
	TArray<FPanels> Plate; Plate.SetNum(1); Lay(Plate[0], Ne::Platte().P, Ne::Platte().Ecken, 0.0); Build(Plate, TEXT("M_NasserAsphalt"), true);
	// Bloecke: Gehweg und Rasen eine Bordsteinhoehe ueber der Strasse, ringsum der Bordstein
	TArray<FPanels> Roads; Roads.SetNum(SheetsX * SheetsY); TArray<FPanels> Walks, Lawns, Kerbs; Walks.SetNum(SheetsX * SheetsY); Lawns.SetNum(SheetsX * SheetsY); Kerbs.SetNum(SheetsX * SheetsY);
	const double High = Ne::kBordstein * 100.0; const std::vector<Ne::FBoden>& Belag = Ne::Belag(); const std::vector<Ne::FBlock>& Blocks = Ne::Bloecke();
	for (size_t I = 0; I < Blocks.size() && I * 2 + 1 < Belag.size(); ++I)
	{
		const int32 Sheet = SheetAt(Blocks[I].Ringe[0][0]); Lay(Walks[Sheet], Belag[I * 2].P, Belag[I * 2].Ecken, High); Lay(Lawns[Sheet], Belag[I * 2 + 1].P, Belag[I * 2 + 1].Ecken, High);
		for (const std::vector<calloway::FPoint>& Ring : Blocks[I].Ringe)
		{
			float Area2 = 0.f; for (size_t K = 0; K < Ring.size(); ++K) { const calloway::FPoint A = Ring[K], B = Ring[(K + 1) % Ring.size()]; Area2 += A.X * B.Y - B.X * A.Y; }
			const double Side = (Area2 > 0.f ? 1. : -1.) * (&Ring == &Blocks[I].Ringe[0] ? 1. : -1.); // weg vom Block
			for (size_t K = 0; K < Ring.size(); ++K)
			{
				const FVector A = Spot(Ring[K], 0), B = Spot(Ring[(K + 1) % Ring.size()], 0), Dir = (B - A).GetSafeNormal2D(); if (FVector::Dist2D(A, B) < 1.) continue; const FVector Out = FVector(Dir.Y, -Dir.X, 0) * Side, Top = Up * (High + .6);
				Quad(Kerbs[Sheet], A - Up * 6., B - Up * 6., B + Top, A + Top, Out); Quad(Kerbs[Sheet], A + Top, B + Top, B - Out * 15. + Top, A - Out * 15. + Top, Up);
			}
			// Rinne aus Kopfsteinen: folgt dem Bordstein um jede Ecke und laeuft nie quer ueber die Fahrbahn. Nur dort, wo daneben wirklich gefahren wird.
			const int32 Many = static_cast<int32>(Ring.size()); if (Many < 3) continue; TArray<FVector> Rim; Rim.SetNum(Many);
			const auto Away = [&](int32 K) { const FVector D = (Spot(Ring[static_cast<size_t>((K + 1) % Many)], 0) - Spot(Ring[static_cast<size_t>(K)], 0)).GetSafeNormal2D(); return FVector(D.Y, -D.X, 0) * Side; };
			for (int32 K = 0; K < Many; ++K) { const FVector N0 = Away((K + Many - 1) % Many), N1 = Away(K); const FVector Sum = N0 + N1; const double Len = Sum.SizeSquared2D(); Rim[K] = Spot(Ring[static_cast<size_t>(K)], 1.7) + (Len < .5 ? N1 : Sum * (2. / Len)) * 45.; }
			double Run = 0.;
			for (int32 K = 0; K < Many; ++K)
			{
				const int32 J = (K + 1) % Many; const FVector A = Spot(Ring[static_cast<size_t>(K)], 1.7), B = Spot(Ring[static_cast<size_t>(J)], 1.7); const double Long = FVector::Dist2D(A, B) * .01; const FVector N = Away(K); if (Long < .01) continue;
				const FVector Test = (A + B) * .5 + N * 60.; const double From = Run; Run += Long; if (!Ne::AufFahrbahn({static_cast<float>(Test.X * .01), static_cast<float>(Test.Y * .01)}, .1f)) continue;
				FPanels& To = Roads[Sheet]; Quad(To, A, B, Rim[J], Rim[K], Up); const int32 First = To.Points.Num() - 4; const FVector D = (B - A).GetSafeNormal2D(); const FColor Way(static_cast<uint8>(FMath::RoundToInt(D.X * 127. + 128.)), static_cast<uint8>(FMath::RoundToInt(D.Y * 127. + 128.)), 0);
				for (int32 V = 0; V < 4; ++V) { To.Uv[First + V] = FVector2D(V == 0 || V == 3 ? From : Run, V < 2 ? 0. : .45); To.Info[First + V] = FVector2D(.2, 1.); To.Size[First + V] = FVector2D(0., -1.); To.Tint[First + V] = Way; }
			}
		}
	}
	Build(Walks, TEXT("M_Gehweg"), true); Build(Lawns, TEXT("M_Rasen"), true); Build(Kerbs, TEXT("M_Stein"), true);
	// Strassen: Streifen mit eigenen Koordinaten laengs und quer. Auf den Kreuzungen bleibt der Asphalt der Platte frei.
	const std::vector<Ne::FStrasse>& Streets = Ne::Strassen();
	for (size_t G0 = 0; G0 < Streets.size(); ++G0)
	{
		const Ne::FStrasse& G = Streets[G0]; const auto Corner = [&](int32 Knot) { const std::vector<int>& Arms = Ne::Knoten()[static_cast<size_t>(Knot)].Arme; for (size_t A = 0; A < Arms.size(); ++A) if (Arms[A] == static_cast<int>(G0)) return calloway::fluss::Ecke(Knot, static_cast<int>(A)); return 0.f; };
		const float S0 = FMath::Max(0.f, Corner(G.A)), S1 = G.Lang() - FMath::Max(0.f, Corner(G.B)); if (S1 < S0 + .5f) continue;
		std::vector<float> Cuts{S0}; for (const float S : G.S) if (S > S0 + .2f && S < S1 - .2f) Cuts.push_back(S); Cuts.push_back(S1);
		const bool bStone = Cobbled(static_cast<int32>(G0)); const float Kind = G.Klasse == Ne::EKlasse::Treppe ? 2.f : bStone ? 1.f : G.Rang >= 5 ? 4.f : G.Rang >= 3 ? 3.f : 0.f; FPanels& To = Roads[SheetAt(Ne::Bei(G, (S0 + S1) * .5f).P)];
		// Von weit weg malt das Material den Schein der Laternen: die wievielte hier steht und auf welcher Seite (wie in BeginPlay)
		const bool bLit = Kind < 1.5f || Kind > 2.5f; const float Side = !bLit || G.Lang() < 14.f ? -1.f : G.Klasse == Ne::EKlasse::Boulevard ? 2.f : G0 % 2 == 0 ? 0.f : 1.f, Rows = static_cast<float>(FMath::Max(1, FMath::RoundToInt((G.Lang() - 12.f) / (G.Rang < 2 ? 34.f : 27.f))));
		FVector Old[2] = {FVector::ZeroVector, FVector::ZeroVector}; FColor OldWay = FColor::White; for (size_t I = 0; I < Cuts.size(); ++I)
		{
			const float S = Cuts[I]; const Ne::FStelle M = Ne::Bei(G, S), V0 = Ne::Bei(G, FMath::Max(0.f, S - .5f)), V1 = Ne::Bei(G, FMath::Min(G.Lang(), S + .5f)); const FVector V = FVector(V0.V.X + V1.V.X, V0.V.Y + V1.V.Y, 0).GetSafeNormal2D(), Right = FVector(-V.Y, V.X, 0) * (G.Halb * 100.);
			const FVector L = Spot(M.P, 1.5) - Right, R = Spot(M.P, 1.5) + Right; const FColor Way(static_cast<uint8>(FMath::RoundToInt((V.X * .5 + .5) * 255.)), static_cast<uint8>(FMath::RoundToInt((V.Y * .5 + .5) * 255.)), 0); if (I > 0)
			{
				Quad(To, Old[0], Old[1], R, L, Up); const int32 K = To.Points.Num() - 4; const float Long[4] = {Cuts[I - 1], Cuts[I - 1], S, S}, Across[4] = {-G.Halb, G.Halb, G.Halb, -G.Halb};
				for (int32 J = 0; J < 4; ++J) { To.Uv[K + J] = FVector2D(Long[J], Across[J]); To.Info[K + J] = FVector2D(G.Halb, Kind); To.Size[K + J] = FVector2D((Long[J] - 6.f) * Rows / FMath::Max(G.Lang() - 12.f, 1.f), Side); To.Tint[K + J] = J < 2 ? OldWay : Way; }
			}
			Old[0] = L; Old[1] = R; OldWay = Way;
		}
	}
	// Kreuzungen im Pflasterviertel sind auch gepflastert. Wo Pflaster an Asphalt stoesst, liegt ein Band aus Granit dazwischen.
	TArray<FPanels> Bands; Bands.SetNum(1); const std::vector<Ne::FKnoten>& Nodes = Ne::Knoten();
	for (size_t K0 = 0; K0 < Nodes.size(); ++K0)
	{
		TArray<FCrossArm> Arms; int32 Stones = 0;
		for (size_t A = 0; A < Nodes[K0].Arme.size(); ++A)
		{
			const Ne::FStrasse& G = Streets[static_cast<size_t>(Nodes[K0].Arme[A])]; if (G.Klasse == Ne::EKlasse::Treppe) continue;
			const float S = FMath::Clamp(calloway::fluss::Ecke(static_cast<int>(K0), static_cast<int>(A)), 0.f, G.Lang()); const bool bFrom = G.A == static_cast<int>(K0); const Ne::FStelle M = Ne::Bei(G, bFrom ? S : G.Lang() - S);
			FCrossArm X; X.V = FVector(M.V.X, M.V.Y, 0) * (bFrom ? 1. : -1.); const FVector Right = FVector(-X.V.Y, X.V.X, 0) * (G.Halb * 100.); X.L = Spot(M.P, 1.5) - Right; X.R = Spot(M.P, 1.5) + Right; X.bStone = Cobbled(Nodes[K0].Arme[A]); X.Turn = FMath::Atan2(X.V.Y, X.V.X); Stones += X.bStone ? 1 : 0; Arms.Add(X);
		}
		if (Arms.Num() < 2 || Stones == 0) continue;
		const bool bStone = Stones * 2 >= Arms.Num(); const FVector Mid = Spot(Nodes[K0].P, 1.5); Arms.Sort([](const FCrossArm& A, const FCrossArm& B) { return A.Turn < B.Turn; });
		for (const FCrossArm& X : Arms) if (X.bStone != bStone) Quad(Bands[0], X.L - X.V * 14. + Up * .4, X.R - X.V * 14. + Up * .4, X.R + X.V * 14. + Up * .4, X.L + X.V * 14. + Up * .4, Up);
		if (!bStone) continue;
		// Faecher um die Mitte: durch die Enden aller Arme. Was ueber die Ecken hinausragt, liegt unter dem hoeheren Gehweg.
		FPanels& To = Roads[SheetAt(Nodes[K0].P)];
		const auto Fan = [&](const FVector& A, const FVector& B)
		{
			if (FVector::Dist2D(A, B) < 1. || FVector::CrossProduct(A - Mid, B - Mid).Z <= 0.) return; Quad(To, Mid, A, (A + B) * .5, B, Up); const int32 K = To.Points.Num() - 4;
			for (int32 J = 0; J < 4; ++J) { const FVector& P = To.Points[K + J]; To.Uv[K + J] = FVector2D((P.X - Mid.X) * .01, (P.Y - Mid.Y) * .01); To.Info[K + J] = FVector2D(60., 1.); To.Size[K + J] = FVector2D(0., -1.); To.Tint[K + J] = FColor(255, 128, 0); }
		};
		for (int32 I = 0; I < Arms.Num(); ++I) { const FCrossArm &X = Arms[I], &N = Arms[(I + 1) % Arms.Num()]; Fan(X.L, X.R); Fan(X.R, N.L); }
	}
	Build(Roads, TEXT("M_Strasse"), false); Build(Bands, TEXT("M_Stein"), false);
	// Rand der Platte: Wo das Gelaende daneben tiefer liegt, sieht man eine Mauer und keinen Spalt
	TArray<FPanels> Skirts; Skirts.SetNum(1); std::map<std::pair<int, int>, int> Uses; const Ne::FBoden& Base = Ne::Platte(); const auto Key = [](int A, int B) { return std::make_pair(std::min(A, B), std::max(A, B)); };
	for (size_t I = 0; I + 2 < Base.Ecken.size(); I += 3) for (size_t K = 0; K < 3; ++K) ++Uses[Key(Base.Ecken[I + K], Base.Ecken[I + (K + 1) % 3])];
	for (size_t I = 0; I + 2 < Base.Ecken.size(); I += 3) for (size_t K = 0; K < 3; ++K)
	{
		const int IA = Base.Ecken[I + K], IB = Base.Ecken[I + (K + 1) % 3]; if (Uses[Key(IA, IB)] != 1) continue;
		const calloway::FPoint PA = Base.P[static_cast<size_t>(IA)], PB = Base.P[static_cast<size_t>(IB)], PC = Base.P[static_cast<size_t>(Base.Ecken[I + (K + 2) % 3])]; const FVector A = Spot(PA, 0), B = Spot(PB, 0), Dir = (B - A).GetSafeNormal2D(); FVector Out(Dir.Y, -Dir.X, 0); if (FVector::Dist2D(A, B) < 2.) continue;
		if (FVector::DotProduct(Out, Spot(PC, 0) - A) > 0.) Out = -Out;
		const calloway::FPoint Next{(PA.X + PB.X) * .5f + static_cast<float>(Out.X) * .5f, (PA.Y + PB.Y) * .5f + static_cast<float>(Out.Y) * .5f}; if (Ne::AufPlatte(Next) || calloway::wasser::ImWasser(Next)) continue;
		Quad(Skirts[0], B, A, A - Up * 300., B - Up * 300., Out);
	}
	Build(Skirts, TEXT("M_Stein"), true);
	// Mauern am Hafen und an den Kanaelen, bis auf den Grund
	TArray<FPanels> Quays; Quays.SetNum(1); const auto Wall = [&](const std::vector<calloway::FPoint>& Ring, bool bSea)
	{
		for (size_t I = 0; I < Ring.size(); ++I)
		{
			if (bSea && !Ne::Kai(static_cast<int>(I))) continue;
			const calloway::FPoint P = Ring[I], Q = Ring[(I + 1) % Ring.size()]; const FVector A = Spot(P, 0), B = Spot(Q, 0), Dir = (B - A).GetSafeNormal2D(), Out(Dir.Y, -Dir.X, 0); if (FVector::Dist2D(A, B) < 2.) continue;
			const auto Wet = [&](double K) { return calloway::wasser::ImWasser({(P.X + Q.X) * .5f + static_cast<float>(Out.X * K), (P.Y + Q.Y) * .5f + static_cast<float>(Out.Y * K)}); }; const bool bOut = Wet(.5), bIn = Wet(-.5); if (bOut == bIn) continue;
			Quad(Quays[0], B, A, A - Up * 900., B - Up * 900., bOut ? Out : -Out);
		}
	};
	Wall(calloway::Kueste(), true); for (const std::vector<calloway::FPoint>& Ring : Ne::Kanaele()) Wall(Ring, false);
	Build(Quays, TEXT("M_Stein"), true, true);
	BuildYard();
	BuildRim();
}
/** Gleisfeld am Bahnhof: Schotter, Schienen, abgestellte Zuege, Masten, Signale und Flutlicht. Wo was steht, rechnet Core/CallowayNetz.cpp. */
void ACallowayCity::BuildYard()
{
	namespace Ne = calloway::netz; const FVector Up(0, 0, 1); if (Ne::Gleisstuecke().empty()) return;
	const auto Part = [this](const TCHAR* Material, bool bShadow, int32 Far) { UInstancedStaticMeshComponent* C = Batch(TEXT("Cube"), Material, false, bShadow); C->SetCullDistances(Far * 4 / 5, Far); return C; };
	UInstancedStaticMeshComponent *Rail = Part(TEXT("M_Metall"), false, 50000), *Tie = Part(TEXT("M_Holz"), false, 12000), *Steel = Part(TEXT("M_Geruest"), true, 60000), *Dark = Part(TEXT("M_Gummi"), false, 26000), *Red = Part(TEXT("M_Rot"), false, 26000), *Lamp = Part(TEXT("M_Laternenlicht"), false, 90000);
	UInstancedStaticMeshComponent* Lights0[] = {Part(TEXT("M_Ampelrot"), false, 60000), Part(TEXT("M_Ampelgruen"), false, 60000), Part(TEXT("M_Ampelgelb"), false, 60000)};
	UInstancedStaticMeshComponent* Block = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Block->SetVisibility(false); // unsichtbar, man faehrt dagegen
	TArray<FPanels> Gravel; Gravel.SetNum(1);
	for (const Ne::FGleisstueck& G : Ne::Gleisstuecke())
	{
		const FTransform At(FRotator(0, G.Dreh, 0), Spot(G.P, 0)); const double Half = G.Lang * 50. + 3., Side = Ne::kGleisAbstand * 50. + 4.;
		Quad(Gravel[0], At.TransformPosition(FVector(-Half, -Side, 4)), At.TransformPosition(FVector(Half, -Side, 4)), At.TransformPosition(FVector(Half, Side, 4)), At.TransformPosition(FVector(-Half, Side, 4)), Up); if (!G.bSchiene) continue;
		for (const double F : {-72., 72.}) Rail->AddInstance(FTransform(At.GetRotation(), At.TransformPosition(FVector(0, F, 14)), FVector(G.Lang + .03, .07, .14)));
		for (int32 T = 0; T < 5; ++T) Tie->AddInstance(FTransform(At.GetRotation(), At.TransformPosition(FVector((T - 2) * G.Lang * 20., 0, 5)), FVector(.24, 2.5, .06)));
	}
	Finish(Gravel[0], TEXT("M_Schotter"), false, false);
	TArray<FTransform> Coaches, Boxes[3];
	for (const Ne::FBahngut& B : Ne::Bahngut())
	{
		const FTransform At(FRotator(0, B.Dreh, 0), Spot(B.P, 0)); const auto Put = [&At](UInstancedStaticMeshComponent* To, const FVector& Mid, const FVector& Meters) { To->AddInstance(FTransform(At.GetRotation(), At.TransformPosition(Mid), Meters)); };
		switch (B.Art)
		{
		case Ne::EBahngut::Reisewagen: // SM_Zug: Nullpunkt ist die Bahnsteigkante, 82 cm ueber der Schiene, der Wagen liegt daneben
			Coaches.Add(FTransform(At.GetRotation(), At.TransformPosition(FVector(0, -145, 103)))); Put(Block, FVector(0, 0, 200), FVector(Ne::kWagenLang, 2.9, 4.)); break;
		case Ne::EBahngut::Flachwagen:
			Put(Dark, FVector(0, 0, 104), FVector(17.6, 2.6, .28)); for (const double F : {-127., 127.}) Put(Steel, FVector(0, F, 100), FVector(17.7, .10, .42)); Put(Block, FVector(0, 0, 200), FVector(Ne::kWagenLang, 2.7, 4.));
			for (const double X : {-660., 660.}) { Put(Dark, FVector(X, 0, 62), FVector(2.5, 1.9, .34)); for (const double W : {-90., 90.}) for (const double F : {-72., 72.}) Put(Steel, FVector(X + W, F, 62), FVector(.78, .13, .78)); }
			for (const double X : {-890., 890.}) Put(Dark, FVector(X, 0, 104), FVector(.5, .3, .26));
			for (int32 I = 0; I < 2; ++I) if (B.Farbe != 3 || I == 0) Boxes[(B.Farbe + I * 2) % 3].Add(FTransform(FRotator(0, B.Dreh + (I == 0 ? 0.f : 180.f), 0), At.TransformPosition(FVector(I == 0 ? -430. : 430., 0, 119)))); break;
		case Ne::EBahngut::Fahrmast: // Querjoch ueber die Nachbargleise
			Put(Steel, FVector(0, 0, 400), FVector(.32, .32, 8.)); Put(Steel, FVector(0, 0, 745), FVector(.16, 13.4, .16)); Put(Steel, FVector(0, 0, 690), FVector(.10, 13.4, .10)); for (int32 I = -6; I <= 6; ++I) Put(Steel, FVector(0, I * 105., 717), FVector(.06, .06, .5));
			for (const double F : {-460., 460.}) Put(Steel, FVector(0, F, 640), FVector(.05, .05, 1.)); Put(Block, FVector(0, 0, 150), FVector(.4, .4, 3.)); break;
		case Ne::EBahngut::Lichtmast:
			Put(Steel, FVector(0, 0, 700), FVector(.30, .30, 14.)); Put(Steel, FVector(0, 0, 1400), FVector(.20, 3.0, .16)); for (const double F : {-120., -40., 40., 120.}) { Put(Steel, FVector(0, F, 1385), FVector(.50, .62, .20)); Put(Lamp, FVector(0, F, 1373), FVector(.40, .52, .05)); }
			Put(Block, FVector(0, 0, 150), FVector(.4, .4, 3.)); Spots.Add({At.TransformPosition(FVector(0, 0, 1330)), FLinearColor(1.f, .84f, .62f), 1900.f, 4200.f}); break;
		case Ne::EBahngut::Signal:
			Put(Steel, FVector(0, 0, 190), FVector(.12, .12, 3.8)); Put(Dark, FVector(0, 0, 400), FVector(.18, .46, 1.0)); for (const double X : {-10., 10.}) Put(Lights0[B.Farbe % 3], FVector(X, 0, B.Farbe == 0 ? 425. : 378.), FVector(.04, .20, .20)); Put(Block, FVector(0, 0, 150), FVector(.3, .3, 3.)); break;
		default:
			Put(Red, FVector(0, 0, 105), FVector(.25, 2.4, .34)); for (const double F : {-72., 72.}) Put(Steel, FVector(0, F, 55), FVector(.20, .20, 1.0)); Put(Block, FVector(0, 0, 70), FVector(.4, 2.4, 1.4)); break;
		}
	}
	Swarm(TEXT("SM_Zug"), Coaches, 60000.f, true); const TCHAR* Models[] = {TEXT("SM_Container_Rot"), TEXT("SM_Container_Blau"), TEXT("SM_Container_Gruen")}; for (int32 I = 0; I < 3; ++I) Swarm(Models[I], Boxes[I], 60000.f, true);
}
void ACallowayCity::BuildLand()
{
	namespace La = calloway::land; const La::FGitter& G = La::Gitter(); constexpr int32 Wide = 32; UMaterialInstanceDynamic* Shared = nullptr;
	for (int32 CY = 0; CY * Wide < G.NY; ++CY) for (int32 CX = 0; CX * Wide < G.NX; ++CX)
	{
		FPanels Sheet; TArray<int32> Known; Known.Init(-1, (Wide + 1) * (Wide + 1));
		const auto Corner = [&](int32 X, int32 Y)
		{
			int32& Nr = Known[X + Y * (Wide + 1)]; if (Nr >= 0) return Nr; const int32 I = CX * Wide + X, J = CY * Wide + Y; const double Z = G.Bei(I, J) * 100.; Nr = Sheet.Points.Num();
			Sheet.Points.Add(FVector((G.X0 + I * La::kZelle) * 100.0, (G.Y0 + J * La::kZelle) * 100.0, Z)); Sheet.Normals.Add(FVector((G.Bei(I - 1, J) - G.Bei(I + 1, J)) / (2.f * La::kZelle), (G.Bei(I, J - 1) - G.Bei(I, J + 1)) / (2.f * La::kZelle), 1.f).GetSafeNormal());
			Sheet.Uv.Add(FVector2D(I, J)); Sheet.Info.Add(FVector2D(0, 0)); Sheet.Size.Add(FVector2D(1, 1)); Sheet.Tint.Add(FColor::White); return Nr;
		};
		for (int32 Y = 0; Y < Wide; ++Y) for (int32 X = 0; X < Wide; ++X) if (La::Zeigt(CX * Wide + X, CY * Wide + Y)) { const int32 A = Corner(X, Y), B = Corner(X + 1, Y), C = Corner(X + 1, Y + 1), D = Corner(X, Y + 1); Sheet.Corners.Append({A, C, B, A, D, C}); }
		if (Sheet.Corners.Num() == 0) continue;
		Finish(Sheet, TEXT("M_Gelaende"), true); Slope(PanelMeshes.Last()); if (Shared) PanelMeshes.Last()->SetMaterial(0, Shared); else Shared = Mood(PanelMeshes.Last());
	}
	for (const calloway::FTeil& T : La::Bauten()) Pieces.Add(T); for (const calloway::FTeil& T : calloway::netz::Sockel()) Pieces.Add(T);
	TArray<FTransform> Seats; for (const La::FAussichtsbank& B : La::Baenke()) { float High = 0.f; La::Boden(B.Ort, High); Seats.Add(FTransform(FRotator(0, B.Blick, 0), Spot(B.Ort, High * 100.))); }
	Swarm(TEXT("SM_Bank"), Seats, 12000.f, true);
	// Ein warmes Licht vor jeder Haustuer
	for (const La::FHaus& H : La::Haeuser()) { const float A = FMath::DegreesToRadians(H.Dreh), Way = H.D * .5f + 1.6f; Spots.Add({Spot({H.Ort.X + FMath::Sin(A) * Way, H.Ort.Y - FMath::Cos(A) * Way}, H.Hoch * 100. + 270.), FLinearColor(1.f, .64f, .34f), 160.f, 1500.f}); }
	const calloway::FPoint Fire = La::kFeuer; float High = 0.f; La::Boden(Fire, High); Spots.Add({Spot(Fire, High * 100. + 2400.), FLinearColor(1.f, .9f, .7f), 3000.f, 9000.f});
}
void ACallowayCity::BuildRing(UInstancedStaticMeshComponent* Solid)
{
	namespace Ri = calloway::ring; struct FNet { Ri::ENetz Kind; const TCHAR* Material; bool bSolid; };
	for (const FNet& N : {FNet{Ri::ENetz::Fahrbahn, TEXT("M_Ringbahn"), true}, FNet{Ri::ENetz::Beton, TEXT("M_Beton"), true}, FNet{Ri::ENetz::Glas, TEXT("M_DunklesGlas"), false}, FNet{Ri::ENetz::Planke, TEXT("M_Metall"), false}})
	{
		UMaterialInstanceDynamic* Shared = nullptr; for (const Ri::FNetz& Part : Ri::Netz(N.Kind))
		{
			FPanels Net; for (const calloway::FFlaeche& F : Part.Flaechen) Area(Net, F); if (Net.Points.Num() == 0) continue;
			Finish(Net, N.Material, N.bSolid, N.Kind != Ri::ENetz::Glas); if (N.bSolid) Slope(PanelMeshes.Last()); if (Shared) PanelMeshes.Last()->SetMaterial(0, Shared); else Shared = Mood(PanelMeshes.Last());
		}
	}
	for (const calloway::FTeil& T : Ri::Bauteile()) Pieces.Add(T);
	UInstancedStaticMeshComponent* Guard = Batch(TEXT("Cube"), TEXT("M_Stein"), true, false); Guard->SetVisibility(false);
	for (const calloway::FTeil& T : Ri::Sperren()) Guard->AddInstance(FTransform(FRotator(T.Neigung, T.Dreh, 0), FVector(T.X, T.Y, T.Z + T.H * .5f), FVector(T.W, T.D, T.H) / 100.f));
	TArray<FTransform> Row; TArray<int32> Posts; const int32 FirstSpot = Spots.Num();
	for (const Ri::FLaterne& L : Ri::Laternen())
	{
		const FTransform At(FRotator(0, L.Blick, 0), Spot(L.Ort, L.Hoch * 100.)); Row.Add(At); Posts.Add(Solid->AddInstance(FTransform(FRotator::ZeroRotator, At.GetLocation() + FVector(0, 0, 150), FVector(.3f, .3f, 3.f)))); Spots.Add({At.TransformPosition(FVector(135, 0, 530)), FLinearColor(1.f, .72f, .44f), 320.f, 2600.f});
	}
	UInstancedStaticMeshComponent* M = Swarm(TEXT("SM_Leuchte"), Row, 90000.f, false); if (M) Mood(M, M->GetMaterialIndex(TEXT("Laternenlicht")));
	for (int32 I = 0; I < Row.Num(); ++I) { FLoose L; L.Kit = -2; L.Part = M; L.Index = I; L.Wall = Solid; L.WallIndex = Posts[I]; L.Where = Row[I]; L.WallAt = FTransform(FRotator::ZeroRotator, Row[I].GetLocation() + FVector(0, 0, 150), FVector(.3f, .3f, 3.f)); L.Spot = FirstSpot + I; L.Candela = Spots[L.Spot].Candela; Looses.Add(L); }
	// Wegweiser: weisse Schrift auf den blauen Tafeln
	UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
	UInstancedStaticMeshComponent* Board = Batch(TEXT("Cube"), TEXT("M_Tafelblau"), false, true), * Edge = Batch(TEXT("Cube"), TEXT("M_Markierung"), false, false); Edge->SetCullDistances(30000, 36000);
	for (const Ri::FTafel& S : Ri::Tafeln())
	{
		const FQuat Way = FRotator(0, S.Blick, 0).Quaternion(); const FVector Mid = Spot(S.Ort, S.Hoch * 100.), To = Way.RotateVector(FVector(1, 0, 0)); Board->AddInstance(FTransform(Way, Mid + To * 9., FVector(.06f, S.Breit - .08f, 1.82f))); Edge->AddInstance(FTransform(Way, Mid + To * 8., FVector(.06f, S.Breit, 1.9f)));
		const FRotator Face(0, S.Blick, 0); const FString Text = UStr(S.Text); UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(RootComponent); T->SetRelativeLocationAndRotation(Spot(S.Ort, S.Hoch * 100.) + Face.Vector() * 16., Face); if (Font) T->SetFont(Font);
		T->SetTextMaterial(UCallowayInstance::Material(TEXT("M_NeonSchrift"))); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter); T->SetWorldSize(FMath::Min(S.Art == 0 ? 80.f : 62.f, S.Breit * 100.f / (FMath::Max(Text.Len(), 4) * .62f))); T->SetTextRenderColor(FColor(235, 240, 255)); T->SetText(FText::FromString(Text)); T->SetCullDistance(32000.f); T->RegisterComponent();
	}
}
