#pragma once

#include "CoreMinimal.h"
#include "Grid/GridCellBehaviour.h"
#include "Grid/GridPawnFilter.h"
#include "CameraFocusSubsystem.h"
#include "TeleportBehaviour.generated.h"

class AGridManager;

// Échange les pions acceptés entre la case et sa TargetPosition
UCLASS()
class HITMANGO_API UTeleportBehaviour : public UGridCellBehaviour {
	GENERATED_BODY()

public:
	UTeleportBehaviour();

	// Pions qui peuvent être téléportés
	UPROPERTY(EditAnywhere, Category = "Teleport")
	FGridPawnFilter Teleportable;

	UPROPERTY(EditAnywhere, Category = "Teleport")
	bool bFocusCamera = true;

	UPROPERTY(EditAnywhere, Category = "Teleport", meta = (EditCondition = "bFocusCamera"))
	FGridCameraFocusSettings CameraFocus;

	virtual bool CanActivate(const AMainCell* Cell, AMasterPawn* Pawn) const override;
	virtual void Execute(AMainCell* Cell, AMasterPawn* Pawn) override;

private:
	TArray<AMasterPawn*> GetTeleportablePawns(const AGridManager* GridManager, FIntVector2 Coords) const;
};
