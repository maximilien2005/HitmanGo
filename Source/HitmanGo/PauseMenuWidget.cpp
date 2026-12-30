#include "PauseMenuWidget.h"
#include "Animation/WidgetAnimation.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"

void UPauseMenuWidget::Toggle() {
	if (IsInViewport() && !bIsClosing) {
		Close();
		return;
	}
	Open();
}

void UPauseMenuWidget::Open() {
	APlayerController* Player = GetOwningPlayer();
	if (!ensure(IsValid(Player))) {
		return;
	}

	if (!IsInViewport()) {
		bCursorWasVisible = Player->ShouldShowMouseCursor();
		AddToViewport(10);
	}
	bIsClosing = false;
	Player->SetShowMouseCursor(true);
	Player->SetPause(true);

	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer())) {
		if (IsValid(MenuInputMapping)) {
			Input->AddMappingContext(MenuInputMapping, 1);
		}
	}
	PlayAnimationForward(OpenMenuePause);
}

void UPauseMenuWidget::Close() {
	bIsClosing = true;
	PlayAnimationReverse(OpenMenuePause);
}

void UPauseMenuWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) {
	Super::OnAnimationFinished_Implementation(Animation);

	if (bIsClosing && Animation == OpenMenuePause) {
		FinishClosing();
	}
}

void UPauseMenuWidget::FinishClosing() {
	bIsClosing = false;
	RemoveFromParent();

	APlayerController* Player = GetOwningPlayer();
	if (!IsValid(Player)) {
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer())) {
		if (IsValid(MenuInputMapping)) {
			Input->RemoveMappingContext(MenuInputMapping);
		}
	}
	Player->SetShowMouseCursor(bCursorWasVisible);
	Player->SetPause(false);
}
