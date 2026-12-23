#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GridCellBehaviour.generated.h"

class AMainCell;
class AMasterPawn;

// Comportement d'une case, exécuté quand un pion y arrive
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class HITMANGO_API UGridCellBehaviour : public UObject {
	GENERATED_BODY()

public:
	virtual bool CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const;
	virtual void Execute(AMainCell* Cell, AMasterPawn* Pawn) {}
};
