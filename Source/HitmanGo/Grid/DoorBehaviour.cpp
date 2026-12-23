#include "Grid/DoorBehaviour.h"
#include "DoorPath.h"

bool UDoorBehaviour::OnSignal(AMainPath* Path, AMasterPawn* Sender) {
	if (bIsOpen) {
		return false;
	}
	bIsOpen = true;

	// Les animations restent dans le Blueprint de la porte
	if (ADoorPath* Door = Cast<ADoorPath>(Path)) {
		Door->NotifyDoorStateChanged(true);
	}
	return true;
}
