// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PC_PlagueTaleGo.generated.h"

class UInputMappingContext;
class UInputAction;
class AGridManager;
class UUserWidget;
class UPauseMenuWidget;

UCLASS()
class HITMANGO_API APC_PlagueTaleGo : public APlayerController
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Input|Mapping")
	UInputMappingContext* PlagueGoInputMapping;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input|Actions")
	UInputAction* ClickAction;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> LevelControlsWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Input|Actions")
	UInputAction* PauseAction;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UPauseMenuWidget> PauseMenuWidgetClass;

	// Ouvre ou ferme le menu
	UFUNCTION(BlueprintCallable, Category = "UI")
	void TogglePauseMenu();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void OnClickStarted();

	void CreateLevelControls();

	UPROPERTY(Transient)
	AGridManager* GridManager;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LevelControlsWidget;

	bool bIsPawnSelected = false;

	UPROPERTY(Transient)
	TObjectPtr<UPauseMenuWidget> PauseMenuWidget;
};
