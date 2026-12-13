#include "LeverCell.h"
#include "LeverComponent.h"

ALeverCell::ALeverCell() {
	Lever = CreateDefaultSubobject<ULeverComponent>(TEXT("Lever"));
}
