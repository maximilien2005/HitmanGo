#pragma once

#include "CoreMinimal.h"
#include "Grid/MainCellComponent.h"
#include "LeverCell.generated.h"

class ADoorPath;

UCLASS(Blueprintable)
class HITMANGO_API ALeverCell : public AMainCell {
	GENERATED_BODY()

protected:
	virtual bool CanBeActivatedBy_Implementation(AMasterPawn* Pawn) override;
	virtual void ExecuteCellLogic_Implementation(AMasterPawn* Pawn) override;

private:
	void CollectLinkedDoors();

	void SetLinkedDoorsOpen(bool bOpen);

	UPROPERTY(VisibleAnywhere, Transient, Category = "Door")
	TArray<TObjectPtr<ADoorPath>> LinkedDoors;

	bool bDoorsCollected = false;
};