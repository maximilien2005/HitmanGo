#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Grid/GridTypes_Base.h"
#include "GridPath_Base.generated.h"

class AGrid_Base;
class AGridEntity_Base;
class UStaticMeshComponent;

// Chemin entre deux cellules alignees. Il s'etire pour les rejoindre (meme s'il y a des cases vides entre elles).
// Il se relie tout seul dans l'editeur (voir AGrid_Base::RefreshAllPaths).
UCLASS()
class HITMANGO_API AGridPath_Base : public AActor
{
	GENERATED_BODY()

public:
	AGridPath_Base();

	virtual void OnConstruction(const FTransform& Transform) override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	// Le chemin est-il praticable pour cet acteur depuis cette cellule ? (porte fermee, sens unique...)
	// Par defaut : praticable tant que bIsPassable est coche.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool IsPraticable(AActor* MovingActor, FIntPoint FromCell) const;
	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntPoint FromCell) const;

	// Un pawn vient d'emprunter le chemin de FromCell vers ToCell
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecutePathLogic(AGridEntity_Base* Pawn, FIntPoint FromCell, FIntPoint ToCell);
	virtual void ExecutePathLogic_Implementation(AGridEntity_Base* Pawn, FIntPoint FromCell, FIntPoint ToCell);

	bool IsPassable() const { return bIsPassable; }
	void SetPassable(const bool bPassable) { bIsPassable = bPassable; }

	bool IsResolved() const { return bIsResolved; }

	// Vrai si les deux cellules ne different que par X (Nord/Sud) ; faux si elles ne different que par Y (Est/Ouest)
	bool IsAlongX() const { return CellACoordinates.Y == CellBCoordinates.Y; }

	// Direction de la cellule A vers la cellule B : Nord (axe X) ou Est (axe Y)
	EGridDirection_Base GetDirectionFromAToB() const;

	// L'autre extremite du chemin
	FIntPoint GetOtherCell(FIntPoint FromCellCoordinates) const;

	// Relie le chemin aux deux cellules : se place au milieu, se tourne et s'etire
	void SetSpan(const AGrid_Base& Grid, FIntPoint NewCellACoordinates, FIntPoint NewCellBCoordinates);

	// Le chemin n'est plus relie a rien (il reprend sa taille de base)
	void ClearSpan();

	// Etire le Mesh sur l'axe StretchAxis : taille de base du Mesh (celle reglee dans la classe) x nombre de cases vides couvertes (1 minimum)
	void ApplyStretch();

	void CopySettingsFrom(const AGridPath_Base& OtherPath);

	// Les deux cellules reliees (A = coordonnee la plus petite). Renseignees automatiquement.
	UPROPERTY(VisibleAnywhere, Category = "Grid | Span")
	bool bIsResolved = false;

	UPROPERTY(VisibleAnywhere, Category = "Grid | Span")
	FIntPoint CellACoordinates = FIntPoint(0, 0);

	UPROPERTY(VisibleAnywhere, Category = "Grid | Span")
	FIntPoint CellBCoordinates = FIntPoint(0, 0);

	// Nombre de cases vides entre les deux cellules (0 = cellules voisines)
	UPROPERTY(VisibleAnywhere, Category = "Grid | Span")
	int32 EmptySlots = 0;

	// Axe du Mesh qui s'etire le long du chemin. A changer si ton modele 3D n'est pas oriente comme le cube de base
	// (le mesh s'allonge sur le cote au lieu de s'allonger dans le sens du chemin).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Visual")
	EGridPathStretchAxis_Base StretchAxis = EGridPathStretchAxis_Base::MeshX;

protected:
	// Appelee quand le chemin vient d'etre (re)lie ou delie : les sous-classes peuvent mettre a jour leur visuel
	virtual void OnSpanApplied();

	UPROPERTY(VisibleAnywhere, Category = "Grid")
	TObjectPtr<USceneComponent> Root;

	// Son scale (dans la classe / le Blueprint) est la taille "pour 1 case" ; l'axe choisi par StretchAxis est multiplie par le nombre de cases vides.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Grid")
	bool bIsPassable = true;
};
