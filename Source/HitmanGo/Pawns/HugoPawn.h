#pragma once

#include "CoreMinimal.h"
#include "Pawns/MasterPawn.h"
#include "HugoPawn.generated.h"

/**
 * Pion spécial (Hugo) :
 * - Reste totalement immobile s'il est séparé de sa cible.
 * - S'attache automatiquement dès qu'ils partagent la même case, et suit ses déplacements.
 * - Garde son orientation de départ ; ne se tourne que vers une porte qu'il déverrouille.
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

	UFUNCTION(BlueprintCallable, Category = "Hugo")
	void QueueTeleport(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell);

	UFUNCTION(BlueprintCallable, Category = "Hugo")
	void LookTowards(EGridDirection Direction);

	UFUNCTION(BlueprintCallable, Category = "Hugo")
	void ResetFacing();

	virtual void InitializePawnOnGrid(FIntVector2 StartPosition, EGridDirection StartDirection, AGridManager* Manager) override;
	virtual void ExecutePawnTurn() override;
	virtual void SetFacingDirection(EGridDirection NewDirection) override;
	virtual bool MoveToCell(FIntVector2 TargetCellCoords) override;
	virtual void TeleportToCell(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell = false, bool bAnimate = false) override;

protected:
	void RefreshAttachmentState(bool bSnapOffset);

	UFUNCTION()
	void HandleTargetMoved(AMasterPawn* MovedTarget, FIntVector2 NewTargetCoords);

private:
	EGridDirection BaseDirection = EGridDirection::South;

	bool bHasPendingTeleport = false;
	bool bPendingTeleportTriggersCell = false;
	FIntVector2 PendingTeleportCell = FIntVector2(0, 0);
};