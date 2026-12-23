#include "Pawns/HugoPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Grid/GridManager.h"

AHugoPawn::AHugoPawn() {
	PawnTeam = EPawnTeam::Ally;
}

void AHugoPawn::SetLinkedTarget(AMasterPawn* NewTarget) {
	if (IsValid(LinkedTargetPawn)) {
		LinkedTargetPawn->OnPawnMovedToCell.RemoveDynamic(this, &AHugoPawn::HandleTargetMoved);
		LinkedTargetPawn->OnPawnTeleported.RemoveDynamic(this, &AHugoPawn::HandleTargetTeleported);
		LinkedTargetPawn->OnPawnRotated.RemoveDynamic(this, &AHugoPawn::HandleTargetRotated);
	}

	LinkedTargetPawn = NewTarget;

	if (IsValid(LinkedTargetPawn)) {
		LinkedTargetPawn->OnPawnMovedToCell.AddDynamic(this, &AHugoPawn::HandleTargetMoved);
		LinkedTargetPawn->OnPawnTeleported.AddDynamic(this, &AHugoPawn::HandleTargetTeleported);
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

void AHugoPawn::HandleTargetTeleported(AMasterPawn* TeleportedTarget, FIntVector2 NewTargetCoords) {
	if (!IsValid(TeleportedTarget) || TeleportedTarget != LinkedTargetPawn) {
		return;
	}

	// Hugo ne marche pas vers la destination : il vérifie seulement s'ils sont encore sur la même case
	RefreshAttachmentState(true);
}

void AHugoPawn::HandleTargetRotated(AMasterPawn* RotatedTarget, EGridDirection NewTargetDirection) {
	if (!IsValid(RotatedTarget) || RotatedTarget != LinkedTargetPawn || !bIsAttachedToTarget) {
		return;
	}

	Super::SetFacingDirection(NewTargetDirection);
}

void AHugoPawn::ExecutePawnTurn() {
	// Hugo suit sa cible automatiquement via ses événements ; il n'agit pas seul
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

void AHugoPawn::TeleportToCell(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell) {
	Super::TeleportToCell(TargetCellCoords, bTriggerDestinationCell);
	RefreshAttachmentState(true);
}