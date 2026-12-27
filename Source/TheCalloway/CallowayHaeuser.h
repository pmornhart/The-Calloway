// Eigene Haeuser der Orte, Laeden und Clubs (Tabelle in Core/CallowayOrte.h, Modelle aus Tools/orte_bauen.py): stellt sie in die Stadt, richtet die naechsten zwei ein,
// macht Tueren auf, setzt Leute hinein und kennt die Wege durch die Raeume. Was Lucian dort tun kann, steht als ACallowayMode am Ende von CallowayHaeuser.cpp.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/CallowayTuer.h"
#include "Core/CallowayHausraum.h"
#include "Core/CallowayOrte.h"
#include <memory>
#include "CallowayHaeuser.generated.h"

class ACallowayFighter;
class AStaticMeshActor;
class UAudioComponent;
class ACallowayBuehne;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class ACallowayHaeuser : public AActor
{
	GENERATED_BODY()
public:
	ACallowayHaeuser();
	/** Sind die Modelle dieses Hauses im Projekt? Sonst baut die Stadt ihr altes Haus. */
	static bool Has(const calloway::orte::FHaus* House);
	/** Stellt das Haus hin. At: Mitte der Haustuer auf dem Boden, X laengs der Wand, Y hinein. */
	void Place(const calloway::orte::FHaus& House, const FTransform& At);
	/** Nummer des Hauses, in dem dieser Punkt liegt, sonst -1. */
	int32 Inside(const FVector& World) const;
	/** Steht dort ein Dach darueber? */
	bool Roofed(const FVector& World) const;
	/** Naechstes Stueck Weg, wenn Start oder Ziel in einem eingerichteten Haus liegt, sonst To. */
	FVector Way(const FVector& From, const FVector& To);
	/** People: wer Tueren aufmacht. bShut: von aussen zu. bGuests: Leute duerfen drin sein. bFear: sie rennen hinaus. */
	void Step(float DeltaSeconds, const FVector& Eye, const TArray<ACallowayFighter*>& People, bool bShut, bool bGuests, bool bFear);
	/** Eine zweite Ausgabe dieses Hauses samt Einrichtung und Licht, fuer eine Szene der Geschichte. Plan: wo die Szene darin spielt. At: Mitte der Szene. Alles haengt an Host. */
	void Raise(const calloway::hausraum::FPlan& Plan, const FVector& At, AStaticMeshActor& Host);
	/** Die Tueren dieser zweiten Ausgabe gehen genauso auf wie die in der Stadt. Die Haustuer bleibt zu, dort geht es mit einer Blende hinaus. */
	void StepCopy(float DeltaSeconds, const TArray<ACallowayFighter*>& People);
	/** Raeumt alle Zimmer aus. */
	void Clear();
	const calloway::orte::FHaus& House(int32 Index) const { return *Homes[Index].House; }
	int32 Count() const { return Homes.Num(); }
	const FTransform& Frame(int32 Index) const { return Homes[Index].At; }
	/** Wo dieses Haus in der Stadt steht, nullptr: gar nicht. */
	const FTransform* Stands(const calloway::orte::FHaus& House) const { for (const FHome& H : Homes) if (H.House == &House) return &H.At; return nullptr; }

private:
	struct FHome { const calloway::orte::FHaus* House = nullptr; FTransform At; int32 Leaf = 0; };
	/** Ein eingerichtetes Haus. Alles darin haengt an Host und verschwindet mit ihm. */
	struct FRoom
	{
		int32 Home = -1, Stage = 0, Next = 0; bool bGuests = false; TArray<bool> Locked; TWeakObjectPtr<AStaticMeshActor> Host; TArray<int32> Kinds; TArray<calloway::tuer::FBlatt> Swing; TArray<TWeakObjectPtr<UStaticMeshComponent>> Bolts;
		TArray<TWeakObjectPtr<UPointLightComponent>> Lights; TArray<TWeakObjectPtr<ACallowayFighter>> Guests; TArray<int32> GuestSpot; float NextTalk = 0.f, Scared = -1.f; TWeakObjectPtr<ACallowayBuehne> Show; std::shared_ptr<calloway::orte::FWege> Ways;
	};
	const calloway::orte::FHaus* CopyOf = nullptr; FTransform CopyAt; TArray<TWeakObjectPtr<UStaticMeshComponent>> CopyLeaves; TArray<calloway::tuer::FBlatt> CopySwing;
	static constexpr int32 RoomCount = 2;
	TArray<FHome> Homes; FRoom Rooms[RoomCount]; float NextLook = 0.f, NextGuest = 0.f; TArray<TWeakObjectPtr<ACallowayFighter>> Leaving;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Walls;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Lows;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Leaves;
	UPROPERTY() TMap<int32, TObjectPtr<UInstancedStaticMeshComponent>> Outside;
	double Far(int32 Home, const FVector& Eye) const;
	UStaticMeshComponent* Part(UStaticMesh* What, const FTransform& Where, float Cull, bool bShadow);
	UInstancedStaticMeshComponent* Many(AActor* On, UStaticMesh* What, float Cull);
	void Open(FRoom& R, int32 Home);
	void Close(FRoom& R);
	/** Ein kleines Stueck Einrichtung je Bild, damit nichts ruckelt. */
	void Furnish(FRoom& R);
	/** Holt je Bild einen Menschen herein, bGuests sagt, wann alle da sind. */
	void Invite(FRoom& R);
	void Guests(FRoom& R, bool bFear);
	void Swing(FRoom& R, float DeltaSeconds, const TArray<ACallowayFighter*>& People, bool bShut);
	/** Open: Drehtuer in Bogenmass, plus geht hinein. Schiebetuer 0 bis 1. */
	void Leaf(const FHome& H, int32 Index, double Open);
};
