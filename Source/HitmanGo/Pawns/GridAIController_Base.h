#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "GridAIController_Base.generated.h"

// Controleur des pions Ally et Enemy. Le sous-systeme de grille l'appelle a chaque tour des PNJ.
UCLASS(Blueprintable)
class HITMANGO_API AGridAIController_Base : public AController
{
	GENERATED_BODY()

public:
	// Joue le tour du pion controle. Par defaut : ExecutePawnTurn du pion. Surchargeable (C++ ou Blueprint) pour une IA plus fine.
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Grid | AI")
	void ExecuteTurn();
	virtual void ExecuteTurn_Implementation();
};
