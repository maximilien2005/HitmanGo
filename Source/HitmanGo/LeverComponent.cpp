#include "LeverComponent.h"
#include "DoorPath.h"
#include "Grid/GridManager.h"
#include "Grid/MainCellComponent.h"
#include "Pawns/HugoPawn.h"
#include "Pawns/PlayerPawn.h"

ULeverComponent::ULeverComponent() {
	PrimaryComponentTick.bCanEverTick = false;
}

bool ULeverComponent::CanBeActivatedBy(AMasterPawn* Pawn) const {
	if (!IsValid(Pawn)) {
		return false;
	}
	return (bHugoCanActivate && Pawn->IsA<AHugoPawn>()) || (bAmiciaCanActivate && Pawn->IsA<APlayerPawn>());
}

AMainCell* ULeverComponent::GetOwningCell() const {
	return Cast<AMainCell>(GetOwner());
}

void ULeverComponent::CollectLinkedDoors() {
	AMainCell* Cell = GetOwningCell();
	if (bDoorsCollected || !IsValid(Cell) || !IsValid(Cell->GridManager)) {
		return;
	}

	for (AMainPath* Path : Cell->GridManager->RuntimePaths) {
		ADoorPath* Door = Cast<ADoorPath>(Path);
		if (IsValid(Door) && (Door->GridCellPositionA == Cell->CellCoordinates || Door->GridCellPositionB == Cell->CellCoordinates)) {
			LinkedDoors.Add(Door);
		}
	}
	bDoorsCollected = true;
}

ADoorPath* ULeverComponent::OpenLinkedDoors() {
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

void ULeverComponent::ActivateLever(AMasterPawn* Pawn) {
	AMainCell* Cell = GetOwningCell();
	if (!IsValid(Pawn) || !IsValid(Cell) || !IsValid(Cell->GridManager)) {
		return;
	}

	ADoorPath* OpenedDoor = OpenLinkedDoors();
	AHugoPawn* Hugo = Cast<AHugoPawn>(Pawn);
	if (!IsValid(OpenedDoor) || !IsValid(Hugo)) {
		return;
	}

	const FIntVector2 DoorOtherCell = (OpenedDoor->GridCellPositionA == Cell->CellCoordinates) ? OpenedDoor->GridCellPositionB : OpenedDoor->GridCellPositionA;
	EGridDirection DoorDirection;
	if (Cell->GridManager->GetDirectionBetweenCells(Cell->CellCoordinates, DoorOtherCell, DoorDirection)) {
		Hugo->LookTowards(DoorDirection);
	}
}
