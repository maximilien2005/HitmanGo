#include "Grid/LeverBehaviour.h"
#include "Grid/GridManager.h"
#include "Grid/MainCellComponent.h"
#include "Grid/MainPathComponent.h"
#include "HitmanGo.h"

ULeverBehaviour::ULeverBehaviour() {
	Activators.AcceptedTeams = { EPawnTeam::Player, EPawnTeam::Ally };
}

bool ULeverBehaviour::CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const {
	return Activators.Accepts(Pawn);
}

void ULeverBehaviour::Execute(AMainCell* Cell, AMasterPawn* Pawn) {
	if (!IsValid(Cell) || !IsValid(Cell->GridManager) || !IsValid(Pawn)) {
		return;
	}

	bool bHasLooked = false;
	for (AMainPath* Path : TargetPaths) {
		if (!ensure(IsValid(Path))) {
			continue;
		}

		if (!Path->ReceiveSignal(Pawn)) {
			UE_LOG(LogHitmanGo, Log, TEXT("Levier %s : le chemin %s n'a pas réagi"), *GetNameSafe(Cell), *GetNameSafe(Path));
			continue;
		}

		// Le pion ne se tourne que vers un chemin qui part de sa case
		FIntVector2 OtherCell;
		if (Path->GridCellPositionA == Cell->CellCoordinates) {
			OtherCell = Path->GridCellPositionB;
		}
		else if (Path->GridCellPositionB == Cell->CellCoordinates) {
			OtherCell = Path->GridCellPositionA;
		}
		else {
			continue;
		}

		EGridDirection Direction;
		if (!bHasLooked && Cell->GridManager->GetDirectionBetweenCells(Cell->CellCoordinates, OtherCell, Direction)) {
			Pawn->LookTowards(Direction);
			bHasLooked = true;
		}
	}
}
