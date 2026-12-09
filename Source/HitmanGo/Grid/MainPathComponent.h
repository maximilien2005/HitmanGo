#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MainPathComponent.generated.h"

class AGridManager;
class AMasterPawn;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Chemin droit entre deux cases alignées A et B, de longueur quelconque (>= 1).
 * Un seul acteur par chemin : les tuiles visuelles (début / milieu / fin) sont générées entre A et B.
 * Il s'étire tout seul entre les deux cellules de sa ligne, ou en changeant GridCellPositionB dans le panneau Détails.
 */
UCLASS(Blueprintable)
class HITMANGO_API AMainPath : public AActor {
	GENERATED_BODY()

public:
	AMainPath();

	// Racine : jamais affichée, sert de repli si aucune des 4 tuiles ci-dessous n'est définie
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PathMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AGridManager* GridManager = nullptr;

	// Milieu du chemin (calculé)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	FVector2D PathCoordinates = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 GridCellPositionA = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 GridCellPositionB = FIntVector2(0, 1);

	// Nombre de cases occupées entre les deux cellules (distance - 1, au minimum 1)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 PathLength = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	bool bInvalidSegment = false;

	// Tuiles à définir dans le Blueprint. Modélisées le long de Y local (yaw 0 = vers +Y / Est)
	// Un seul mesh (SingleMesh, long d'une case le long de Y, pivot au centre) étiré sur toutes les cases du chemin
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Tiles")
	bool bStretchSingleMesh = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Tiles")
	TObjectPtr<UStaticMesh> SingleMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Tiles")
	TObjectPtr<UStaticMesh> StartMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Tiles")
	TObjectPtr<UStaticMesh> MiddleMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Tiles")
	TObjectPtr<UStaticMesh> EndMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SegmentComponents;

	// Fixe A et B, replace l'acteur au milieu et régénère les tuiles (éditeur uniquement pour le déplacement)
	void ApplyEndpoints(FIntVector2 NewCellA, FIntVector2 NewCellB);

	// Régénère uniquement les tuiles (sans bouger l'acteur) : utilisé au runtime
	void RebuildSegments();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool IsPraticable(AActor* MovingActor, FIntVector2 FromCell) const;
	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecutePathLogic(AMasterPawn* Pawn, FVector2D TraversedPathCoords);
	virtual void ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords);

protected:
	virtual void PostActorCreated() override;
	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void Destroyed() override;

	bool FindGridManagerInEditor();
	void RequestDeferredSync();
	void PlaceFromWorldLocation();
#endif
};
