#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GridTypes_Base.h"
#include "GridSubsystem_Base.generated.h"

class AGrid_Base;
class AGridEntity_Base;

UCLASS()
class HITMANGO_API UGridSubsystem_Base : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

public:
	TMap<FIntPoint, FGridCell_Base> GridCells;

	// La grille du niveau
	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	TObjectPtr<AGrid_Base> GridActor;

	// --- Pions du niveau, ranges par camp (remplis par RebuildGrid) ---
	UPROPERTY(BlueprintReadOnly, Category = "Grid | Pawns")
	TObjectPtr<AGridEntity_Base> PlayerPawn;

	UPROPERTY(BlueprintReadOnly, Category = "Grid | Pawns")
	TArray<TObjectPtr<AGridEntity_Base>> AllyPawns;

	UPROPERTY(BlueprintReadOnly, Category = "Grid | Pawns")
	TArray<TObjectPtr<AGridEntity_Base>> EnemyPawns;

	AGrid_Base* GetGrid() const { return GridActor; }

	// Reconstruit GridCells (cellules, occupants, pions, slots, liens de chemins, controleurs) a partir des acteurs du niveau
	void RebuildGrid();
	void DebugGrid();

	// --- Controleurs ---
	// Player : le premier PlayerController possede le pion du joueur et regarde par la camera de la grille.
	// Ally / Enemy : chaque pion recoit son controleur IA (AIControllerClass du pion). Ne touche pas aux pions deja controles.
	UFUNCTION(BlueprintCallable, Category = "Grid | Pawns")
	void AssignControllers();

	// Fait jouer le tour d'un PNJ via son controleur IA (sans controleur : directement son ExecutePawnTurn)
	UFUNCTION(BlueprintCallable, Category = "Grid | Pawns")
	void ExecuteTurnOfPawn(AGridEntity_Base* Pawn);

	// Vrai si un pion est en train de glisser ou de tourner
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Pawns")
	bool IsAnyPawnMoving() const;

	// Replace les occupants d'une cellule sur leurs slots (centre + decalage si plusieurs)
	void RefreshCellSlots(FIntPoint CellCoordinates, bool bSnapImmediately = false);

	// Fait passer une entite d'une cellule a l'autre (occupants + slots des deux cellules).
	// Ne verifie PAS les chemins : appeler CanMoveBetweenCells / CanStep avant.
	bool MoveEntity(AGridEntity_Base* Entity, FIntPoint FromCellCoordinates, FIntPoint ToCellCoordinates, bool bSnapImmediately = false);

	// --- Deplacements ---
	// Direction d'une cellule a l'autre (elles doivent etre alignees ; elles peuvent etre separees par des cases vides)
	bool GetDirectionBetweenCells(FIntPoint FromCellCoordinates, FIntPoint ToCellCoordinates, EGridDirection_Base& OutDirection) const;

	// Vrai si un chemin praticable relie les deux cellules (MovingActor est donne a IsPraticable du chemin)
	bool CanMoveBetweenCells(FIntPoint FromCellCoordinates, FIntPoint ToCellCoordinates, AActor* MovingActor = nullptr) const;

	// Vrai si la cellule d'arrivee existe ET qu'un chemin praticable relie les deux cellules
	bool CanStep(FIntPoint FromCellCoordinates, EGridDirection_Base Direction, AActor* MovingActor = nullptr) const;
	// Idem, et donne la cellule d'arrivee (un chemin peut enjamber des cases vides)
	bool TryGetStepDestination(FIntPoint FromCellCoordinates, EGridDirection_Base Direction, FIntPoint& OutDestinationCoordinates, AActor* MovingActor = nullptr) const;
	// Meme chose avec un pas (1,0) / (0,1) / (-1,0) / (0,-1)
	bool CanStep(FIntPoint FromCellCoordinates, FIntPoint StepOffset, AActor* MovingActor = nullptr) const;

	// --- Requetes sur la grille ---
	// Toutes les entites presentes sur une cellule (decors et pions)
	TArray<AGridEntity_Base*> GetEntitiesOnCell(FIntPoint CellCoordinates) const;

	// Cellules atteignables en un pas depuis une cellule (une par direction, si le chemin est praticable pour MovingActor)
	UFUNCTION(BlueprintCallable, Category = "Grid")
	TArray<FIntPoint> GetConnectedCells(FIntPoint FromCellCoordinates, AActor* MovingActor = nullptr) const;

	// Cellule sous une position du monde (un clic, par exemple). Renvoie false s'il n'y a pas de cellule a cet endroit.
	UFUNCTION(BlueprintCallable, Category = "Grid")
	bool GetCellAtWorldLocation(FVector WorldLocation, FIntPoint& OutCellCoordinates) const;

	// --- Surbrillance ---
	UFUNCTION(BlueprintCallable, Category = "Grid | Highlight")
	void ShowCellHighlights(const TArray<FIntPoint>& CellsToHighlight);

	UFUNCTION(BlueprintCallable, Category = "Grid | Highlight")
	void ClearCellHighlights();

	// --- Declencheurs ---
	// Un pion arrive sur la cellule : CanBeActivatedBy puis ExecuteCellLogic de la cellule
	void TriggerCell(FIntPoint CellCoordinates, AGridEntity_Base* TargetPawn);

	// Un pion emprunte le chemin entre deux cellules : ExecutePathLogic du chemin
	void TriggerPathBetween(FIntPoint FromCellCoordinates, FIntPoint ToCellCoordinates, AGridEntity_Base* TargetPawn);

	// --- Sauvegarde ---
	UFUNCTION(BlueprintCallable, Category = "Grid | Save")
	bool SaveGrid(const FString& SlotName = TEXT("GridSave"), int32 UserIndex = 0) const;

	// Detruit les cellules / chemins / entites actuels puis recree ceux de la sauvegarde
	UFUNCTION(BlueprintCallable, Category = "Grid | Save")
	bool LoadGrid(const FString& SlotName = TEXT("GridSave"), int32 UserIndex = 0);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Save")
	bool DoesSaveExist(const FString& SlotName = TEXT("GridSave"), int32 UserIndex = 0) const;

private:
	void BuildPathLinks(UWorld& InWorld);

	// Range les pions par camp et leur donne leur cellule et leur direction de depart
	void RegisterPawns();
};
