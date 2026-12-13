#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Grid/GridTypes.h"
#include "MainCellComponent.generated.h"

class AGridManager;
class AMainPath;
class AMasterPawn;
class UStaticMeshComponent;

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

	// Le chemin qui part de cette cellule dans chaque direction (rempli automatiquement par les chemins)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	TMap<EGridDirection, AMainPath*> CellLinks;

	UFUNCTION(BlueprintCallable, Category = "Grid")
	void InitializeCell(AGridManager* InGridManager, FIntVector2 InCoords);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	AMainPath* GetPathInDirection(EGridDirection Direction) const;

	UFUNCTION(BlueprintCallable, Category = "Grid")
	void SetPathInDirection(EGridDirection Direction, AMainPath* PathActor);

	UFUNCTION(BlueprintCallable, Category = "Grid")
	void RemovePath(const AMainPath* PathActor);

	UFUNCTION(BlueprintCallable, Category = "Grid")
	void RemoveInvalidLinks();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool ContainsPath(const AMainPath* PathActor) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool HasAnyPath() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool CanBeActivatedBy(AMasterPawn* Pawn);
	virtual bool CanBeActivatedBy_Implementation(AMasterPawn* Pawn);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecuteCellLogic(AMasterPawn* Pawn);
	virtual void ExecuteCellLogic_Implementation(AMasterPawn* Pawn);

protected:
	virtual void PostActorCreated() override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void Destroyed() override;
#endif

public:
#if WITH_EDITOR
	void SnapToNearestCellInEditor();
#endif
};