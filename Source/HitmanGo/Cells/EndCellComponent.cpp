#include "EndCellComponent.h"
#include "GM_PlagueTaleGo.h"
#include "Grid/GridManager.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/HugoPawn.h"
bool AEndCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn) || !IsValid(GridManager)) {
		return false;
	}
	return Pawn == GridManager->ActivePlayerPawn;
}

void AEndCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn) || !IsValid(GridManager)) {
		return;
	}

	AHugoPawn* Hugo = GridManager->ActiveHugoPawn;
	if (IsValid(Hugo) &&
		Hugo->CurrentGridPosition != CellCoordinates &&
		!Hugo->bIsAttachedToTarget) {
		return;
	}

	if (AGM_PlagueTaleGo* GameMode = GetWorld()->GetAuthGameMode<AGM_PlagueTaleGo>()) {
		GameMode->OnExitReached(Pawn);
	}
}