#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OccupiableCell_Base.generated.h"

class AGridEntity_Base;
class UStaticMeshComponent;

UCLASS()
class HITMANGO_API AOccupiableCell_Base : public AActor
{
	GENERATED_BODY()

public:
	AOccupiableCell_Base();

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void Destroyed() override;
#endif

	// Un pawn arrive sur la cellule : peut-elle etre activee par lui ?
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool CanBeActivatedBy(AGridEntity_Base* Pawn);
	virtual bool CanBeActivatedBy_Implementation(AGridEntity_Base* Pawn);

	// Cette cellule est-elle une sortie dont la condition de victoire est remplie ? Faux par defaut.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	bool IsVictoryConditionMet() const;
	virtual bool IsVictoryConditionMet_Implementation() const;

	// Logique de la cellule quand un pawn l'active (piege, objectif, levier...)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid Interaction")
	void ExecuteCellLogic(AGridEntity_Base* Pawn);
	virtual void ExecuteCellLogic_Implementation(AGridEntity_Base* Pawn);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Grid")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	TObjectPtr<UStaticMeshComponent> Mesh;

};
