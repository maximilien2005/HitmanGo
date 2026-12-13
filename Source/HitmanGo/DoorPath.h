#pragma once

#include "CoreMinimal.h"
#include "Grid/MainPathComponent.h"
#include "DoorPath.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class HITMANGO_API ADoorPath : public AMainPath {
	GENERATED_BODY()

public:
	ADoorPath();

	// Ouvre la porte (définitif). Appelée par ULeverComponent.
	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetDoorOpen();

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsDoorOpen() const { return bIsOpen; }

	virtual void RebuildSegments() override;
	virtual void OnGridLayoutChanged(const AMainCell* IgnoredCell) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const override;

	// Le BP joue les animations (planche puis porte). Aucun corps C++.
	UFUNCTION(BlueprintImplementableEvent, Category = "Door")
	void OnDoorStateChanged(bool bNewIsOpen);

	// État de départ, réglable par porte dans le niveau. Modifié en jeu uniquement via SetDoorOpen.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	bool bIsOpen = false;

	// Pivot de l'ensemble, orienté vers le levier
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> DoorRoot;

	// Cadre + supports de la planche (statique)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FrameMesh;

	// Planche qui bloque la porte, retirée par l'animation
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlankMesh;

	// Porte + poignée, animée en rotation (pivot réglé dans le BP)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

private:
	// Tourne DoorRoot pour que son +Y local pointe vers le levier (vers B si aucun levier)
	void UpdateDoorOrientation(const AMainCell* IgnoredCell = nullptr);

	// Cherche une case avec un ULeverComponent sur A ou B. Renvoie false si aucune.
	bool FindLeverCell(FIntVector2& OutLeverCell, const AMainCell* IgnoredCell) const;
};
