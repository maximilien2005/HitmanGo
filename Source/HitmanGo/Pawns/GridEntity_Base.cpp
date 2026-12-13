#include "GridEntity_Base.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Grid/Grid_Base.h"
#include "Grid/GridSubsystem_Base.h"
#include "Pawns/GridAIController_Base.h"

namespace
{
	// Collision de visibilite : permet de selectionner l'entite dans le viewport et en jeu
	void ApplySelectionCollision(UPrimitiveComponent* Component)
	{
		if (!IsValid(Component))
		{
			return;
		}
		Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Component->SetCollisionResponseToAllChannels(ECR_Ignore);
		Component->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
}

AGridEntity_Base::AGridEntity_Base()
{
	// Le tick ne tourne que pendant un mouvement (voir SetGridTargetLocation)
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Les controleurs sont attribues par UGridSubsystem_Base (selon le camp), pas par le moteur
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = AGridAIController_Base::StaticClass();

	// Un controleur ne doit jamais tourner l'entite : sa direction est geree par la grille
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// Placeholder :
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
	Mesh->SetRelativeScale3D(FVector(0.8f));
	ApplySelectionCollision(Mesh);

	CharacterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh"));
	CharacterMesh->SetupAttachment(Root);
	CharacterMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f));
	CharacterMesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	CharacterMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.55f));
	ApplySelectionCollision(CharacterMesh);
}

void AGridEntity_Base::ConfigureAsPawn()
{
	SetGridFlags(false, false, false);

	// Le socle remplace le cube placeholder (a regler dans le Blueprint)
	Mesh->SetStaticMesh(nullptr);
	Mesh->SetRelativeLocation(FVector::ZeroVector);
	Mesh->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	Mesh->SetRelativeScale3D(FVector::OneVector);
}

void AGridEntity_Base::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplySelectionCollision(Mesh);
	ApplySelectionCollision(CharacterMesh);
}

void AGridEntity_Base::BeginPlay()
{
	Super::BeginPlay();
	TargetWorldLocation = GetActorLocation();
	TargetWorldRotation = GetActorRotation();
}

UGridSubsystem_Base* AGridEntity_Base::GetGridSubsystem() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	return World->GetSubsystem<UGridSubsystem_Base>();
}

AGrid_Base* AGridEntity_Base::GetGrid() const
{
	const UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
	if (!GridSubsystem)
	{
		return nullptr;
	}
	return GridSubsystem->GetGrid();
}

#if WITH_EDITOR
void AGridEntity_Base::PostEditMove(const bool bFinished)
{
	Super::PostEditMove(bFinished);
	if (!bFinished)
	{
		return;
	}

	AGrid_Base::AttachActorToGrid(*this);
	AGrid_Base::RefreshEntitySlots(GetWorld());

	// Un pion regarde Nord / Est / Sud / Ouest : sa direction vient de sa rotation dans le niveau, arrondie
	if (PawnTeam != EGridPawnTeam_Base::Neutral)
	{
		const AGrid_Base* Grid = AGrid_Base::FindInWorld(GetWorld());
		if (Grid)
		{
			CurrentDirection = Grid->WorldRotationToDirection(GetActorRotation());
			SetActorRotation(Grid->DirectionToWorldRotation(CurrentDirection));
		}
	}
}

void AGridEntity_Base::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld())
	{
		return;
	}

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	if (PropertyName == GET_MEMBER_NAME_CHECKED(AGridEntity_Base, PawnTeam))
	{
		EnsureUniquePlayerTeam();
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AGridEntity_Base, CurrentDirection))
	{
		const AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
		if (Grid)
		{
			SetActorRotation(Grid->DirectionToWorldRotation(CurrentDirection));
		}
	}
}

void AGridEntity_Base::EnsureUniquePlayerTeam()
{
	UWorld* World = GetWorld();
	if (PawnTeam != EGridPawnTeam_Base::Player || !World)
	{
		return;
	}

	for (AGridEntity_Base* OtherEntity : TActorRange<AGridEntity_Base>(World))
	{
		if (!IsValid(OtherEntity) || OtherEntity == this || OtherEntity->PawnTeam != EGridPawnTeam_Base::Player)
		{
			continue;
		}
		OtherEntity->Modify();
		OtherEntity->PawnTeam = EGridPawnTeam_Base::Enemy;
		UE_LOG(LogTemp, Warning, TEXT("AGridEntity_Base : un seul pion Player par niveau, '%s' passe en Enemy."), *OtherEntity->GetName());
	}
}
#endif

void AGridEntity_Base::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector CurrentLocation = GetActorLocation();
	const bool bReachedLocation = CurrentLocation.Equals(TargetWorldLocation, 0.5f);

	// 1. Deplacement fluide jusqu'a la case cible sans modifier la rotation
	if (!bReachedLocation)
	{
		const FVector NextLocation = FMath::VInterpConstantTo(CurrentLocation, TargetWorldLocation, DeltaSeconds, MoveSpeed);
		SetActorLocation(NextLocation);

		if (NextLocation.Equals(TargetWorldLocation, 0.5f))
		{
			SetActorLocation(TargetWorldLocation);
		}
		return;
	}

	// 2. Rotation une fois arrive sur la case cible
	const FRotator CurrentRotation = GetActorRotation();
	const FRotator NextRotation = FMath::RInterpConstantTo(CurrentRotation, TargetWorldRotation, DeltaSeconds, RotationSpeed);
	SetActorRotation(NextRotation);

	if (NextRotation.Equals(TargetWorldRotation, 0.5f))
	{
		SetActorRotation(TargetWorldRotation);
		FinishSmoothMovement();
	}
}

