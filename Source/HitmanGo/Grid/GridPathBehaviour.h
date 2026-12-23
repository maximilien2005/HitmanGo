#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GridPathBehaviour.generated.h"

class AMainPath;
class AMasterPawn;

// Comportement d'un chemin : peut bloquer le passage, réagir à une traversée ou à un signal
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, CollapseCategories)
class HITMANGO_API UGridPathBehaviour : public UObject {
	GENERATED_BODY()

public:
	virtual bool IsPraticable(const AMainPath* Path, AActor* MovingActor, FIntVector2 FromCell) const { return true; }
	virtual void OnTraversed(AMainPath* Path, AMasterPawn* Pawn) {}

	// Retourne true si le signal a changé quelque chose
	virtual bool OnSignal(AMainPath* Path, AMasterPawn* Sender) { return false; }
};
