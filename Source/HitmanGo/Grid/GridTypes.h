#pragma once

#include "CoreMinimal.h"
#include "GridTypes.generated.h"

UENUM(BlueprintType)
enum class EGridDirection : uint8 {
	North UMETA(DisplayName = "Haut (Nord / +X)"),
	East  UMETA(DisplayName = "Droite (Est / +Y)"),
	South UMETA(DisplayName = "Bas (Sud / -X)"),
	West  UMETA(DisplayName = "Gauche (Ouest / -Y)")
};
