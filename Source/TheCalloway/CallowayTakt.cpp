#include "CallowayTakt.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

double FCallowayTakt::Dauer[FCallowayTakt::Viele] = {}, FCallowayTakt::Innen = 0.;
namespace
{
	TArray<FString> TaktZeilen; FString TaktNeues; double TaktSichern = 0., TaktMuell = 0., TaktSeit = 0., TaktZeit = 0.; int32 TaktBilder = 0, TaktLang = 0; bool bTaktNeu = false, bTaktHorcht = false;
	const TCHAR* const TaktNamen[] = {TEXT("Kacheln"), TEXT("Tageslicht"), TEXT("Lampen"), TEXT("Häuser"), TEXT("Verkehr"), TEXT("Fußgänger"), TEXT("Läden"), TEXT("Navi"), TEXT("Figuren holen"), TEXT("Menschen bewegen"), TEXT("Speicher aufräumen"), TEXT("Rest")};
	static_assert(UE_ARRAY_COUNT(TaktNamen) == FCallowayTakt::Viele);
}
void FCallowayTakt::Neu(const TCHAR* Was) { if (TaktNeues.Len() < 90) TaktNeues += (TaktNeues.IsEmpty() ? FString() : FString(TEXT(", "))) + Was; }
void FCallowayTakt::Bild(float Sekunden, bool bZaehlt, const FVector& Wo, int32 Wagen, int32 Leute)
{
	const double Now = FPlatformTime::Seconds();
	if (!bTaktHorcht)
	{
		bTaktHorcht = true; TaktMuell = Now;
		FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([]() { TaktSeit = FPlatformTime::Seconds(); });
		FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([]() { Dauer[Aufraeumen] += FPlatformTime::Seconds() - TaktSeit; });
	}
	if (bZaehlt)
	{
		TaktZeit += Sekunden; ++TaktBilder;
		// Laenger als 36 Tausendstel: weniger als 28 Bilder je Sekunde, das sieht man
		if (Sekunden > .036f)
		{
			++TaktLang; int32 Most = 0; double All = 0.; for (int32 I = 0; I < Viele; ++I) { All += Dauer[I]; if (Dauer[I] > Dauer[Most]) Most = I; }
			FString Line = FString::Printf(TEXT("%d ms bei %d/%d, %d Wagen, %d Leute: "), FMath::RoundToInt32(Sekunden * 1000.f), FMath::RoundToInt32(Wo.X * .01), FMath::RoundToInt32(Wo.Y * .01), Wagen, Leute);
			Line += All < Sekunden * .4 ? FString::Printf(TEXT("nicht im Spiel gerechnet, sondern Grafik oder Unreal (Spiel nur %d ms)"), FMath::RoundToInt32(All * 1000.)) : FString::Printf(TEXT("%s %d ms von %d ms"), TaktNamen[Most], FMath::RoundToInt32(Dauer[Most] * 1000.), FMath::RoundToInt32(All * 1000.));
			if (!TaktNeues.IsEmpty()) Line += TEXT(", neu: ") + TaktNeues;
			if (TaktZeilen.Num() >= 150) TaktZeilen.RemoveAt(0);
			TaktZeilen.Add(Line); bTaktNeu = true;
		}
	}
	for (double& D : Dauer) D = 0.;
	Innen = 0.;
	TaktNeues.Reset();
	if (!bTaktNeu || Now < TaktSichern) return;
	TaktSichern = Now + 30.; bTaktNeu = false;
	FString Text = FString::Printf(TEXT("Zu lange Bilder: %d von %d, im Schnitt %d Bilder pro Sekunde.\n"), TaktLang, TaktBilder, FMath::RoundToInt32(TaktBilder / FMath::Max(TaktZeit, .001))); for (const FString& L : TaktZeilen) Text += L + TEXT("\n");
	FFileHelper::SaveStringToFile(Text, *(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()) / TEXT("Logs/Ruckler.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void FCallowayTakt::Schwarz()
{
	const double Now = FPlatformTime::Seconds(); if (!GEngine || Now - TaktMuell < 45.) return;
	TaktMuell = Now; GEngine->ForceGarbageCollection(true);
}
