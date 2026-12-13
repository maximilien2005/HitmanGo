#pragma once

#include "CoreMinimal.h"
#include "Grid/MainCellComponent.h"
#include "LeverCell.generated.h"

class ULeverComponent;

UCLASS(Blueprintable)
class HITMANGO_API ALeverCell : public AMainCell {
	GENERATED_BODY()

public:
	ALeverCell();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<ULeverComponent> Lever;
};
