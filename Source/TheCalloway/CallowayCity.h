// Port Halden: baut die komplette Nachtstadt beim Start aus Code (immer dieselbe Stadt).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/CallowayCore.h"
#include "Core/CallowayFahrt.h"
#include "Core/CallowayAmpel.h"
#include "Core/CallowayStadtbild.h"
#include "Core/CallowayOrte.h"
#include "Core/CallowayWetter.h"
#include "CallowayCity.generated.h"

class ACallowayHaeuser;
class UInstancedStaticMeshComponent;
class UExponentialHeightFogComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UPointLightComponent;
class UPostProcessComponent;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class ACallowayCity : public AActor
{
	GENERATED_BODY()
public:
	static constexpr int32 CellsX = calloway::kCellsX, CellsY = calloway::kCellsY;
	static constexpr float CellSize = calloway::kCellMeters * 100.f;
	/** Gekachelte Welt: So gross sind die Stuecke, in denen Kleinkram und parkende Wagen rund um die Kamera entstehen. */
	static constexpr float TileSize = 8000.f; static constexpr int32 TilesX = 66, TilesY = 62;

	ACallowayCity();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	// Jede Adresse und jedes Haus hat ein eigenes gerades Stueck Plan weit draussen (Core/CallowayLage.h), alles andere sind echte Orte. ToWorld laesst echte Orte unveraendert.
	static FVector ToWorld(const FVector& Plan);
	static FVector ToPlan(const FVector& World);
	/** Drehung an dieser Stelle in Grad: die des Grundstuecks, sonst die der naechsten Strasse. */
	static float Twist(const FVector& Plan);
	/** Vom echten Ort aus ein Stueck weiter, gemessen in den Richtungen der Strassen dort: X laengs, Y quer. */
	static FVector Off(const FVector& World, const FVector& Offset);
	/** Die naechste Stelle, an der wirklich Platz ist: nicht im Haus, nicht im Kanal. Hoehe und alles andere bleibt. */
	static FVector Clearing(const FVector& World);
	/** Oertlicher Massstab: ueber 1 sind die Strassen dort laenger als auf dem Plan. */
	static float Stretch(const FVector& World);
	/** Blickrichtung, gemessen an den Strassen dort. */
	static FRotator Facing(const FVector& World, float Yaw);
	/** Vom Plan in die Stadt. bScale: waechst mit der Stadt mit (Mauern), sonst bleibt die Groesse (Laternen, Wagen). */
	static FTransform Bent(const FTransform& Plan, bool bScale);
	/** Treffpunkt eines Ortes: auf der Strasse vor dem Gebaeude. */
	static FVector LocationPoint(int32 Location);
	/** Direkt vor der Haustuer eines Ortes. */
	static FVector HouseDoor(int32 Location);
	/** Wo ein Schritt an diesem Ort stattfindet: vor der Tuer, an der Bank oder am Grab. */
	static FVector StepPoint(int32 Location, calloway::EStep Kind);
	/** Lage der festen Sitzbank dieses Ortes. false: sie steht gerade nicht da. */
	bool BenchAt(int32 Location, FTransform& Where) const;
	static FVector CellCenter(int32 X, int32 Y);
	static FVector PagePoint(int32 Page);
	static FVector ShopPoint(int32 Shop);
	static FVector HideoutPoint(int32 Hideout);
	static FVector EstatePoint(int32 Estate);
	/** Parkposition am rechten Rand der naechsten Strasse, dazu die Fahrtrichtung. */
	static FTransform Parking(const FVector& Near);
	/** Himmel, Licht, Naesse und Nebel. Blitz 0 bis 1 erhellt fuer einen Augenblick alles. bNow: ohne Warten, fuer Fotos und nach dem Schlafen. */
	void SetWorld(const calloway::FWelt& In, float Blitz, bool bNow);
	/** Drinnen gibt es weder Himmel noch Regen noch Mond. */
	void Indoors(bool bOn, bool bView = false);
	/** Welche der beiden Steine schon stehen: der von Elias Thorn ab seiner Beerdigung, Lucians eigener nach der Vorgeschichte. */
	void ShowGraves(bool bThorn, bool bMine);
	/** Stellt die echte Umgebung dieses Hauses noch einmal um seine zweite Ausgabe herum, damit man durch die Scheiben die eigene Strasse sieht. There: Haustuer der zweiten Ausgabe. Alles haengt an Host. */
	bool Backdrop(const calloway::orte::FHaus& House, const FTransform& There, AActor& Host);
	/** Sieht man gerade von drinnen die Strasse? */
	bool Views() const { return bIndoorView; }
	/** Unter einem Dach faellt kein Regen, sonst bleibt alles wie draussen. */
	void Shelter(bool bOn);
	// --- Laeden zum Hineingehen (Masse und Einrichtung in Core/CallowayLaden.h, das Leben darin in CallowayLaden.cpp)
	/** Hat dieser Laden einen echten Raum? */
	bool WalkIn(int32 Shop) const { return ShopRoom(Shop) != nullptr; }
	/** Eigene Haeuser der Orte, Laeden und Clubs mit allem, was darin ist. */
	UPROPERTY() TObjectPtr<ACallowayHaeuser> Homes;
	/** Steckt der Laden in einem eigenen Haus? Sonst nullptr, dann gelten die Masse aus Core/CallowayLaden.h. */
	const calloway::orte::FHaus* OwnHouse(int32 Shop) const { const FShopRoom* R = ShopRoom(Shop); return R ? R->Home : nullptr; }
	/** Ursprung mitten in der Tuer auf dem Ladenboden, X laengs der Hauswand, Y ins Haus hinein. */
	FTransform ShopFrame(int32 Shop) const;
	/** Tuer: 0 zu, 1 offen. bShut: abgeschlossen, dann kommt niemand durch. */
	/** Fluegel in Bogenmass, plus geht hinein. */
	void SwingDoor(int32 Shop, double Left, double Right, bool bShut);
	/** Leuchtende Pfeile auf der Strasse bis zum Ziel. Leere Liste blendet sie aus. */
	void ShowRoute(const TArray<FVector>& Points);
	static constexpr int32 NaviSize = 56; // zwei Schenkel je Pfeil
	/** Steht hier ein geparkter Wagen? */
	bool NearParked(const FVector& At) const { return FindParked(At) >= 0; }
	/** Nimmt den geparkten Wagen aus der Kulisse, damit ein echter seinen Platz bekommt. */
	/** Wo der geparkte Wagen bei At steht, ohne ihn wegzunehmen. */
	bool ParkedAt(const FVector& At, FTransform& Where) const;
	bool TakeParked(const FVector& At, FTransform& Where, int32& Form, FLinearColor& Color, int32& Plate);
	/** Ein Wagen kracht in dieses Hindernis. Gibt es nach, fliegt es davon, Rueckgabe ist sein Gewicht in kg. 0: steht fest. -1: geparkter Wagen, bitte TakeParked. */
	float Smash(const UPrimitiveComponent* Part, int32 Item, const FVector& Where, const FVector& Velocity);
	/** Splitter: Glas und Lack fliegen vom Aufprall weg. */
	void Shards(const FVector& At, const FVector& Velocity, int32 Many);
	/** Rund um die Kamera steht alles. */
	bool IsBuilt() const;
	/** Wasser spritzt auf. Gross 1 ist mannshoch. */
	void Splash(const FVector& At, float Big);
	/** Schiebt liegende Truemmer vor dem Wagen her. */
	void Kick(calloway::fahrt::FWagen& By);
	/** Hoehe von Strasse, Gehweg, Wiese oder Bruecke an dieser Stelle. */
	static float GroundAt(const UWorld* In, const FVector& At, const AActor* Ignore = nullptr);
	/** Mitte einer Figur, die hier auf dem Boden steht, auch am Berg, am Strand und oben auf der Autobahn. */
	/** Standplatz hinter der Kamera, dicht bei Near und nicht hinter einer Wand. Dort kommt jemand dazu, ohne im Bild zu erscheinen. */
	static FVector BehindView(const UWorld* In, const FVector& Near);
	static FVector Stand(const UWorld* In, const FVector& At) { return FVector(At.X, At.Y, GroundAt(In, At) + 112.0); }
	/** Neben jemandem: am Hang auf eigener Hoehe, im Zimmer hoch ueber der Stadt auf seiner. */
	static FVector Beside(const UWorld* In, const FVector& Whom, const FVector& At) { return FMath::Abs(Whom.Z - Stand(In, Whom).Z) < 150.0 ? Stand(In, At) : At; }

private:
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Moon;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Skyglow;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Fill;
	UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Look;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rain;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Navi;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Dome;
	/** Alle Materialien, die auf Wetter und Uhrzeit hoeren. */
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Moods;
	UMaterialInstanceDynamic* Mood(UPrimitiveComponent* Of, int32 Slot = 0);
	calloway::FWelt World0{};
	float Lamps = 1.f, NextWorld = 0.f, NextSky = 0.f, SkyKey = -9.f, LastFlash = 0.f;
	bool bIndoors = false, bIndoorView = false, bShelter = false;
	/** Fassaden vor den Scheiben, sie hoeren auf dasselbe Wetter. Leer, sobald niemand mehr drinnen ist. */
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ViewMoods;
	/** Raum eines Ladens. Plan: Tuer an der Hauswand auf dem geraden Plan, At: derselbe Punkt in der Stadt, Leaf: erster von drei Eintraegen in ShopLeaves (zwei Fluegel und der Riegel). */
	struct FShopRoom { int32 Shop = -1; FVector Plan = FVector::ZeroVector; float Mass = 1.f; FTransform At; int32 Leaf = -1; const calloway::orte::FHaus* Home = nullptr; };
	TArray<FShopRoom> ShopRooms;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ShopLeaves;
	const FShopRoom* ShopRoom(int32 Shop) const;
	UStaticMeshComponent* ShopPart(const TCHAR* Model, const FTransform& Where, bool bShadow);
	bool Settle(const calloway::orte::FHaus* H, int32 X, int32 Y);
	/** Tueren eigener Haeuser: Laeden ab 0, Clubs ab 1000, Verstecke ab 2000. */
	static TMap<int32, FVector> OwnDoors;
	bool CarveShop(int32 Shop, const FVector& Foot, int32 Piece, UInstancedStaticMeshComponent* Barrier);
	/** Liegt dieser Punkt der Hauswand (auf dem Plan) an der Glasfront eines Ladens? */
	bool AtShop(const FVector& Plan) const;
	/** Bauteile aus Core/CallowayStadtbild.cpp, gesammelt und am Ende auf einmal gebaut. */
	TArray<calloway::FTeil> Pieces;
	/** Die ersten Teile (Stadt und Hafen) stehen auf dem Plan, der Rest (anderes Ufer) schon am echten Ort. */
	void BuildPieces(int32 OnPlan);
	struct FHome { float V[4]; };
	// --- Boden der Stadt, Strassen, Gelaende und Autobahn (CallowayBoden.cpp)
	/** Platte, Bloecke mit Bordstein, Strassen und Kaimauern. */
	void BuildShore();
	/** Gelaende rings um die Stadt mit Haeusern, Mauern und Baenken. */
	void BuildYard();
	void BuildLand();
	/** Hafenring, Querspange, Rampen, Zubringer und Landstrassen. */
	void BuildRing(UInstancedStaticMeshComponent* Solid);
	/** Gelaende, Fahrbahnen: solid, aber Wagen folgen dort GroundAt und duerfen nicht mit der Stossstange haengen. */
	void Slope(UPrimitiveComponent* Part);
	// --- Westbruecke, anderes Ufer und Bruestung (CallowayWestbruecke.cpp)
	void BuildGround(); // Hafengrund
	void BuildBridge(UInstancedStaticMeshComponent* Solid);
	void BuildFarShore();
	/** Bruestung am Wasser, bricht unter einem schnellen Wagen, dazu die Leitern. */
	void BuildRim();
	/** Wagen, die ueber die Bruecke fahren, drueben wenden und zurueckkommen. */
	struct FConvoy { float Way = 0.f, Pace = 0.f, Wait = 0.f; int32 Car = 0, Slot = 0; };
	TArray<FConvoy> Convoy;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> ConvoyParts; // je Form Aufbau und zwei Tueren, dann Raeder, Koerper, Licht vorn, Licht hinten
	void BuildConvoy();
	void UpdateConvoy(float DeltaSeconds, const FVector& Eye);
	// Tausende Laternen und Schilder leuchten, aber nur die naechsten bekommen ein echtes Licht.
	struct FSpot { FVector At; FLinearColor Color; float Candela, Radius; };
	static constexpr int32 PoolSize = 72;
	TArray<FSpot> Spots;
	TArray<int32> Lit;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Pool;
	float NextLights = 0.f;
	void UpdateLights(const FVector& Eye);
public:
	/** Wie viel Licht auf ein Gesicht an dieser Stelle faellt, in Lux. */
	float LuxAt(const FVector& Face) const;
	static float LampLux(const UPointLightComponent& L, const FVector& Face);
	/** Kleinste und groesste Belichtungsstufe, Zuschlag. */
	FVector Exposure() const;
private:

