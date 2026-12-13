#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Grid/GridTypes.h"
#include "MainPathComponent.generated.h"

class AGridManager;
class AMainCell;
class AMasterPawn;
class UStaticMesh;
class UStaticMeshComponent;


UCLASS(Blueprintable)
class HITMANGO_API AMainPath : public AActor {
	GENERATED_BODY()

public:
	AMainPath();

	// Racine : sert au placement et de repli si SegmentMesh n'est pas renseigné
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PathMesh;

	// Mesh répété pour chaque case vide traversée (si vide, PathMesh est étiré)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	UStaticMesh* SegmentMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AGridManager* GridManager = nullptr;

	// Les deux cellules reliées (renseignées automatiquement par le chemin)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AMainCell* CellA = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AMainCell* CellB = nullptr;

	// Axe du chemin (North/South = axe X, East/West = axe Y)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	EGridDirection PathAxis = EGridDirection::North;

	// --- Rotation visuelle (purement cosmétique, n'affecte pas la logique de grille) ---

	// Décalage de rotation (yaw, en degrés) pour les chemins sur l'axe X (Nord/Sud)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Visual")
	float YawOffsetAxisX = 90.0f;

	// Décalage de rotation (yaw, en degrés) pour les chemins sur l'axe Y (Est/Ouest)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Visual")
	float YawOffsetAxisY = 0.0f;

	// Inverse le devant et le derrière du chemin (+180°)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Visual")
	bool bFlipFacing = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SegmentComponents;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool IsLinkedToTwoCells() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	AMainCell* GetOtherCell(const AMainCell* ActualCell) const;

	// Rotation monde finale (direction + offset de l'axe + flip)
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Visual")
	FRotator ComputeVisualRotation(EGridDirection Direction) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool IsPraticable(AActor* MovingActor, FIntVector2 FromCell) const;
	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const;

	// Renvoie la cellule de destination si le chemin est praticable pour MovingActor
	UFUNCTION(BlueprintCallable, Category = "Grid")
	AMainCell* GetDestinationCell(const AMainCell* ActualCell, AActor* MovingActor = nullptr) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecutePathLogic(AMasterPawn* Pawn, FVector2D TraversedPathCoords);
	virtual void ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords);

	// Construit / étire le visuel entre CellA et CellB
	UFUNCTION(BlueprintCallable, Category = "Grid")
	void RebuildSegments();

	// Résout la liaison avec les cellules alignées et gère le découpage si une cellule est au milieu
	void ResolvePathConnections();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostActorCreated() override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void Destroyed() override;
#endif

public:
#if WITH_EDITOR
	void SnapToNearestCellInEditor();
	static void ScheduleResolveForAllPaths(UWorld* World);
#endif
};