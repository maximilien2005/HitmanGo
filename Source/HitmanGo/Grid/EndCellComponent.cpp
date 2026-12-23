#include "EndCellComponent.h"
#include "Grid/ExitBehaviour.h"

AEndCell::AEndCell() {
	Behaviours.Add(CreateDefaultSubobject<UExitBehaviour>(TEXT("ExitBehaviour")));
}
