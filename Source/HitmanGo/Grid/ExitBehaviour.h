#pragma once

#include "CoreMinimal.h"
#include "Grid/GridCellBehaviour.h"
#include "ExitBehaviour.generated.h"

// Termine le niveau quand le joueur arrive avec Hugo
UCLASS()
class HITMANGO_API UExitBehaviour : public UGridCellBehaviour {
	GENERATED_BODY()

public:
	virtual bool CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const override;
	virtual void Execute(AMainCell* Cell, AMasterPawn* Pawn) override;
};