	UInstancedStaticMeshComponent* Batch(const TCHAR* Shape, const TCHAR* Material, bool bCollision, bool bShadow);
	static void Box(UInstancedStaticMeshComponent* To, const FVector& Center, const FVector& Size);
	void Lamp(const FVector& At, const FLinearColor& Color, float Candela, float Radius);
	/** Flaechen mit eigenem Bildausschnitt (Schaufenster, Leuchtschilder), am Ende je ein einziges Netz. */
	struct FPanels { TArray<FVector> Points, Normals; TArray<int32> Corners; TArray<FVector2D> Uv, Info, Size; TArray<FColor> Tint; };
	FPanels Windows, Signs;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> PanelMeshes;
	static void Panel(FPanels& To, const FVector& Center, float Side, const FVector2D& Size, const FBox2D& Uv, const FVector2D& Info, const FColor& Tint);
	/** Viereck aus vier echten Punkten, von vorn gesehen im Uhrzeigersinn. */
	static void Quad(FPanels& To, const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Normal);
	static void Area(FPanels& To, const calloway::FFlaeche& F);
	/** bSolid: man kann darauf stehen und dagegen laufen. */
	void Finish(FPanels& From, const TCHAR* Material, bool bSolid = false, bool bShadow = false);
	/** Wo dieser Text auf dem Schilderblatt steht. false: Er ist nicht gezeichnet. */
	static bool SignBox(const std::string& Text, FBox2D& Uv, float& Aspect);
	/** Leuchtschild an einer Wand, die nach Sueden (Side -1) oder Norden (Side 1) zeigt. Text wie in der Story. */
	void Neon(const std::string& Text, const FVector& At, float Side, float Height, float MaxWidth, const FColor& Color);
	/** Schaufensterfront: Sockel, Rahmen, Sprossen, Tuer in der Mitte und Glas mit Auslage dahinter. Kind siehe Tools/auslagen_bauen.py. */
	void Storefront(const FVector& Foot, float Side, float Width, int32 Kind, UInstancedStaticMeshComponent* Frame, UInstancedStaticMeshComponent* Glass, UInstancedStaticMeshComponent* Brass);
	// --- Feine Teile: Fensterrahmen, Eingaenge, Feuertreppen, Markisen, Baenke, Hydranten, Parkwagen. Sie stehen nur rund um die Kamera.
	/** Reihenfolge wie Kits in CallowayCity.cpp. */
	enum EKit : uint8 { KFenster, KEingang, KFeuertreppe, KLisene, KMarkise, KBank, KHydrant, KTonne, KBriefkasten, KZeitung, KVitrine, KKisten, KHaltestelle, KLitfass, KFahrrad, KAutomat, KAmpel, KGully, KLimousine, KCoupe, KLieferwagen, KStaatskarosse, KRad, KTuerLimousine, KTuerCoupe, KTuerLieferwagen, KTuerStaatskarosse, KTuer2Limousine, KTuer2Coupe, KTuer2Lieferwagen, KTuer2Staatskarosse, KRadCoupe, KRadLieferwagen, KRadStaatskarosse, KitCount };
	struct FHouse { FVector At; float W, D, H; int32 Art; float Side; bool bShop, bVilla, bPlace; float Roof; bool bFlat; float Step, Open = 0.f; FVector Where = FVector::ZeroVector; float Turn = 0.f; bool bYard = false; }; // At auf dem Plan, Where und Turn in der Stadt, Open: halbe Ladenfront, bYard: steht im Hof
	TArray<FHouse> Houses;
	/** Platz am Strassenrand: Strasse, Meter ab ihrem Anfang. Stop: 1 rechts, 2 links ist hier eine Haltestelle, 3 und 4: gleich daneben, da parkt niemand. */
	struct FKerb { int32 Street = -1; float S = 0.f; int32 Slot = 0, Stop = 0; };
	/** Was auf einer Kachel liegt, einmal beim Start eingeteilt. */
	struct FTile { TArray<int32> Houses, Places; TArray<FKerb> Kerbs; TArray<FTransform> Seats; TArray<FVector> Masts; TArray<int32> Lots; }; // Lots: Parkplaetze in netz::Fuellungen()
	TArray<FTile> Tiles;
	TArray<FVector> Doors; // vor Tueren und an Treffpunkten steht nichts im Weg
	static int32 TileAt(const FVector& World);
	void FillTiles();
	/** Kopfsteinpflaster oder Asphalt? */
	static bool Cobbled(int32 Street);
	/** Hoehe des Pflasters ohne Umweg ueber die Kollision: Gehweg oder Strasse. */
	static float Paved(const FVector& World);
	struct FParked { FVector At; float Yaw; int32 Car; int32 Key; };
	struct FPatch { int32 Cell = -1; TArray<FParked> Cars; };
	TArray<FPatch> Patches;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> PatchParts;
	TArray<int32> PartCell;
	/** Teile von Kacheln, die weit weg liegen und gleich weg duerfen. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Leaving;
	float SunHigh = 999.f, SunSide = 0.f, MoodWas[12] = {}; int32 MoodCount = -1;
	TArray<int32> Taken; // mitgenommene Parkwagen
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> ParkedPaint;
	float NextPatch = 0.f;
	FVector PatchEye = FVector(1e9, 0, 0), PatchWay = FVector::ZeroVector; double PatchTime = 0.; bool bBuilt = false;
	UPROPERTY() TArray<TObjectPtr<UObject>> Warmed;
	void Warm();
	void UpdatePatches(const FVector& Eye);
	/** Eine Kachel in Arbeit: erst wird geplant, dann entstehen die Teile ueber mehrere Bilder verteilt, damit nichts stockt. */
	struct FPatchWork; TSharedPtr<FPatchWork> Work;
	/** Baut weiter, hoechstens so viele Millisekunden. */
	void StepPatch(double Milli);
	void BuildPatch(int32 Tile);
	void DropPatch(int32 Index);
	int32 FindParked(const FVector& At) const;
	// --- Was nachgibt: Laternen (Cell -1) und alles auf dem Gehweg. Wand ist das unsichtbare Hindernis dazu.
	struct FLoose { int32 Kit = -1, Cell = -1; UInstancedStaticMeshComponent* Part = nullptr; int32 Index = -1; UInstancedStaticMeshComponent* Wall = nullptr; int32 WallIndex = -1; FTransform Where, WallAt; int32 Spot = -1; UInstancedStaticMeshComponent* Wheels = nullptr; UInstancedStaticMeshComponent* Door = nullptr; UInstancedStaticMeshComponent* Door2 = nullptr; int32 Wheel = -1; float Candela = 0.f; bool bGone = false; };
	struct FMast { int32 Post, Spot; FTransform At; };
	TArray<FLoose> Looses;
	void Vanish(FLoose& L);
	void MendLamps(const FVector& Eye);
	/** Lichter der Ampeln: je Gruppe Rot, Gelb, Gruen. */
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Signals;
	int32 SignalNow[2] = {-1, -1};
	void UpdateSignals();
	struct FDebris { calloway::fahrt::FKoerper Body; float Until = 0.f; bool bWater = false; };
	TArray<FDebris> Debris;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> DebrisParts;
	FDebris* AddDebris(UStaticMesh* Form, const FTransform& Foot, const FVector& Half, float Mass, float Seconds);
	void PlaceDebris(int32 Index);
	void UpdateDebris(float DeltaSeconds);
	/** Viele gleiche Modelle auf einmal. nullptr, wenn das Modell fehlt. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ThornStone;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> OwnStone;
	UInstancedStaticMeshComponent* Swarm(const TCHAR* Model, const TArray<FTransform>& Where, float Cull, bool bShadow);
	void Limousine(const FVector& At, UInstancedStaticMeshComponent* Paint, UInstancedStaticMeshComponent* Glass, UInstancedStaticMeshComponent* Glow);
};
