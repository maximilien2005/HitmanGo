#include "Pawns/HugoPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Grid/GridManager.h"

AHugoPawn::AHugoPawn() {
	PawnTeam = EPawnTeam::Ally;
}

void AHugoPawn::SetLinkedTarget(AMasterPawn* NewTarget) {
	if (IsValid(LinkedTargetPawn)) {
		LinkedTargetPawn->OnPawnMovedToCell.RemoveDynamic(this, &AHugoPawn::HandleTargetMoved);
		LinkedTargetPawn->OnPawnRotated.RemoveDynamic(this, &AHugoPawn::HandleTargetRotated);
	}

	LinkedTargetPawn = NewTarget;

	if (IsValid(LinkedTargetPawn)) {
		LinkedTargetPawn->OnPawnMovedToCell.AddDynamic(this, &AHugoPawn::HandleTargetMoved);
		LinkedTargetPawn->OnPawnRotated.AddDynamic(this, &AHugoPawn::HandleTargetRotated);
	}

	RefreshAttachmentState(true);
}

void AHugoPawn::InitializePawnOnGrid(FIntVector2 StartPosition, EGridDirection StartDirection, AGridManager* Manager) {
	Super::InitializePawnOnGrid(StartPosition, StartDirection, Manager);

	if (IsValid(LinkedTargetPawn)) {
		SetLinkedTarget(LinkedTargetPawn);
		return;
	}

	if (IsValid(GridManager) && IsValid(GridManager->ActivePlayerPawn)) {
		SetLinkedTarget(GridManager->ActivePlayerPawn);
		return;
	}

	RefreshAttachmentState(true);
}

void AHugoPawn::RefreshAttachmentState(bool bSnapOffset) {
	if (!IsValid(LinkedTargetPawn)) {
		bIsAttachedToTarget = false;
		return;
	}

	bIsAttachedToTarget = (CurrentGridPosition == LinkedTargetPawn->CurrentGridPosition);

	if (bIsAttachedToTarget) {
		Super::SetFacingDirection(LinkedTargetPawn->CurrentDirection);
		if (IsValid(GridManager)) {
			GridManager->RefreshCellPawnOffsets(CurrentGridPosition, bSnapOffset);
		}
	}
}

void AHugoPawn::HandleTargetMoved(AMasterPawn* MovedTarget, FIntVector2 NewTargetCoords) {
	if (!IsValid(MovedTarget) || MovedTarget != LinkedTargetPawn) {
		return;
	}

	if (!bIsAttachedToTarget) {
		if (CurrentGridPosition == NewTargetCoords) {
			bIsAttachedToTarget = true;
			Super::SetFacingDirection(MovedTarget->CurrentDirection);
			if (IsValid(GridManager)) {
				GridManager->RefreshCellPawnOffsets(CurrentGridPosition, false);
			}
		}
		return;
	}

	Super::MoveToCell(NewTargetCoords);
}

void AHugoPawn::HandleTargetRotated(AMasterPawn* RotatedTarget, EGridDirection NewTargetDirection) {
	if (!IsValid(RotatedTarget) || RotatedTarget != LinkedTargetPawn || !bIsAttachedToTarget) {
		return;
	}

	Super::SetFacingDirection(NewTargetDirection);
}

void AHugoPawn::QueueTeleport(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell) {
	bHasPendingTeleport = true;
	PendingTeleportCell = TargetCellCoords;
	bPendingTeleportTriggersCell = bTriggerDestinationCell;
}

void AHugoPawn::ExecutePawnTurn() {
	if (!bHasPendingTeleport) {
		return;
	}

	bHasPendingTeleport = false;
	TeleportToCell(PendingTeleportCell, bPendingTeleportTriggersCell, true);
}

void AHugoPawn::SetFacingDirection(EGridDirection NewDirection) {
	if (!bIsAttachedToTarget) {
		return;
	}
	Super::SetFacingDirection(NewDirection);
}

bool AHugoPawn::MoveToCell(FIntVector2 TargetCellCoords) {
	if (!bIsAttachedToTarget) {
		return false;
	}
	return Super::MoveToCell(TargetCellCoords);
}

void AHugoPawn::TeleportToCell(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell, bool bAnimate) {
	Super::TeleportToCell(TargetCellCoords, bTriggerDestinationCell, bAnimate);
	RefreshAttachmentState(!bAnimate);
}