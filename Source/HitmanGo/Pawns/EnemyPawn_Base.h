#pragma once

#include "CoreMinimal.h"
#include "GridEntity_Base.h"
#include "EnemyPawn_Base.generated.h"

// Ennemi : avance tout droit a chaque tour, et fait demi-tour au bout du chemin.
UCLASS()
class HITMANGO_API AEnemyPawn_Base : public AGridEntity_Base
{
	GENERATED_BODY()

public:
	AEnemyPawn_Base();

	virtual void ExecutePawnTurn() override;
};
