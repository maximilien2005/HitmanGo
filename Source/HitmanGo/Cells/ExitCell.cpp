#include "ExitCell.h"
#include "Engine/World.h"
#include "Pawns/GridEntity_Base.h"
#include "Grid/GridSubsystem_Base.h"
#include "Grid/Grid_Base.h"

bool AExitCell::IsVictoryConditionMet_Implementation() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const UGridSubsystem_Base* GridSubsystem = World->GetSubsystem<UGridSubsystem_Base>();
	if (!GridSubsystem || !IsValid(GridSubsystem->GetGrid()))
	{
		return false;
	}

	const FIntPoint CellCoordinates = GridSubsystem->GetGrid()->WorldToCell(GetActorLocation());

	bool bPlayerIsHere = false;
	int32 FriendlyPawnCount = 0;
	for (const AGridEntity_Base* Entity : GridSubsystem->GetEntitiesOnCell(CellCoordinates))
	{
		if (Entity->PawnTeam == EGridPawnTeam_Base::Player)
		{
			bPlayerIsHere = true;
			++FriendlyPawnCount;
		}
		else if (Entity->PawnTeam == EGridPawnTeam_Base::Ally)
		{
			++FriendlyPawnCount;
		}
	}

	return bPlayerIsHere && FriendlyPawnCount >= RequiredPawnCount;
}
