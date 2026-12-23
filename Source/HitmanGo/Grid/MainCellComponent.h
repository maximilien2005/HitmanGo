#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MainCellComponent.generated.h"

class AGridManager;
class AMasterPawn;
class UStaticMesh;
class UGridCellBehaviour;

// Forme d'une case selon le nombre et la disposition des chemins qui y arrivent
UENUM(BlueprintType)
enum class ECellShape : uint8 {
	Isolated,   // aucun chemin
	DeadEnd,    // 1 chemin
	Straight,   // 2 chemins opposés
	Corner,     // 2 chemins perpendiculaires
	TJunction,  // 3 chemins
	Cross       // 4 chemins
};


UCLASS(Blueprintable)
class HITMANGO_API AMainCell : public AActor {
	GENERATED_BODY()

public:
	AMainCell();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* CellMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AGridManager* GridManager = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 CellCoordinates = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 TargetPosition = FIntVector2(0, 0);

	UPROPERTY(Transient)
	bool bIsBeingPlaced = false;

	// Meshes par forme, modélisés dans leur orientation de base :
	// DeadEnd = ouvert au Nord (+X), Straight = Nord-Sud, Corner = Nord-Est, TJunction = fermé au Sud, Cross = 4 côtés.
	// Laisser vide pour garder le mesh par défaut (cases spéciales : End, Teleport...)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cell Shapes")
	TMap<ECellShape, TObjectPtr<UStaticMesh>> ShapeMeshes;

	// Masque des chemins connectés : Nord = 1, Est = 2, Sud = 4, Ouest = 8
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	uint8 ConnectionMask = 0;

	// Exécutés dans l'ordre quand un pion arrive
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Behaviours")
	TArray<TObjectPtr<UGridCellBehaviour>> Behaviours;

	bool HasBehaviour(TSubclassOf<UGridCellBehaviour> BehaviourClass) const;

	void ApplyConnectionMask(uint8 NewMask);

	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual void InitializeCell(AGridManager* InGridManager, FIntVector2 InCoords);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool CanBeActivatedBy(AMasterPawn* Pawn);
	virtual bool CanBeActivatedBy_Implementation(AMasterPawn* Pawn);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecuteCellLogic(AMasterPawn* Pawn);
	virtual void ExecuteCellLogic_Implementation(AMasterPawn* Pawn);
	void SnapToNearestCellInEditor(bool bRefreshLayout = true);
protected:
	virtual void PostActorCreated() override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void Destroyed() override;

	
#endif
};