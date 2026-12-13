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
	
	for (AMainPath* PathPair : GridManager->RuntimePaths)
	{
		ADoorPath* Door = Cast<ADoorPath>(PathPair);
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

ADoorPath* ALeverCell::OpenLinkedDoors() {
	CollectLinkedDoors();

	ADoorPath* FirstOpenedDoor = nullptr;
	for (ADoorPath* Door : LinkedDoors) {
		if (!IsValid(Door) || Door->IsDoorOpen()) {
			continue;
		}

		Door->SetDoorOpen();
		if (!FirstOpenedDoor) {
			FirstOpenedDoor = Door;
		}
	}
	return FirstOpenedDoor;
}

void ALeverCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	AHugoPawn* Hugo = Cast<AHugoPawn>(Pawn);
	if (!IsValid(Hugo) || !IsValid(GridManager)) {
		return;
	}

	ADoorPath* OpenedDoor = OpenLinkedDoors();
	if (!IsValid(OpenedDoor)) {
		return;
	}

	const FIntVector2 DoorOtherCell = (OpenedDoor->GridCellPositionA == CellCoordinates) ? OpenedDoor->GridCellPositionB : OpenedDoor->GridCellPositionA;
	EGridDirection DoorDirection;
	if (GridManager->GetDirectionBetweenCells(CellCoordinates, DoorOtherCell, DoorDirection)) {
		Hugo->LookTowards(DoorDirection);
	}
}