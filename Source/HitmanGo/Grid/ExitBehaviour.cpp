#include "Grid/ExitBehaviour.h"
#include "Grid/GridManager.h"
#include "Grid/MainCellComponent.h"
#include "Pawns/HugoPawn.h"
#include "GM_PlagueTaleGo.h"

bool UExitBehaviour::CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const {
	if (!IsValid(Pawn) || !IsValid(Cell) || !IsValid(Cell->GridManager)) {
		return false;
	}
	return Pawn == Cell->GridManager->ActivePlayerPawn;
}

void UExitBehaviour::Execute(AMainCell* Cell, AMasterPawn* Pawn) {
	if (!IsValid(Cell) || !IsValid(Cell->GridManager) || !IsValid(Pawn)) {
		return;
	}

	AHugoPawn* Hugo = Cell->GridManager->ActiveHugoPawn;
	if (IsValid(Hugo) && Hugo->CurrentGridPosition != Cell->CellCoordinates && !Hugo->bIsAttachedToTarget) {
		return;
	}

	if (AGM_PlagueTaleGo* GameMode = Cell->GetWorld()->GetAuthGameMode<AGM_PlagueTaleGo>()) {
		GameMode->OnExitReached(Pawn);
	}
}
