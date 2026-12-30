#include "Grid/TeleportBehaviour.h"
#include "Grid/GridManager.h"
#include "Grid/MainCellComponent.h"
#include "Pawns/PlayerPawn.h"

UTeleportBehaviour::UTeleportBehaviour() {
	Teleportable.AcceptedTeams = { EPawnTeam::Ally };
}

bool UTeleportBehaviour::CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const {
	// Arriver par téléportation n'en relance pas une
	return IsValid(Pawn) && Pawn->IsA<APlayerPawn>() && !Pawn->bArrivingByTeleport;
}

void UTeleportBehaviour::Execute(AMainCell* Cell, AMasterPawn* Pawn) {
	if (!IsValid(Cell) || !IsValid(Cell->GridManager)) {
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

	// Chaque pion activera sa case d'arrivée une fois sorti du sol
	for (AMasterPawn* DepartingPawn : Departing) {
		DepartingPawn->TeleportToCell(Target, true);
	}
	for (AMasterPawn* ReturningPawn : Returning) {
		ReturningPawn->TeleportToCell(Source, true);
	}

	GridManager->RefreshCellPawnOffsets(Source, true);
	GridManager->RefreshCellPawnOffsets(Target, true);

	if (!bFocusCamera) {
		return;
	}
	AMasterPawn* FocusedPawn = nullptr;
	if (!Departing.IsEmpty()) {
		FocusedPawn = Departing[0];
	}
	else {
		FocusedPawn = Returning[0];
	}
	Cell->GetWorld()->GetSubsystem<UCameraFocusSubsystem>()->FocusOn(FocusedPawn, CameraFocus);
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
