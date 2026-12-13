#include "LeverCell.h"
#include "Path/DoorPath.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Pawns/GridEntity_Base.h"

#include "Grid/Grid_Base.h"
#include "Pawns/HugoPawn_Base.h"

bool ALeverCell::CanBeActivatedBy_Implementation(AGridEntity_Base* Pawn)
{
	return IsValid(Pawn) && Pawn->IsA<AHugoPawn_Base>();
}

void ALeverCell::CollectLinkedDoors()
{
	UWorld* World = GetWorld();
	const AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
	if (bDoorsCollected || !World || !IsValid(Grid))
	{
		return;
	}

	// Une porte est liee au levier si l'une de ses deux cellules est celle du levier
	const FIntPoint LeverCellCoordinates = Grid->WorldToCell(GetActorLocation());
	for (ADoorPath* Door : TActorRange<ADoorPath>(World))
	{
		if (!IsValid(Door) || !Door->IsResolved())
		{
			continue;
		}
		if (Door->CellACoordinates == LeverCellCoordinates || Door->CellBCoordinates == LeverCellCoordinates)
		{
			LinkedDoors.AddUnique(Door);
		}
	}

	bDoorsCollected = true;
}

void ALeverCell::SetLinkedDoorsOpen(bool bOpen)
{
	CollectLinkedDoors();

	for (ADoorPath* Door : LinkedDoors)
	{
		if (IsValid(Door))
		{
			Door->SetDoorOpen();
		}
	}
}

void ALeverCell::ExecuteCellLogic_Implementation(AGridEntity_Base* Pawn)
{
	if (!IsValid(Pawn))
	{
		return;
	}
	SetLinkedDoorsOpen(true);
}
