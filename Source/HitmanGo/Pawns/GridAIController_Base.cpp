#include "GridAIController_Base.h"
#include "Pawns/GridEntity_Base.h"

void AGridAIController_Base::ExecuteTurn_Implementation()
{
	AGridEntity_Base* ControlledPawn = Cast<AGridEntity_Base>(GetPawn());
	if (IsValid(ControlledPawn))
	{
		ControlledPawn->ExecutePawnTurn();
	}
}
