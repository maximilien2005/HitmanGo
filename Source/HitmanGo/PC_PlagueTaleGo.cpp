#include "PC_PlagueTaleGo.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Pawns/GridEntity_Base.h"
#include "Grid/GridSubsystem_Base.h"

void APC_PlagueTaleGo::BeginPlay()
{
	Super::BeginPlay();

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (InputSubsystem)
	{
		if (ensure(IsValid(PlagueGoInputMapping)))
		{
			InputSubsystem->AddMappingContext(PlagueGoInputMapping, 0);
		}
	}

	GridSubsystem = GetWorld()->GetSubsystem<UGridSubsystem_Base>();
	ensure(IsValid(GridSubsystem));
}

void APC_PlagueTaleGo::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);

	if (!ensure(IsValid(ClickAction)))
	{
		return;
	}
	EnhancedInputComponent->BindAction(ClickAction, ETriggerEvent::Started, this, &APC_PlagueTaleGo::OnClickStarted);
}

void APC_PlagueTaleGo::OnClickStarted()
{
	if (!ensure(IsValid(GridSubsystem)) || !ensure(IsValid(GridSubsystem->PlayerPawn)))
	{
		return;
	}

	// Pas le tour du joueur, ou quelqu'un bouge encore : le clic est ignore
	if (!GridSubsystem->CanPlayerAct())
	{
		return;
	}

	AGridEntity_Base* PlayerPawn = GridSubsystem->PlayerPawn;
	GridSubsystem->ClearCellHighlights();

	FHitResult HitResult;
	bool bGotHit = false;

	FVector WorldOrigin;
	FVector WorldDirection;
	if (DeprojectMousePositionToWorld(WorldOrigin, WorldDirection))
	{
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

	// Clic sur son pion : on affiche les cellules ou il peut aller
	const bool bHitPlayerPawn = bGotHit && HitResult.GetActor() == PlayerPawn;
	if (bHitPlayerPawn)
	{
		bIsPawnSelected = true;
		GridSubsystem->ShowCellHighlights(GridSubsystem->GetConnectedCells(PlayerPawn->CurrentGridPosition, PlayerPawn));
		return;
	}

	// Pion selectionne puis clic sur une cellule : le sous-systeme lance le tour
	if (bIsPawnSelected && bGotHit)
	{
		FIntPoint TargetCellCoordinates;
		if (GridSubsystem->GetCellAtWorldLocation(HitResult.ImpactPoint, TargetCellCoordinates))
		{
			GridSubsystem->RequestPlayerMove(TargetCellCoordinates);
		}
	}

	bIsPawnSelected = false;
}
