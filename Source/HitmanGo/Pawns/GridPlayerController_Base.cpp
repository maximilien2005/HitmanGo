#include "GridPlayerController_Base.h"
#include "Engine/World.h"
#include "Grid/GridSubsystem_Base.h"
#include "Pawns/GridEntity_Base.h"

bool AGridPlayerController_Base::IsInputLocked() const
{
	if (bIsTurnInProgress)
	{
		return true;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return true;
	}

	const UGridSubsystem_Base* GridSubsystem = World->GetSubsystem<UGridSubsystem_Base>();
	return GridSubsystem && GridSubsystem->IsAnyPawnMoving();
}

bool AGridPlayerController_Base::TryMovePlayer(const EGridDirection_Base Direction)
{
	AGridEntity_Base* PlayerPawn = Cast<AGridEntity_Base>(GetPawn());
	if (!IsValid(PlayerPawn) || IsInputLocked())
	{
		return false;
	}

	if (!PlayerPawn->MoveInDirection(Direction, false))
	{
		return false;
	}

	bIsTurnInProgress = true;

	if (PlayerPawn->bIsMovingSmoothly)
	{
		// Les PNJ jouent quand le pion du joueur est arrive
		PlayerPawn->OnMovementFinished.AddUniqueDynamic(this, &AGridPlayerController_Base::HandlePlayerMovementFinished);
		return true;
	}

	FinishPlayerTurn();
	return true;
}

void AGridPlayerController_Base::HandlePlayerMovementFinished(AGridEntity_Base* FinishedPawn)
{
	if (IsValid(FinishedPawn))
	{
		FinishedPawn->OnMovementFinished.RemoveDynamic(this, &AGridPlayerController_Base::HandlePlayerMovementFinished);
	}
	FinishPlayerTurn();
}

void AGridPlayerController_Base::FinishPlayerTurn()
{
	UWorld* World = GetWorld();
	if (World)
	{
		UGridSubsystem_Base* GridSubsystem = World->GetSubsystem<UGridSubsystem_Base>();
		if (GridSubsystem)
		{
			//GridSubsystem->RunNpcTurn();
		}
	}
	bIsTurnInProgress = false;
}
