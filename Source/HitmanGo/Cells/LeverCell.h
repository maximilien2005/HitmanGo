#pragma once

#include "CoreMinimal.h"
#include "Cells/OccupiableCell_Base.h"
#include "LeverCell.generated.h"

class ADoorPath;

// Levier : seul Hugo peut l'actionner. Il ouvre les portes placees sur un chemin qui part de sa cellule.
UCLASS(Blueprintable)
class HITMANGO_API ALeverCell : public AOccupiableCell_Base
{
	GENERATED_BODY()

protected:
	virtual bool CanBeActivatedBy_Implementation(AGridEntity_Base* Pawn) override;
	virtual void ExecuteCellLogic_Implementation(AGridEntity_Base* Pawn) override;

private:
	void CollectLinkedDoors();

	void SetLinkedDoorsOpen(bool bOpen);

	UPROPERTY(VisibleAnywhere, Transient, Category = "Door")
	TArray<TObjectPtr<ADoorPath>> LinkedDoors;

	bool bDoorsCollected = false;
};
