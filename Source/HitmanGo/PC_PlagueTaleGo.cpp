#include "PC_PlagueTaleGo.h"
#include "Kismet/GameplayStatics.h"
#include "Grid/GridManager.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GS_PlagueTaleGo.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "GM_PlagueTaleGo.h"
#include "Blueprint/UserWidget.h"

void APC_PlagueTaleGo::BeginPlay() {
	Super::BeginPlay();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())) {
		if (ensure(IsValid(PlagueGoInputMapping))) {
			Subsystem->AddMappingContext(PlagueGoInputMapping, 0);
		}
	}

	CreateLevelControls();

	GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
	if (!ensure(IsValid(GridManager))) {
		return;
	}
}

void APC_PlagueTaleGo::CreateLevelControls() {
	if (!IsLocalController() || !LevelControlsWidgetClass) {
		return;
	}

	LevelControlsWidget = CreateWidget<UUserWidget>(this, LevelControlsWidgetClass);
	if (!IsValid(LevelControlsWidget)) {
		return;
	}
	LevelControlsWidget->AddToViewport();

	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void APC_PlagueTaleGo::SetupInputComponent() {
	Super::SetupInputComponent();
	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);

	if (!ensure(IsValid(ClickAction))) {
		return;
	}
	EnhancedInputComponent->BindAction(ClickAction, ETriggerEvent::Started, this, &APC_PlagueTaleGo::OnClickStarted);
}

void APC_PlagueTaleGo::OnClickStarted() {
	UE_LOG(LogTemp, Log, TEXT("OnClickStarted"));
	AGS_PlagueTaleGo* GS = GetWorld()->GetGameState<AGS_PlagueTaleGo>();
	if (!ensure(IsValid(GS)) || !ensure(IsValid(GridManager)) || !ensure(IsValid(GridManager->ActivePlayerPawn))) {
		return;
	}

	if (GridManager->ActivePlayerPawn->bIsMovingSmoothly) {
		return;
	}

	GridManager->ClearCellHighlights();

	if (GS->CurrentGamePhase == EGamePhase::PlayerTurn) {
		FHitResult HitResult;
		bool bGotHit = false;

		FVector WorldOrigin;
		FVector WorldDirection;
		if (DeprojectMousePositionToWorld(WorldOrigin, WorldDirection)) {
			const FVector TraceEnd = WorldOrigin + (WorldDirection * HitResultTraceDistance);
			constexpr float ClickSphereRadius = 25.0f;

			bGotHit = UKismetSystemLibrary::SphereTraceSingle(
				this,
				WorldOrigin,
				TraceEnd,
				ClickSphereRadius,
				UEngineTypes::ConvertToTraceType(ECC_Visibility),
				false,
				TArray<AActor*>(),
				EDrawDebugTrace::None,
				HitResult,
				true
			);
		}

		const bool bHitPlayerPawn =
			bGotHit &&
			HitResult.GetActor() == GridManager->ActivePlayerPawn;

		if (bHitPlayerPawn) {
			bIsPawnSelected = true;
			GridManager->ShowCellHighlights(GridManager->GetConnectedCells(GridManager->ActivePlayerPawn->CurrentGridPosition, GridManager->ActivePlayerPawn));
			return;
		}

		if (bIsPawnSelected) {
			FIntVector2 TargetCellCoords;
			bool bIsValidCell = GridManager->WorldToGridLocation(HitResult.ImpactPoint, TargetCellCoords);
			if (bGotHit && bIsValidCell && GridManager->ActivePlayerPawn->MoveToCell(TargetCellCoords)) {
				AGM_PlagueTaleGo* GM = GetWorld()->GetAuthGameMode<AGM_PlagueTaleGo>();
				if (!ensure(IsValid(GM))) {
					return;
				}
				GM->StartPlayerMovement(GridManager->ActivePlayerPawn);
			}
		}
	}
	bIsPawnSelected = false;
}