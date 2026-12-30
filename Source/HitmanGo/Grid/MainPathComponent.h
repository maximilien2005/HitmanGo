#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MainPathComponent.generated.h"

class AGridManager;
class AMainCell;
class AMasterPawn;
class UStaticMeshComponent;
class USceneComponent;
class UGridPathBehaviour;

/**
 * Chemin droit entre deux cases alignées A et B, de longueur quelconque (>= 1).
 * Il s'étire tout seul entre les deux cellules de sa ligne, ou en changeant GridCellPositionB dans le panneau Détails.
 */
UCLASS(Blueprintable)
class HITMANGO_API AMainPath : public AActor {
	GENERATED_BODY()

public:
	AMainPath();

	// Root : c'est lui seul qui tourne, son +X va de A vers B
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PathRoot;

	// Corps, étiré selon la distance entre les deux cases
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MiddleMesh;

	// Extrémité côté case A, jamais mise à l'échelle
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftMesh;

	// Extrémité côté case B, jamais mise à l'échelle
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AGridManager* GridManager = nullptr;

	// Milieu du chemin (calculé)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	FVector2D PathCoordinates = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 GridCellPositionA = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 GridCellPositionB = FIntVector2(0, 1);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 PathLength = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	bool bInvalidSegment = false;

	// Longueur du mesh du corps à l'échelle 1
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Layout", meta = (ClampMin = "1.0"))
	float MiddleBaseLength = 100.0f;

	// Distance entre le bout du corps et la position de l'extrémité
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Path Layout", meta = (ClampMin = "0.0"))
	float EndOffset = 50.0f;

	// Orientation du root dans le repère de la grille
	float GetPathYaw() const;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Behaviours")
	TArray<TObjectPtr<UGridPathBehaviour>> Behaviours;

	// Transmet un signal (levier) aux comportements. True si l'un d'eux a réagi
	bool ReceiveSignal(AMasterPawn* Sender);

	// Utilisé quand l'éditeur coupe un chemin en plusieurs morceaux
	void CopyBehavioursFrom(const AMainPath& Source);

	// Fixe A et B, replace l'acteur au milieu et régénère les tuiles (éditeur uniquement pour le déplacement)
	void ApplyEndpoints(FIntVector2 NewCellA, FIntVector2 NewCellB);

	// Replace les trois meshes sans bouger l'acteur
	virtual void RebuildSegments();

	virtual void OnGridLayoutChanged(const AMainCell* IgnoredCell) {}

#if WITH_EDITOR
	bool IsPendingDropPlacement() const { return bPendingDropPlacement; }
	bool IsEditorPreview() const { return HasAnyFlags(RF_Transient) || bIsEditorPreviewActor; }
#endif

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

	bool bPendingDropPlacement = false;

	bool FindGridManagerInEditor();
	void RequestDeferredSync();
	void PlaceFromWorldLocation();
	void RotateQuarterTurn();
	void RemoveOverlappingPaths();
#endif

private:
	void SetupPathMesh(UStaticMeshComponent* Mesh);
};
