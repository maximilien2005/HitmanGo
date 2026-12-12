#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GridTypes.h"
#include "GridManager.generated.h"

class AMasterPawn;
class AEnemyPawn;
class APlayerPawn;
class AHugoPawn;
class AMainCell;
enum class EPawnTeam : uint8;

// Lien sortant d'une case dans une direction : le chemin emprunté et la case d'arrivée
struct FPathLink {
	TWeakObjectPtr<AMainPath> Path;
	FIntVector2 Target = FIntVector2(0, 0);
};

// Les 4 liens possibles d'une case, indexés par EGridDirection (Nord, Est, Sud, Ouest)
struct FCellLinks {
	FPathLink Directions[4];
};

UCLASS()
class HITMANGO_API AGridManager : public AActor {
	GENERATED_BODY()

public:
	AGridManager();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* Board;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* Cells;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* Paths;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UInstancedStaticMeshComponent* HighlightInstancedMesh;

private:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	void RegisterLevelGridActors();
	void RegisterLevelPawnsAtBeginPlay();
	void ClearGrid();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	AMainPath* SpawnEditorPathActor(const FPathSegment& PathSegment);
	void RefreshDebugCoords();
	void ClearDebugCoords();
#endif

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters")
	float EspaceCells = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters", meta = (ClampMin = "0.0"))
	float PawnSlotPadding = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters", meta = (ClampMin = "0.0"))
	float PairedPawnsSlotOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "MapParameters | Runtime")
	TMap<FIntVector2, AMainCell*> RuntimeCells;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "MapParameters | Runtime")
	TArray<AMainPath*> RuntimePaths;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "MapParameters | Runtime")
	AMasterPawn* ActivePlayerPawn = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "MapParameters | Runtime")
	AHugoPawn* ActiveHugoPawn = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "MapParameters | Runtime")
	TArray<AMasterPawn*> ActiveEnemies;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "MapParameters | Runtime")
	TArray<AMasterPawn*> ActiveAlliers;

#if WITH_EDITORONLY_DATA
	UPROPERTY(Transient)
	bool bIsUpdatingLevel = false;

	UPROPERTY(EditAnywhere, Category = "Editable | Debug")
	bool bLookCoords = false;
#endif

#if WITH_EDITOR
	// Ajuste les chemins aux cellules et met à jour la forme des cellules (appelé par les cellules et les chemins)
	void RefreshLevelLayout(AMainPath* IgnoredPath = nullptr, AMainCell* IgnoredCell = nullptr);
	void EnsureUniquePlayerTeam(AMasterPawn* CandidatePawn);
	void RefreshEditorCellSlots(FIntVector2 CellCoords);

	// Les cases sont la référence : les chemins sont étirés, raccourcis, coupés ou supprimés pour relier les cases.
	// Retourne true si au moins un chemin a changé.
	bool ResolvePathsToCells(AMainPath* IgnoredPath = nullptr, AMainCell* IgnoredCell = nullptr);
	void EnsurePathVisuals();

	// Régénère les tuiles de tous les chemins et la forme des cellules
	UFUNCTION(CallInEditor, Category = "Editable | Level Tools")
	void RefreshGridVisuals();
#endif

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Layout")
	TArray<AMasterPawn*> GetPawnsOnCell(FIntVector2 CellCoords) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Layout")
	FVector ComputePawnSlotOffset(const AMasterPawn* TargetPawn, int32 PawnIndex, int32 TotalPawns, const TArray<AMasterPawn*>& PawnsOnCell) const;

	UFUNCTION(BlueprintCallable, Category = "Grid | Layout")
	void RefreshCellPawnOffsets(FIntVector2 CellCoords, bool bSnapImmediately = false);

	UFUNCTION(BlueprintCallable, Category = "Grid")
	TArray<FIntVector2> GetConnectedCells(FIntVector2 PositionCheck, AActor* MovingActor = nullptr) const;

	UFUNCTION(BlueprintCallable, Category = "Grid")
	bool CanMoveBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, AActor* MovingActor = nullptr) const;

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	bool CanMoveInDirection(FIntVector2 StartCell, EGridDirection Direction, AActor* MovingActor, FIntVector2& OutTargetCell) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	bool GetDirectionBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, EGridDirection& OutDirection) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	static EGridDirection GetOppositeDirection(EGridDirection Direction);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	static FIntVector2 DirectionToOffset(EGridDirection Direction);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	static FRotator DirectionToLocalRotation(EGridDirection Direction);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	FRotator DirectionToWorldRotation(EGridDirection Direction) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	EGridDirection WorldRotationToDirection(FRotator WorldRotation) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	AMainPath* GetSpecialPathBetween(FIntVector2 CellA, FIntVector2 CellB) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	FVector2D GetPathCoordsKey(FIntVector2 GridCellPositionA, FIntVector2 GridCellPositionB) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	FVector GridToWorldLocation(FIntVector2 CellCoords) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	FVector GridToLocalLocation(FIntVector2 CellCoords) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool WorldToGridLocation(FVector WorldLocation, FIntVector2& OutCellCoords, float MaxDistanceTolerance = 75.0f) const;

	UFUNCTION(BlueprintCallable, Category = "Grid Visuals")
	void ShowCellHighlights(const TArray<FIntVector2>& CellsToHighlight);

	UFUNCTION(BlueprintCallable, Category = "Grid Visuals")
	void ClearCellHighlights();

	UFUNCTION(BlueprintCallable, Category = "Grid Interaction")
	void TriggerCell(FIntVector2 CellCoords, AMasterPawn* TargetPawn);

	// Déclenche le chemin emprunté entre deux cases reliées (une seule fois, quelle que soit sa longueur)
	UFUNCTION(BlueprintCallable, Category = "Grid Interaction")
	void TriggerPathBetween(FIntVector2 StartCell, FIntVector2 TargetCell, AMasterPawn* TargetPawn);

	// Masque des chemins qui partent de la case : Nord = 1, Est = 2, Sud = 4, Ouest = 8
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	uint8 ComputeConnectionMask(FIntVector2 CellCoords) const;

	// Reconstruit la table de liens depuis les acteurs AMainPath du monde
	void RebuildLinks(AMainPath* IgnoredPath = nullptr);

	// Reconstruit les liens puis adapte le mesh de chaque case à ses chemins (1 à 4)
	void RefreshCellShapes(AMainPath* IgnoredPath = nullptr);

	TMap<FIntVector2, FCellLinks> Links;
};