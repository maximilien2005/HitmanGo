#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PC_PlagueTaleGo.generated.h"

class UGridSubsystem_Base;
class UInputAction;
class UInputMappingContext;

// Controleur du joueur : un clic sur son pion affiche les cellules atteignables, un clic sur l'une d'elles lance le tour.
// Tout le reste (tour des allies et des ennemis, victoire, defaite) est gere par UGridSubsystem_Base.
UCLASS()
class HITMANGO_API APC_PlagueTaleGo : public APlayerController
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Input|Mapping")
	UInputMappingContext* PlagueGoInputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Actions")
	UInputAction* ClickAction;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void OnClickStarted();

	UPROPERTY(Transient)
	TObjectPtr<UGridSubsystem_Base> GridSubsystem;

	bool bIsPawnSelected = false;
};
