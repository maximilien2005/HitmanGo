#include "TeleportCellComponent.h"
#include "GridManager.h"
#include "Pawns/MasterPawn.h"

bool ATeleportCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return IsValid(Pawn) && IsValid(GridManager);
}

void ATeleportCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn) || !IsValid(GridManager)) {
		return;
	}

	if (TargetPosition != CellCoordinates) {
		Pawn->TeleportToCell(TargetPosition, false);
	}
}