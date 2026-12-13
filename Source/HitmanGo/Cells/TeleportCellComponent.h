#pragma once

#include "CoreMinimal.h"
#include "MainCellComponent.h"
#include "TeleportCellComponent.generated.h"

UCLASS()
class HITMANGO_API ATeleportCell : public AMainCell {
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport")
	FIntVector2 TargetPosition = FIntVector2(0, 0);

	virtual bool CanBeActivatedBy_Implementation(AMasterPawn* Pawn) override;
	virtual void ExecuteCellLogic_Implementation(AMasterPawn* Pawn) override;
};
