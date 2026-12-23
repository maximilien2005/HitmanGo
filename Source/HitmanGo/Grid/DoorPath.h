#pragma once

#include "CoreMinimal.h"
#include "Grid/MainPathComponent.h"
#include "DoorPath.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UDoorBehaviour;

UCLASS(Blueprintable)
class HITMANGO_API ADoorPath : public AMainPath {
	GENERATED_BODY()

public:
	ADoorPath();

	// Ouvre la porte (définitif)
	UFUNCTION(BlueprintCallable, Category = "Door")
	void SetDoorOpen();

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsDoorOpen() const;

	// Appelée par UDoorBehaviour quand l'état change
	void NotifyDoorStateChanged(bool bNewIsOpen) { OnDoorStateChanged(bNewIsOpen); }

	virtual void RebuildSegments() override;
	virtual void OnGridLayoutChanged(const AMainCell* IgnoredCell) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	// Le BP joue les animations (planche puis porte). Aucun corps C++.
	UFUNCTION(BlueprintImplementableEvent, Category = "Door")
	void OnDoorStateChanged(bool bNewIsOpen);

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

	UDoorBehaviour* FindDoorBehaviour() const;

	// Cherche une case avec un ULeverBehaviour sur A ou B. Renvoie false si aucune.
	bool FindLeverCell(FIntVector2& OutLeverCell, const AMainCell* IgnoredCell) const;
};
