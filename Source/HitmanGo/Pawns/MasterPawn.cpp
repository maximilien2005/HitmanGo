#include "MasterPawn.h"
#include "Grid/GridManager.h"
#include "ActionSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AMasterPawn::AMasterPawn() {
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	PawnTeam = EPawnTeam::Enemy;

	// Le root porte la collision de visibilité pour permettre la sélection dans le viewport et en jeu
	PawnStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PawnStaticMesh"));
	SetRootComponent(PawnStaticMesh);
	PawnStaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PawnStaticMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	PawnStaticMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(PawnStaticMesh);
	BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	BaseMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	BaseMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
	BaseMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BaseMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	BaseMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	CharacterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh"));
	CharacterMesh->SetupAttachment(PawnStaticMesh);
	CharacterMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f));
	CharacterMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	CharacterMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.55f));
	CharacterMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CharacterMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	CharacterMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AMasterPawn::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);

	if (IsValid(PawnStaticMesh)) {
		PawnStaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		PawnStaticMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		PawnStaticMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	if (IsValid(BaseMesh)) {
		BaseMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BaseMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		BaseMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	if (IsValid(CharacterMesh)) {
		CharacterMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		CharacterMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		CharacterMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
}

void AMasterPawn::PostActorCreated() {
	Super::PostActorCreated();

	if (HasAnyFlags(RF_Transient)) {
		return;
	}

#if WITH_EDITOR
	SnapToNearestGridCellInEditor();
#endif
}

#if WITH_EDITOR
void AMasterPawn::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (bFinished) {
		SnapToNearestGridCellInEditor();
	}
}

void AMasterPawn::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (GetWorld() && !GetWorld()->IsGameWorld()) {
		if (!IsValid(GridManager)) {
			GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
		}

		if (IsValid(GridManager) && !GridManager->bIsUpdatingLevel) {
			GridManager->EnsureUniquePlayerTeam(this);
			SetActorLocationAndRotation(
				GridManager->GridToWorldLocation(CurrentGridPosition),
				GridManager->DirectionToWorldRotation(CurrentDirection)
			);
			GridManager->RefreshEditorCellSlots(CurrentGridPosition);
		}
	}
}

void AMasterPawn::SnapToNearestGridCellInEditor() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}

	if (!IsValid(GridManager) || GridManager->bIsUpdatingLevel) {
		return;
	}

	GridManager->EnsureUniquePlayerTeam(this);

	FIntVector2 PreviousCell = CurrentGridPosition;
	FIntVector2 SnappedCell;
	if (GridManager->WorldToGridLocation(GetActorLocation(), SnappedCell, GridManager->EspaceCells * 0.75f)) {
		CurrentGridPosition = SnappedCell;
	}

	CurrentDirection = GridManager->WorldRotationToDirection(GetActorRotation());

	SetActorLocationAndRotation(
		GridManager->GridToWorldLocation(CurrentGridPosition),
		GridManager->DirectionToWorldRotation(CurrentDirection)
	);

	if (PreviousCell != CurrentGridPosition) {
		GridManager->RefreshEditorCellSlots(PreviousCell);
	}
	GridManager->RefreshEditorCellSlots(CurrentGridPosition);
}
#endif

void AMasterPawn::BeginPlay() {
	Super::BeginPlay();
	TargetWorldLocation = GetActorLocation();
	TargetWorldRotation = GetActorRotation();
}

void AMasterPawn::Tick(float DeltaSeconds) {
	Super::Tick(DeltaSeconds);

	if (bIsTeleporting) {
		TickTeleport(DeltaSeconds);
		return;
	}

	FVector CurrentLocation = GetActorLocation();
	bool bReachedLocation = CurrentLocation.Equals(TargetWorldLocation, 0.5f);

	// 1. Déplacement fluide jusqu'à la case cible sans modifier la rotation
	if (!bReachedLocation) {
		FVector NextLocation = FMath::VInterpConstantTo(CurrentLocation, TargetWorldLocation, DeltaSeconds, MoveSpeed);
		SetActorLocation(NextLocation);

		if (NextLocation.Equals(TargetWorldLocation, 0.5f)) {
			SetActorLocation(TargetWorldLocation);
		}
		return;
	}

	// 2. Rotation une fois arrivé sur la case cible
	FRotator CurrentRot = GetActorRotation();
	FRotator NextRot = FMath::RInterpConstantTo(CurrentRot, TargetWorldRotation, DeltaSeconds, RotationSpeed);
	SetActorRotation(NextRot);

	if (NextRot.Equals(TargetWorldRotation, 0.5f)) {
		SetActorRotation(TargetWorldRotation);
		FinishSmoothMovement();
	}
}

