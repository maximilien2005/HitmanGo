#pragma once

#include "CoreMinimal.h"
#include "Grid/GridCellBehaviour.h"
#include "Grid/GridPawnFilter.h"
#include "LeverBehaviour.generated.h"

class AMainPath;

// Envoie un signal aux chemins ciblés
UCLASS()
class HITMANGO_API ULeverBehaviour : public UGridCellBehaviour {
	GENERATED_BODY()

public:
	ULeverBehaviour();

	// Pions qui peuvent actionner le levier
	UPROPERTY(EditAnywhere, Category = "Lever")
	FGridPawnFilter Activators;

	// Liste vide : le levier n'ouvre rien
	UPROPERTY(EditInstanceOnly, Category = "Lever")
	TArray<TObjectPtr<AMainPath>> TargetPaths;

	virtual bool CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const override;
	virtual void Execute(AMainCell* Cell, AMasterPawn* Pawn) override;
};
