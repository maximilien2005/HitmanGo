#include "LeverCell.h"
#include "Grid/LeverBehaviour.h"

ALeverCell::ALeverCell() {
	Behaviours.Add(CreateDefaultSubobject<ULeverBehaviour>(TEXT("LeverBehaviour")));
}
