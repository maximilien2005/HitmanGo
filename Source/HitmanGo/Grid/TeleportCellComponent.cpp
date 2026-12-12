#include "TeleportCellComponent.h"
#include "GridManager.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Pawns/HugoPawn.h"

bool ATeleportCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return (IsValid(Pawn) && IsValid(GridManager) && Pawn->IsA<APlayerPawn>());
}

void ATeleportCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn) || !IsValid(GridManager) || !IsValid(GridManager->ActiveHugoPawn)) {
		return;
	}

	AHugoPawn* Hugo = GridManager->ActiveHugoPawn;
	if (Hugo->bIsAttachedToTarget && TargetPosition != CellCoordinates) {
		Hugo->QueueTeleport(TargetPosition, true);
	}
	else if (!Hugo->bIsAttachedToTarget && Hugo->CurrentGridPosition == TargetPosition) {
		Hugo->QueueTeleport(CellCoordinates, false);
	}
}