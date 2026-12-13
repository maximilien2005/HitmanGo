#include "DoorPath.h"
#include "Cells/LeverCell.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Grid/Grid_Base.h"

ADoorPath::ADoorPath()
{
	// La porte a ses propres meshes : pas de barre placeholder
	Mesh->SetStaticMesh(nullptr);

	DoorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot"));
	DoorRoot->SetupAttachment(GetRootComponent());

	FrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameMesh"));
	FrameMesh->SetupAttachment(DoorRoot);

	PlankMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlankMesh"));
	PlankMesh->SetupAttachment(DoorRoot);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(DoorRoot);

	FrameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlankMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADoorPath::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateDoorOrientation();
}

void ADoorPath::BeginPlay()
{
	Super::BeginPlay();
	UpdateDoorOrientation();
}

void ADoorPath::OnSpanApplied()
{
	Super::OnSpanApplied();
	UpdateDoorOrientation();
}

bool ADoorPath::IsPraticable_Implementation(AActor* MovingActor, FIntPoint FromCell) const
{
	return bIsOpen && Super::IsPraticable_Implementation(MovingActor, FromCell);
}

void ADoorPath::SetDoorOpen()
{
	if (bIsOpen)
	{
		return;
	}
	bIsOpen = true;
	OnDoorStateChanged(true);
}

bool ADoorPath::FindLeverCell(FIntPoint& OutLeverCell) const
{
	UWorld* World = GetWorld();
	const AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
	if (!World || !IsValid(Grid) || !IsResolved())
	{
		return false;
	}

	// Fonctionne dans l'editeur comme en jeu
	for (ALeverCell* Lever : TActorRange<ALeverCell>(World))
	{
		if (!IsValid(Lever))
		{
			continue;
		}

		const FIntPoint LeverCoordinates = Grid->WorldToCell(Lever->GetActorLocation());
		if (LeverCoordinates == CellACoordinates || LeverCoordinates == CellBCoordinates)
		{
			OutLeverCell = LeverCoordinates;
			return true;
		}
	}
	return false;
}

void ADoorPath::UpdateDoorOrientation()
{
	if (!IsValid(DoorRoot) || !IsResolved())
	{
		return;
	}

	// Cote vise : le levier s'il existe, sinon la cellule B par defaut
	FIntPoint TargetCell = CellBCoordinates;
	FIntPoint LeverCell;
	if (FindLeverCell(LeverCell))
	{
		TargetCell = LeverCell;
	}

	// Direction du milieu du chemin vers la cellule visee, en coordonnees de grille
	const float DeltaX = TargetCell.X - (CellACoordinates.X + CellBCoordinates.X) * 0.5f;
	const float DeltaY = TargetCell.Y - (CellACoordinates.Y + CellBCoordinates.Y) * 0.5f;

	// Rotation (dans le repere de la grille) pour que le +Y local pointe vers la cellule : Est = 0, Sud = 90, Ouest = 180, Nord = 270
	float DoorYaw = 0.0f;
	if (FMath::Abs(DeltaY) >= FMath::Abs(DeltaX))
	{
		if (DeltaY < 0.0f)
		{
			DoorYaw = 180.0f;
		}
	}
	else if (DeltaX >= 0.0f)
	{
		DoorYaw = 270.0f;
	}
	else
	{
		DoorYaw = 90.0f;
	}

	// Le chemin est deja tourne de 0 (axe X) ou 90 degres (axe Y) : on compense
	float PathYaw = 90.0f;
	if (IsAlongX())
	{
		PathYaw = 0.0f;
	}

	DoorRoot->SetRelativeRotation(FRotator(0.0f, DoorYaw - PathYaw, 0.0f));
}
