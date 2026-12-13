#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GridTypes_Base.h"
#include "Grid_Base.generated.h"

class AOccupiableCell_Base;
class UCameraComponent;
class UInstancedStaticMeshComponent;

UCLASS()
class HITMANGO_API AGrid_Base : public AActor
{
	GENERATED_BODY()

public:
	AGrid_Base();

	virtual void OnConstruction(const FTransform& Transform) override;

	// Espacement entre les centres de deux cellules voisines, sur l'axe X (Nord / Sud) et sur l'axe Y (Est / Ouest)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1"))
	float CellSizeX = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1"))
	float CellSizeY = 100.f;

	// Sert uniquement a cadrer la camera : aucune limite de taille de grille (on peut poser des cellules n'importe ou)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "1"))
	FIntPoint Dimensions = FIntPoint(10, 10);

	// Marge gardee entre les slots et le bord de la cellule (quand plusieurs entites partagent une case)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid", meta = (ClampMin = "0"))
	float SlotPadding = 8.f;

	// Nombre maximum de cases vides qu'un chemin peut enjamber entre deux cellules (limite de perf)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid | Paths", meta = (ClampMin = "0"))
	int32 MaxEmptySlots = 5;

	// Le joueur regarde le plateau par la camera de la grille (sinon : la camera de son pawn)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid | Camera")
	bool bPlayerUsesGridCamera = true;

	// Hauteur de la surbrillance au-dessus de la cellule
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid | Highlight")
	float HighlightHeightOffset = 2.f;

	// Tailles de case avec lesquelles les acteurs du niveau sont actuellement places (sert a les replacer quand elles changent)
	UPROPERTY()
	float AppliedCellSizeX = 100.f;

	UPROPERTY()
	float AppliedCellSizeY = 100.f;

	UPROPERTY()
	bool bAppliedCellSizesInitialized = false;

	// Centre de la cellule dans le monde. LocalOffset = decalage dans le repere de la grille
	// (X / Y dans la cellule, Z = hauteur au-dessus de la grille ; par defaut a la hauteur de la grille).
	FVector CellToWorld(FIntPoint Cell, const FVector& LocalOffset = FVector::ZeroVector) const;
	FIntPoint WorldToCell(const FVector& WorldLocation) const;

	// Surbrillance des cellules atteignables : un mesh instancie par cellule.
	// A regler : le mesh et le materiau se mettent sur le composant HighlightInstancedMesh (dans un Blueprint enfant de la grille).
	UFUNCTION(BlueprintCallable, Category = "Grid | Highlight")
	void AddCellHighlight(FIntPoint Cell, float HeightAboveGrid = 0.f);

	UFUNCTION(BlueprintCallable, Category = "Grid | Highlight")
	void ClearCellHighlights();

	// Hauteur d'une position au-dessus de la grille (dans le repere de la grille). Chaque acteur garde la sienne.
	float GetHeightAboveGrid(const FVector& WorldLocation) const;

	// Repere de la grille (position + rotation de l'acteur grille)
	FVector LocalToWorld(const FVector& LocalLocation) const;
	FVector WorldToLocal(const FVector& WorldLocation) const;

	// Direction <-> rotation monde (Nord = axe X de la grille, Est = axe Y)
	FRotator DirectionToWorldRotation(EGridDirection_Base Direction) const;
	EGridDirection_Base WorldRotationToDirection(const FRotator& WorldRotation) const;

	// --- Slots : plusieurs entites sur une meme cellule ---
	// Decalage (dans le repere de la grille, par rapport au centre de la cellule) du slot SlotIndex parmi TotalEntities entites.
	FVector ComputeSlotOffset(int32 SlotIndex, int32 TotalEntities) const;
	// Distance entre deux slots voisins (sur X puis sur Y) pour TotalEntities entites
	float GetSlotStepX(int32 TotalEntities) const;
	float GetSlotStepY(int32 TotalEntities) const;

	//Statric functio nto get the first grid of the world (or nullptr if empty) :
	static AGrid_Base* FindInWorld(UWorld* World);

	// Met l'acteur (cellule, chemin, entite) en enfant de la grille, sans le deplacer
	static void AttachActorToGrid(AActor& Actor);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	// Une taille de case a change : replace les cellules, les entites et les chemins (anciennes tailles en parametre)
	void ApplyCellSizeChange(float OldCellSizeX, float OldCellSizeY);

	// Place la cellule au centre de sa case, en gardant sa hauteur.
	// Deux cellules ne peuvent pas etre voisines (il faut au moins une case vide entre elles pour le chemin) :
	// si la case est trop proche d'une autre cellule, la cellule est placee sur la case libre valide la plus proche.
	static void SnapCellToGrid(AOccupiableCell_Base& CellActor);

	// Met toutes les cellules, tous les chemins et toutes les entites du niveau en enfant de la grille
	static void AttachAllToGrid(UWorld* World, const AActor* IgnoredActor = nullptr);

	// Replace toutes les entites du niveau : centre de leur cellule + decalage de slot si elles sont plusieurs.
	static void RefreshEntitySlots(UWorld* World);

	// Remet tous les chemins d'aplomb :
	//  - un chemin deja relie se recale sur ses cellules (une cellule supprimee -> il s'etire vers la suivante),
	//  - si des cellules se trouvent maintenant au milieu, il se coupe en plusieurs chemins,
	//  - un chemin pas encore relie (pose ou deplace a la main) cherche les deux cellules les plus proches sur son axe,
	//  - deux chemins qui relient les memes cellules : le second est supprime.
	// IgnoredCell : cellule en cours de suppression a ne pas compter.
	static void RefreshAllPaths(UWorld* World, const AActor* IgnoredCell = nullptr);
#endif

protected:
	UPROPERTY(VisibleAnywhere, Category = "Grid")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> HighlightInstancedMesh;

	UPROPERTY(VisibleAnywhere, Category = "Grid")
	TObjectPtr<UCameraComponent> Camera;
};
