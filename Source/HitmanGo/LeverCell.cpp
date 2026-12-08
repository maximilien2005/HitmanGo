// Fill out your copyright notice in the Description page of Project Settings.


#include "LeverCell.h"
#include "Pawns/HugoPawn.h"
#include "Grid/GridManager.h"
#include "DoorPath.h"

bool ALeverCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return (IsValid(Pawn) && Pawn->IsA<AHugoPawn>());
}

void ALeverCell::CollectLinkedDoors() {
	if (bDoorsCollected || !IsValid(GridManager)) {
		return;
	}
	
	for (const TPair<FVector2D, AMainPath*>& PathPair : GridManager->RuntimePaths)
	{
		ADoorPath* Door = Cast<ADoorPath>(PathPair.Value);
		if (!IsValid(Door)) {
			continue;
		}
		else
		{
			if (Door->GridCellPositionA == CellCoordinates || Door->GridCellPositionB == CellCoordinates) 
			{
				LinkedDoors.Add(Door);
			}
		}
	}
	bDoorsCollected = true;
}

void ALeverCell::SetLinkedDoorsOpen(bool bOpen) {
	CollectLinkedDoors();

	for (ADoorPath* Door : LinkedDoors) {
		if (IsValid(Door)) {
			Door->SetDoorOpen(bOpen);
		}
	}
}

void ALeverCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn)) {
		return;
	}
	SetLinkedDoorsOpen(true);
}