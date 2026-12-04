#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MainPathComponent.generated.h"

class AGridManager;
class AMasterPawn;

/**
 * Acteur représentant un chemin entre deux cases adjacentes.
 * Peut être glissé directement dans le viewport et s'aimante entre deux cellules.
 */
UCLASS(Blueprintable)
class HITMANGO_API AMainPath : public AActor {
	GENERATED_BODY()

public:
	AMainPath();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PathMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AGridManager* GridManager = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	FVector2D PathCoordinates = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 GridCellPositionA = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 GridCellPositionB = FIntVector2(0, 1);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool IsPraticable(AActor* MovingActor, FIntVector2 FromCell) const;
	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecutePathLogic(AMasterPawn* Pawn, FVector2D TraversedPathCoords);
	virtual void ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords);

protected:
	virtual void PostActorCreated() override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void Destroyed() override;
	void SnapToNearestPathSlotInEditor(bool bSyncDataAsset = true);
#endif
};