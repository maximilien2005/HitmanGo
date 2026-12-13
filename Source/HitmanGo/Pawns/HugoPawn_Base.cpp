#include "HugoPawn_Base.h"
#include "Grid/GridSubsystem_Base.h"

AHugoPawn_Base::AHugoPawn_Base()
{
	ConfigureAsPawn();
	PawnTeam = EGridPawnTeam_Base::Ally;
}

void AHugoPawn_Base::SetLinkedTarget(AGridEntity_Base* NewTarget)
{
	if (IsValid(LinkedTargetPawn))
	{
		LinkedTargetPawn->OnPawnMovedToCell.RemoveDynamic(this, &AHugoPawn_Base::HandleTargetMoved);
		LinkedTargetPawn->OnPawnRotated.RemoveDynamic(this, &AHugoPawn_Base::HandleTargetRotated);
	}

	LinkedTargetPawn = NewTarget;

	if (IsValid(LinkedTargetPawn))
	{
		LinkedTargetPawn->OnPawnMovedToCell.AddDynamic(this, &AHugoPawn_Base::HandleTargetMoved);
		LinkedTargetPawn->OnPawnRotated.AddDynamic(this, &AHugoPawn_Base::HandleTargetRotated);
	}

	RefreshAttachmentState(true);
}

void AHugoPawn_Base::InitializePawnOnGrid(const FIntPoint StartPosition, const EGridDirection_Base StartDirection)
{
	Super::InitializePawnOnGrid(StartPosition, StartDirection);

	if (IsValid(LinkedTargetPawn))
	{
		SetLinkedTarget(LinkedTargetPawn);
		return;
	}

	const UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
	if (GridSubsystem && IsValid(GridSubsystem->PlayerPawn))
	{
		SetLinkedTarget(GridSubsystem->PlayerPawn);
		return;
	}

	RefreshAttachmentState(true);
}

void AHugoPawn_Base::RefreshAttachmentState(const bool bSnapOffset)
{
	if (!IsValid(LinkedTargetPawn))
	{
		bIsAttachedToTarget = false;
		return;
	}

	bIsAttachedToTarget = (CurrentGridPosition == LinkedTargetPawn->CurrentGridPosition);

	if (bIsAttachedToTarget)
	{
		Super::SetFacingDirection(LinkedTargetPawn->CurrentDirection);

		UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
		if (GridSubsystem)
		{
			GridSubsystem->RefreshCellSlots(CurrentGridPosition, bSnapOffset);
		}
	}
}

void AHugoPawn_Base::HandleTargetMoved(AGridEntity_Base* MovedTarget, const FIntPoint NewTargetCoordinates)
{
	if (!IsValid(MovedTarget) || MovedTarget != LinkedTargetPawn)
	{
		return;
	}

	if (!bIsAttachedToTarget)
	{
		if (CurrentGridPosition == NewTargetCoordinates)
		{
			bIsAttachedToTarget = true;
			Super::SetFacingDirection(MovedTarget->CurrentDirection);

			UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
			if (GridSubsystem)
			{
				GridSubsystem->RefreshCellSlots(CurrentGridPosition, false);
			}
		}
		return;
	}

	Super::MoveToCell(NewTargetCoordinates);
}

void AHugoPawn_Base::HandleTargetRotated(AGridEntity_Base* RotatedTarget, const EGridDirection_Base NewTargetDirection)
{
	if (!IsValid(RotatedTarget) || RotatedTarget != LinkedTargetPawn || !bIsAttachedToTarget)
	{
		return;
	}

	Super::SetFacingDirection(NewTargetDirection);
}

void AHugoPawn_Base::ExecutePawnTurn()
{
	// Hugo suit sa cible automatiquement via ses evenements ; il n'agit pas seul
}

void AHugoPawn_Base::SetFacingDirection(const EGridDirection_Base NewDirection)
{
	if (!bIsAttachedToTarget)
	{
		return;
	}
	Super::SetFacingDirection(NewDirection);
}

bool AHugoPawn_Base::MoveToCell(const FIntPoint TargetCellCoordinates)
{
	if (!bIsAttachedToTarget)
	{
		return false;
	}
	return Super::MoveToCell(TargetCellCoordinates);
}

void AHugoPawn_Base::TeleportToCell(const FIntPoint TargetCellCoordinates, const bool bTriggerDestinationCell)
{
	Super::TeleportToCell(TargetCellCoordinates, bTriggerDestinationCell);
	RefreshAttachmentState(true);
}
