#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GridTypes.h"
#include "GridManager.generated.h"

class AMasterPawn;
class AMainCell;
class AMainPath;
class AEnemyPawn;
class APlayerPawn;
class AHugoPawn;
enum class EPawnTeam : uint8;

UCLASS()
class HITMANGO_API AGridManager : public AActor {
	GENERATED_BODY()

public:
	AGridManager();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UInstancedStaticMeshComponent* HighlightInstancedMesh;

private:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	void RegisterLevelGridActors();
	void RegisterLevelPawnsAtBeginPlay();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters")
	float EspaceCells = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters", meta = (ClampMin = "0.0"))
	float PawnSlotPadding = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters", meta = (ClampMin = "0.0"))
	float PairedPawnsSlotOffset = 0.0f;

	// Quel sens de la grille est considéré comme "Haut" (Nord). Bas (Sud) = l'opposé.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | Directions")
	EGridAxis NorthAxis = EGridAxis::PlusX;

	// Quel sens de la grille est considéré comme "Droite" (Est). Gauche (Ouest) = l'opposé.
	// Doit être sur l'autre axe que le Nord (corrigé automatiquement sinon).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | Directions")
	EGridAxis EastAxis = EGridAxis::PlusY;

	// Toutes les cellules du niveau, retrouvables par leurs coordonnées de grille
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapParameters | Runtime")
	TMap<FIntVector2, AMainCell*> RuntimeCells;

	// Tous les chemins valides du niveau
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapParameters | Runtime")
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
	UPROPERTY(EditAnywhere, Category = "Editable | Debug")
	bool bLookCoords = false;
#endif

#if WITH_EDITOR
	void EnsureUniquePlayerTeam(AMasterPawn* CandidatePawn);
	void RefreshEditorCellSlots(FIntVector2 CellCoords);
	void RefreshAllGridPositionsInEditor();
	void RefreshDebugCoords();
	void ClearDebugCoords();
#endif

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	AMainCell* GetCellAt(FIntVector2 CellCoordinates) const;

	// Une entité donne sa position monde : on retrouve sa cellule
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	AMainCell* GetCellFromWorldLocation(FVector WorldLocation) const;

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

	// Décalage de grille correspondant à une direction (dépend de NorthAxis / EastAxis)
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	FIntVector2 DirectionToOffset(EGridDirection Direction) const;

	// Convertit un sens d'axe en décalage de grille
	static FIntVector2 AxisToOffset(EGridAxis Axis);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	FRotator DirectionToLocalRotation(EGridDirection Direction) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	FRotator DirectionToWorldRotation(EGridDirection Direction) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	EGridDirection WorldRotationToDirection(FRotator WorldRotation) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	AMainPath* GetSpecialPathBetween(FIntVector2 CellA, FIntVector2 CellB) const;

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

	// Déclenche le chemin emprunté entre deux cellules reliées
	UFUNCTION(BlueprintCallable, Category = "Grid Interaction")
	void TriggerPathBetween(FIntVector2 StartCell, FIntVector2 TargetCell, AMasterPawn* TargetPawn);
};