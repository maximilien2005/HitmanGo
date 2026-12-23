#pragma once

#include "CoreMinimal.h"
#include "Grid/GridPathBehaviour.h"
#include "DoorBehaviour.generated.h"

// Bloque le chemin tant que la porte n'a pas reçu de signal
UCLASS()
class HITMANGO_API UDoorBehaviour : public UGridPathBehaviour {
	GENERATED_BODY()

public:
	// État de départ, réglable par porte
	UPROPERTY(EditAnywhere, Category = "Door")
	bool bIsOpen = false;

	virtual bool IsPraticable(const AMainPath* Path, AActor* MovingActor, FIntVector2 FromCell) const override { return bIsOpen; }
	virtual bool OnSignal(AMainPath* Path, AMasterPawn* Sender) override;
};