void AMasterPawn::UpdateVisualTarget(const FVector& CellOffset, bool bSnapImmediately) {
	if (!ensure(IsValid(GridManager))) {
		return;
	}

	FVector BaseCellWorldLocation = GridManager->GridToWorldLocation(CurrentGridPosition);
	FVector WorldOffset = GridManager->GetActorTransform().TransformVector(CellOffset);
	TargetWorldLocation = BaseCellWorldLocation + WorldOffset;

	// L'animation de téléportation rejoindra cette position en sortant du sol
	if (bIsTeleporting) {
		return;
	}

	if (bSnapImmediately) {
		SetActorLocationAndRotation(TargetWorldLocation, TargetWorldRotation);
		FinishSmoothMovement();
		return;
	}

	if (!GetActorLocation().Equals(TargetWorldLocation, 0.5f) || !GetActorRotation().Equals(TargetWorldRotation, 0.5f)) {
		StartSmoothMovement();
	}
}

void AMasterPawn::StartSmoothMovement() {
	if (!bIsMovingSmoothly) {
		bIsMovingSmoothly = true;
		GetWorld()->GetSubsystem<UActionSubsystem>()->BeginAction(this);
	}
	SetActorTickEnabled(true);
}

void AMasterPawn::FinishSmoothMovement() {
	bool bWasMoving = bIsMovingSmoothly;
	bIsMovingSmoothly = false;
	SetActorTickEnabled(false);

	// Avant OnMovementFinished : l'effet de la case est appliqué quand le tour continue
	TriggerPendingCell();

	if (bWasMoving) {
		OnMovementFinished.Broadcast(this);
		// En dernier : l'effet de la case a pu lancer une autre action
		GetWorld()->GetSubsystem<UActionSubsystem>()->EndAction(this);
	}
}

void AMasterPawn::TriggerPendingCell() {
	if (!bPendingCellTrigger || !IsValid(GridManager)) {
		return;
	}
	bPendingCellTrigger = false;

	TGuardValue<bool> ArrivalGuard(bArrivingByTeleport, bPendingFromTeleport);
	bPendingFromTeleport = false;
	GridManager->TriggerCell(CurrentGridPosition, this);
}

void AMasterPawn::TickTeleport(float DeltaSeconds) {
	TeleportTime += DeltaSeconds;
	const FVector Down(0.0f, 0.0f, -TeleportDepth);

	if (TeleportTime < TeleportHalfDuration) {
		SetActorLocation(TeleportStart + Down * (TeleportTime / TeleportHalfDuration));
		return;
	}

	const float RiseAlpha = (TeleportTime - TeleportHalfDuration) / TeleportHalfDuration;
	if (RiseAlpha < 1.0f) {
		SetActorLocationAndRotation(TargetWorldLocation + Down * (1.0f - RiseAlpha), TargetWorldRotation);
		return;
	}

	bIsTeleporting = false;
	SetActorLocationAndRotation(TargetWorldLocation, TargetWorldRotation);
	FinishSmoothMovement();
}

void AMasterPawn::ApplyCellSlotOffset(const FVector& LocalSlotOffset, bool bSnapImmediately) {
	UpdateVisualTarget(LocalSlotOffset, bSnapImmediately);
}

void AMasterPawn::InitializePawnOnGrid(FIntVector2 StartPosition, EGridDirection StartDirection, AGridManager* Manager) {
	CurrentGridPosition = StartPosition;
	GridManager = Manager;
	CurrentDirection = StartDirection;

	if (!ensure(IsValid(GridManager))) {
		return;
	}

	TargetWorldRotation = GridManager->DirectionToWorldRotation(StartDirection);
	GridManager->RefreshCellPawnOffsets(CurrentGridPosition, true);
}

void AMasterPawn::ExecutePawnTurn() {}

bool AMasterPawn::CanMoveToCell(FIntVector2 TargetCellCoords) const {
	if (!ensure(IsValid(GridManager))) {
		return false;
	}
	return GridManager->CanMoveBetweenCells(CurrentGridPosition, TargetCellCoords, const_cast<AMasterPawn*>(this));
}

