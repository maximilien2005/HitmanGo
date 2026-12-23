#include "Grid/GridCellBehaviour.h"
#include "Pawns/MasterPawn.h"

bool UGridCellBehaviour::CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const {
	return IsValid(Pawn);
}
