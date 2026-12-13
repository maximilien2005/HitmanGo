#pragma once

#include "CoreMinimal.h"
#include "Path/GridPath_Base.h"
#include "DoorPath.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class HITMANGO_API ADoorPath : public AGridPath_Base
{
	GENERATED_BODY()

public:
	ADoorPath();

	// Ouvre la porte (definitif). Appelee par ALeverCell.
	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetDoorOpen();

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsDoorOpen() const { return bIsOpen; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntPoint FromCell) const override;

	// Le chemin vient d'etre (re)lie : la porte se retourne vers son levier
	virtual void OnSpanApplied() override;

	// Le BP joue les animations (planche puis porte). Aucun corps C++.
	UFUNCTION(BlueprintImplementableEvent, Category = "Door")
	void OnDoorStateChanged(bool bNewIsOpen);

	// Etat de depart, reglable par porte dans le niveau. Modifie en jeu uniquement via SetDoorOpen.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	bool bIsOpen = false;

	// Pivot de l'ensemble, oriente vers le levier
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> DoorRoot;

	// Cadre + supports de la planche (statique)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FrameMesh;

	// Planche qui bloque la porte, retiree par l'animation
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlankMesh;

	// Porte + poignee, animee en rotation (pivot regle dans le BP)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

private:
	// Tourne DoorRoot pour que son +Y local pointe vers le levier (vers la cellule B si aucun levier)
	void UpdateDoorOrientation();

	// Cherche une ALeverCell posee sur la cellule A ou B. Renvoie false si aucune.
	bool FindLeverCell(FIntPoint& OutLeverCell) const;
};
