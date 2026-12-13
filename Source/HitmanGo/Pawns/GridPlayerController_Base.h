#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Grid/GridTypes_Base.h"
#include "GridPlayerController_Base.generated.h"

class AGridEntity_Base;

// Controleur du joueur : deplace son pion d'une case, puis laisse jouer les allies et les ennemis.
// A mettre comme Player Controller Class dans le GameMode (et Default Pawn Class sur None).
UCLASS(Blueprintable)
class HITMANGO_API AGridPlayerController_Base : public APlayerController
{
	GENERATED_BODY()

public:
	// Deplace le pion possede dans cette direction. Si le deplacement reussit, le tour des PNJ se lance
	// des que le pion est arrive. Renvoie false si l'entree est ignoree (pion ou PNJ en mouvement, direction bloquee).
	UFUNCTION(BlueprintCallable, Category = "Grid | Player")
	bool TryMovePlayer(EGridDirection_Base Direction);

	// Vrai tant qu'un pion est en train de bouger ou qu'un tour est en cours
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Player")
	bool IsInputLocked() const;

protected:
	UFUNCTION()
	void HandlePlayerMovementFinished(AGridEntity_Base* FinishedPawn);

private:
	void FinishPlayerTurn();

	bool bIsTurnInProgress = false;
};
