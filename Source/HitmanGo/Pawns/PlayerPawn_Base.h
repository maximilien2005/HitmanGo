#pragma once

#include "CoreMinimal.h"
#include "Pawns/GridEntity_Base.h"
#include "PlayerPawn_Base.generated.h"

// Le pion du joueur (Amicia) : controle par le joueur, il ne tourne pas sur lui-meme.
UCLASS()
class HITMANGO_API APlayerPawn_Base : public AGridEntity_Base
{
	GENERATED_BODY()

public:
	APlayerPawn_Base();

	// Le joueur ne tourne pas : la fonction reste vide
	virtual void SetFacingDirection(EGridDirection_Base NewDirection) override;
};
