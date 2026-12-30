#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PauseMenuWidget.generated.h"

class UWidgetAnimation;
class UInputMappingContext;

// Menu pause autonome : fonctionne avec n'importe quel PlayerController
UCLASS(Abstract)
class HITMANGO_API UPauseMenuWidget : public UUserWidget {
	GENERATED_BODY()

public:
	// Ouvre le menu, ou le ferme s'il est déjà ouvert
	UFUNCTION(BlueprintCallable, Category = "UI")
	void Toggle();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void Open();

	// À appeler depuis le bouton Reprendre
	UFUNCTION(BlueprintCallable, Category = "UI")
	void Close();

protected:
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

	// Contexte actif seulement quand le menu est ouvert
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MenuInputMapping;

	// Le nom doit être identique à celui de l'animation dans le widget
	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> OpenMenuePause;

private:
	void FinishClosing();

	bool bIsClosing = false;
	bool bCursorWasVisible = false;
};