void AGridEntity_Base::SetGridTargetLocation(const FVector& TargetLocation, const bool bSnapImmediately)
{
	TargetWorldLocation = TargetLocation;

	if (bSnapImmediately)
	{
		SetActorLocationAndRotation(TargetWorldLocation, TargetWorldRotation);
		FinishSmoothMovement();
		return;
	}

	if (!GetActorLocation().Equals(TargetWorldLocation, 0.5f) || !GetActorRotation().Equals(TargetWorldRotation, 0.5f))
	{
		bIsMovingSmoothly = true;
		SetActorTickEnabled(true);
	}
}

void AGridEntity_Base::FinishSmoothMovement()
{
	const bool bWasMoving = bIsMovingSmoothly;
	bIsMovingSmoothly = false;
	SetActorTickEnabled(false);

	if (bWasMoving)
	{
		OnMovementFinished.Broadcast(this);
	}
}

void AGridEntity_Base::InitializePawnOnGrid(const FIntPoint StartPosition, const EGridDirection_Base StartDirection)
{
	CurrentGridPosition = StartPosition;
	CurrentDirection = StartDirection;

	const AGrid_Base* Grid = GetGrid();
	if (!Grid)
	{
		return;
	}

	TargetWorldRotation = Grid->DirectionToWorldRotation(StartDirection);
	SetActorRotation(TargetWorldRotation);
}

void AGridEntity_Base::ExecutePawnTurn()
{
}

bool AGridEntity_Base::CanMoveToCell(const FIntPoint TargetCellCoordinates) const
{
	const UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
	if (!GridSubsystem)
	{
		return false;
	}
	return GridSubsystem->CanMoveBetweenCells(CurrentGridPosition, TargetCellCoordinates, const_cast<AGridEntity_Base*>(this));
}

bool AGridEntity_Base::CanMoveInDirection(const EGridDirection_Base Direction, FIntPoint& OutTargetCellCoordinates) const
{
	const UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
	if (!GridSubsystem)
	{
		return false;
	}
	return GridSubsystem->TryGetStepDestination(CurrentGridPosition, Direction, OutTargetCellCoordinates, const_cast<AGridEntity_Base*>(this));
}

void AGridEntity_Base::SetFacingDirection(const EGridDirection_Base NewDirection)
{
	CurrentDirection = NewDirection;

	const AGrid_Base* Grid = GetGrid();
	if (!Grid)
	{
		return;
	}

	TargetWorldRotation = Grid->DirectionToWorldRotation(NewDirection);
	if (!GetActorRotation().Equals(TargetWorldRotation, 0.5f))
	{
		bIsMovingSmoothly = true;
		SetActorTickEnabled(true);
	}

	OnPawnRotated.Broadcast(this, NewDirection);
}

void AGridEntity_Base::TurnAround()
{
	SetFacingDirection(GridDirectionHelpers::Opposite(CurrentDirection));
}

bool AGridEntity_Base::MoveToCell(const FIntPoint TargetCellCoordinates)
{
	UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
	if (!GridSubsystem)
	{
		return false;
	}

	if (!GridSubsystem->CanMoveBetweenCells(CurrentGridPosition, TargetCellCoordinates, this))
	{
		return false;
	}

	EGridDirection_Base MoveDirection;
	if (GridSubsystem->GetDirectionBetweenCells(CurrentGridPosition, TargetCellCoordinates, MoveDirection))
	{
		SetFacingDirection(MoveDirection);
	}

	const FIntPoint PreviousGridPosition = CurrentGridPosition;
	GridSubsystem->TriggerPathBetween(PreviousGridPosition, TargetCellCoordinates, this);

	// Occupants + slots des deux cellules (l'entite glisse vers son nouveau slot)
	CurrentGridPosition = TargetCellCoordinates;
	GridSubsystem->MoveEntity(this, PreviousGridPosition, TargetCellCoordinates);

	GridSubsystem->TriggerCell(TargetCellCoordinates, this);
	OnPawnMovedToCell.Broadcast(this, TargetCellCoordinates);

	return true;
}

bool AGridEntity_Base::MoveInDirection(const EGridDirection_Base Direction, const bool bTurnAroundAtDeadEnd)
{
	SetFacingDirection(Direction);

	FIntPoint TargetCellCoordinates;
	if (!CanMoveInDirection(Direction, TargetCellCoordinates))
	{
		if (bTurnAroundAtDeadEnd)
		{
			TurnAround();
		}
		return false;
	}

	if (MoveToCell(TargetCellCoordinates))
	{
		FIntPoint NextCellCoordinates;
		if (bTurnAroundAtDeadEnd && !CanMoveInDirection(CurrentDirection, NextCellCoordinates))
		{
			TurnAround();
		}
		return true;
	}

	return false;
}

bool AGridEntity_Base::StepForwardPatrol()
{
	FIntPoint TargetCellCoordinates;
	if (!CanMoveInDirection(CurrentDirection, TargetCellCoordinates))
	{
		TurnAround();
	}

	return MoveInDirection(CurrentDirection, true);
}

void AGridEntity_Base::TeleportToCell(const FIntPoint TargetCellCoordinates, const bool bTriggerDestinationCell)
{
	UGridSubsystem_Base* GridSubsystem = GetGridSubsystem();
	if (!GridSubsystem)
	{
		return;
	}

	const FIntPoint PreviousGridPosition = CurrentGridPosition;
	CurrentGridPosition = TargetCellCoordinates;
	GridSubsystem->MoveEntity(this, PreviousGridPosition, TargetCellCoordinates, true);

	if (bTriggerDestinationCell)
	{
		GridSubsystem->TriggerCell(TargetCellCoordinates, this);
	}

	OnPawnMovedToCell.Broadcast(this, TargetCellCoordinates);
}
