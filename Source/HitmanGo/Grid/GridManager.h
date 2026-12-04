#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GridDataAsset.h"
#include "GridManager.generated.h"

class AMasterPawn;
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
	void CollectLevelMismatches(TArray<FString>& OutMismatches) const;
	void RegisterLevelPawnsAtBeginPlay();
	void ClearGrid();

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	AMasterPawn* SpawnEditorLevelPawn(TSubclassOf<AMasterPawn> PawnClass, FIntVector2 CellCoords, EGridDirection Direction, EPawnTeam Team);
	AMainPath* SpawnEditorPathActor(const FChemainStruct& PathData);
	AMainCell* SpawnEditorCellActor(TSubclassOf<AMainCell> CellClass, FIntVector2 CellCoords, FIntVector2 TargetPos, bool bIsAutoBaseCell);
	void ClearEditorLevelActors();
	void RefreshDebugCoords();
	void ClearDebugCoords();
#endif

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters")
	UGridDataAsset* GridData = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters")
	float EspaceCells = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters", meta = (ClampMin = "0.0"))
	float PawnSlotPadding = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable | MapParameters", meta = (ClampMin = "0.0"))
	float PairedPawnsSlotOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapParameters | Runtime")
	TMap<FIntVector2, AMainCell*> RuntimeCells;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MapParameters | Runtime")
	TMap<FVector2D, AMainPath*> RuntimePaths;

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
	TObjectPtr<UGridDataAsset> PreviousGridData = nullptr;

	UPROPERTY(Transient)
	bool bIsSyncingFromDataAsset = false;

	UPROPERTY(EditAnywhere, Category = "Editable | Debug")
	bool bLookCoords = false;
#endif

#if WITH_EDITOR
	void ApplyGridDataToLevel();
	void SyncDataAssetFromLevel(AMasterPawn* IgnoredPawn = nullptr, AMainPath* IgnoredPath = nullptr, AMainCell* IgnoredCell = nullptr);
	void RefreshAutoBaseCells(const TSet<FIntVector2>& ConnectedCells, const TSet<FIntVector2>& SpecialCells);
	void CleanupDisconnectedCells(AMainPath* IgnoredPath = nullptr, AMainCell* IgnoredCell = nullptr);
	void EnsureUniquePlayerTeam(AMasterPawn* CandidatePawn);
	void RefreshEditorCellSlots(FIntVector2 CellCoords);
#endif

	// Compare le niveau avec le GridData et logue les différences (bouton dans le panneau Détails + appelé au BeginPlay)
	UFUNCTION(CallInEditor, Category = "Editable | Debug")
	void CheckLevelMatchesGridData();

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

	UFUNCTION(BlueprintCallable, Category = "Grid Interaction")
	void TriggerPath(FVector2D PathCoords, AMasterPawn* TargetPawn);
};