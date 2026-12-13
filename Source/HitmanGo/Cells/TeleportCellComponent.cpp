#include "TeleportCellComponent.h"
#include "Grid/GridManager.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Pawns/HugoPawn.h"

bool ATeleportCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return (IsValid(Pawn) && IsValid(GridManager) && Pawn->IsA<APlayerPawn>());
}

void ATeleportCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn) || !IsValid(GridManager)) {
		return;
	}

	if (GridManager->ActiveHugoPawn->bIsAttachedToTarget && TargetPosition != CellCoordinates) {
		GridManager->ActiveHugoPawn->TeleportToCell(TargetPosition, true);
	}
	else if (!GridManager->ActiveHugoPawn->bIsAttachedToTarget && GridManager->ActiveHugoPawn->CurrentGridPosition == TargetPosition)
	{
		GridManager->ActiveHugoPawn->TeleportToCell(CellCoordinates, false);
	}
}