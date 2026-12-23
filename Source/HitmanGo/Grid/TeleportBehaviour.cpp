#include "Grid/TeleportBehaviour.h"
#include "Grid/GridManager.h"
#include "Grid/MainCellComponent.h"
#include "Pawns/PlayerPawn.h"

// Vrai pendant un échange : une case d'arrivée ne doit pas relancer une téléportation
static bool bSwapInProgress = false;

UTeleportBehaviour::UTeleportBehaviour() {
	Teleportable.AcceptedTeams = { EPawnTeam::Ally };
}

bool UTeleportBehaviour::CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const {
	return IsValid(Pawn) && Pawn->IsA<APlayerPawn>();
}

void UTeleportBehaviour::Execute(AMainCell* Cell, AMasterPawn* Pawn) {
	if (bSwapInProgress || !IsValid(Cell) || !IsValid(Cell->GridManager)) {
		return;
	}

	AGridManager* GridManager = Cell->GridManager;
	const FIntVector2 Source = Cell->CellCoordinates;
	const FIntVector2 Target = Cell->TargetPosition;
	if (Source == Target || !GridManager->RuntimeCells.Contains(Target)) {
		return;
	}

	// Les deux groupes sont relevés AVANT toute téléportation : personne ne fait l'aller-retour
	const TArray<AMasterPawn*> Departing = GetTeleportablePawns(GridManager, Source);
	const TArray<AMasterPawn*> Returning = GetTeleportablePawns(GridManager, Target);
	if (Departing.IsEmpty() && Returning.IsEmpty()) {
		return;
	}

	TGuardValue<bool> SwapGuard(bSwapInProgress, true);

	for (AMasterPawn* DepartingPawn : Departing) {
		DepartingPawn->TeleportToCell(Target, false);
	}
	for (AMasterPawn* ReturningPawn : Returning) {
		ReturningPawn->TeleportToCell(Source, false);
	}

	GridManager->RefreshCellPawnOffsets(Source, true);
	GridManager->RefreshCellPawnOffsets(Target, true);

	// Une fois l'échange terminé, chaque pion active sa case d'arrivée
	for (AMasterPawn* DepartingPawn : Departing) {
		GridManager->TriggerCell(Target, DepartingPawn);
	}
	for (AMasterPawn* ReturningPawn : Returning) {
		GridManager->TriggerCell(Source, ReturningPawn);
	}
}

TArray<AMasterPawn*> UTeleportBehaviour::GetTeleportablePawns(const AGridManager* GridManager, FIntVector2 Coords) const {
	TArray<AMasterPawn*> Result;
	for (AMasterPawn* PawnOnCell : GridManager->GetPawnsOnCell(Coords)) {
		if (Teleportable.Accepts(PawnOnCell)) {
			Result.Add(PawnOnCell);
		}
	}
	return Result;
}
