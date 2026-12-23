#pragma once

#include "CoreMinimal.h"
#include "Pawns/MasterPawn.h"
#include "HugoPawn.generated.h"

/**
 * Pion spécial (Hugo) :
 * - Reste totalement immobile et ne tourne pas s'il est séparé de sa cible.
 * - S'attache automatiquement dès qu'ils partagent la même case, et suit ses déplacements et rotations.
 */
UCLASS()
class HITMANGO_API AHugoPawn : public AMasterPawn
{
	GENERATED_BODY()

public:
	AHugoPawn();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hugo")
	TObjectPtr<AMasterPawn> LinkedTargetPawn = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hugo")
	bool bIsAttachedToTarget = false;

	UFUNCTION(BlueprintCallable, Category = "Hugo")
	void SetLinkedTarget(AMasterPawn* NewTarget);

	virtual void InitializePawnOnGrid(FIntVector2 StartPosition, EGridDirection StartDirection, AGridManager* Manager) override;
	virtual void ExecutePawnTurn() override;
	virtual void SetFacingDirection(EGridDirection NewDirection) override;
	virtual bool MoveToCell(FIntVector2 TargetCellCoords) override;
	virtual void TeleportToCell(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell = false) override;

protected:
	void RefreshAttachmentState(bool bSnapOffset);

	UFUNCTION()
	void HandleTargetMoved(AMasterPawn* MovedTarget, FIntVector2 NewTargetCoords);

	UFUNCTION()
	void HandleTargetTeleported(AMasterPawn* TeleportedTarget, FIntVector2 NewTargetCoords);

	UFUNCTION()
	void HandleTargetRotated(AMasterPawn* RotatedTarget, EGridDirection NewTargetDirection);
};