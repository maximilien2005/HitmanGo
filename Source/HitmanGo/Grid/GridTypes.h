#pragma once

#include "CoreMinimal.h"
#include "GridTypes.generated.h"

UENUM(BlueprintType)
enum class EGridDirection : uint8 {
	North UMETA(DisplayName = "Haut (Nord)"),
	East  UMETA(DisplayName = "Droite (Est)"),
	South UMETA(DisplayName = "Bas (Sud)"),
	West  UMETA(DisplayName = "Gauche (Ouest)")
};

// Sens d'un axe de la grille (coordonnées de cellule)
UENUM(BlueprintType)
enum class EGridAxis : uint8 {
	PlusX  UMETA(DisplayName = "+X"),
	MinusX UMETA(DisplayName = "-X"),
	PlusY  UMETA(DisplayName = "+Y"),
	MinusY UMETA(DisplayName = "-Y")
};