bool AMasterPawn::CanMoveInDirection(EGridDirection Direction, FIntVector2& OutTargetCell) const {
	if (!ensure(IsValid(GridManager))) {
		return false;
	}
	return GridManager->CanMoveInDirection(CurrentGridPosition, Direction, const_cast<AMasterPawn*>(this), OutTargetCell);
}

void AMasterPawn::SetFacingDirection(EGridDirection NewDirection) {
	CurrentDirection = NewDirection;
	if (!ensure(IsValid(GridManager))) {
		return;
	}
	TargetWorldRotation = GridManager->DirectionToWorldRotation(NewDirection);
	if (!GetActorRotation().Equals(TargetWorldRotation, 0.5f)) {
		StartSmoothMovement();
	}

	OnPawnRotated.Broadcast(this, NewDirection);
}

void AMasterPawn::TurnAround() {
	SetFacingDirection(AGridManager::GetOppositeDirection(CurrentDirection));
}

void AMasterPawn::LookTowards(EGridDirection Direction) {
	// Le joueur ne tourne pas et la direction d'un ennemi pilote sa patrouille
	if (PawnTeam == EPawnTeam::Ally) {
		// Appel direct à la version de base : celle de Hugo refuse de tourner quand il n'est pas lié
		AMasterPawn::SetFacingDirection(Direction);
	}
}

bool AMasterPawn::MoveToCell(FIntVector2 TargetCellCoords) {
	if (!ensure(IsValid(GridManager))) {
		return false;
	}

	if (!GridManager->CanMoveBetweenCells(CurrentGridPosition, TargetCellCoords, this)) {
		return false;
	}

	EGridDirection MoveDirection;
	if (GridManager->GetDirectionBetweenCells(CurrentGridPosition, TargetCellCoords, MoveDirection)) {
		SetFacingDirection(MoveDirection);
	}

	FIntVector2 PreviousGridPosition = CurrentGridPosition;
	GridManager->TriggerPathBetween(PreviousGridPosition, TargetCellCoords, this);

	CurrentGridPosition = TargetCellCoords;
	GridManager->RefreshCellPawnOffsets(PreviousGridPosition, false);
	GridManager->RefreshCellPawnOffsets(CurrentGridPosition, false);

	OnPawnMovedToCell.Broadcast(this, TargetCellCoords);

	bPendingCellTrigger = true;
	if (!bIsMovingSmoothly) {
		TriggerPendingCell();
	}

	return true;
}

bool AMasterPawn::MoveInDirection(EGridDirection Direction, bool bTurnAroundAtDeadEnd) {
	if (!ensure(IsValid(GridManager))) {
		return false;
	}

	SetFacingDirection(Direction);

	FIntVector2 TargetCell;
	if (!CanMoveInDirection(Direction, TargetCell)) {
		if (bTurnAroundAtDeadEnd) {
			TurnAround();
		}
		return false;
	}

	if (MoveToCell(TargetCell)) {
		FIntVector2 NextCellCheck;
		if (bTurnAroundAtDeadEnd && !CanMoveInDirection(CurrentDirection, NextCellCheck)) {
			TurnAround();
		}
		return true;
	}

	return false;
}

bool AMasterPawn::StepForwardPatrol() {
	if (!ensure(IsValid(GridManager))) {
		return false;
	}

	FIntVector2 TargetCell;
	if (!CanMoveInDirection(CurrentDirection, TargetCell)) {
		TurnAround();
	}

	return MoveInDirection(CurrentDirection, true);
}

void AMasterPawn::TeleportToCell(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell) {
	if (!ensure(IsValid(GridManager))) {
		return;
	}

	// Remplace l'activation de la case vers laquelle le pion marchait
	bPendingCellTrigger = bTriggerDestinationCell;
	bPendingFromTeleport = bTriggerDestinationCell;

	// Démarré avant le replacement : les positions ne servent plus que de destination
	TeleportStart = GetActorLocation();
	TeleportTime = 0.0f;
	bIsTeleporting = true;
	StartSmoothMovement();

	FIntVector2 PreviousGridPosition = CurrentGridPosition;
	CurrentGridPosition = TargetCellCoords;

	GridManager->RefreshCellPawnOffsets(PreviousGridPosition, true);
	GridManager->RefreshCellPawnOffsets(CurrentGridPosition, true);

	OnPawnTeleported.Broadcast(this, TargetCellCoords);
}