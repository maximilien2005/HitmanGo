#include "DoorPath.h"
#include "Grid/DoorBehaviour.h"
#include "Grid/LeverBehaviour.h"
#include "Grid/MainCellComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

ADoorPath::ADoorPath() {
	Behaviours.Add(CreateDefaultSubobject<UDoorBehaviour>(TEXT("DoorBehaviour")));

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

void ADoorPath::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);
	UpdateDoorOrientation();
}

void ADoorPath::BeginPlay() {
	Super::BeginPlay();
	UpdateDoorOrientation();
}

void ADoorPath::RebuildSegments() {
	Super::RebuildSegments();

	// Les extrémités ont pu changer : on réoriente la porte
	UpdateDoorOrientation();
}

UDoorBehaviour* ADoorPath::FindDoorBehaviour() const {
	for (UGridPathBehaviour* Behaviour : Behaviours) {
		if (UDoorBehaviour* DoorBehaviour = Cast<UDoorBehaviour>(Behaviour)) {
			return DoorBehaviour;
		}
	}
	return nullptr;
}

void ADoorPath::SetDoorOpen() {
	ReceiveSignal(nullptr);
}

bool ADoorPath::IsDoorOpen() const {
	const UDoorBehaviour* DoorBehaviour = FindDoorBehaviour();
	if (!IsValid(DoorBehaviour)) {
		return true;
	}
	return DoorBehaviour->bIsOpen;
}

void ADoorPath::OnGridLayoutChanged(const AMainCell* IgnoredCell) {
	UpdateDoorOrientation(IgnoredCell);
}

bool ADoorPath::FindLeverCell(FIntVector2& OutLeverCell, const AMainCell* IgnoredCell) const {
	UWorld* World = GetWorld();
	if (!World) {
		return false;
	}

	// Fonctionne dans l'éditeur comme en jeu, sans dépendre de l'enregistrement dans la grille
	for (TActorIterator<AMainCell> It(World); It; ++It) {
		const AMainCell* Cell = *It;
		if (!IsValid(Cell) || Cell == IgnoredCell || Cell->IsActorBeingDestroyed() || !Cell->HasBehaviour(ULeverBehaviour::StaticClass())) {
			continue;
		}
		if (Cell->CellCoordinates == GridCellPositionA || Cell->CellCoordinates == GridCellPositionB) {
			OutLeverCell = Cell->CellCoordinates;
			return true;
		}
	}
	return false;
}

void ADoorPath::UpdateDoorOrientation(const AMainCell* IgnoredCell) {
	if (!IsValid(DoorRoot)) {
		return;
	}

	// Côté visé : le levier s'il existe, sinon B par défaut
	FIntVector2 TargetCell = GridCellPositionB;
	FIntVector2 LeverCell;
	if (FindLeverCell(LeverCell, IgnoredCell)) {
		TargetCell = LeverCell;
	}

	// Direction du milieu du chemin vers la case visée, en coordonnées de grille
	const float DeltaX = TargetCell.X - PathCoordinates.X;
	const float DeltaY = TargetCell.Y - PathCoordinates.Y;

	// Même convention que les tuiles d'AMainPath : +Y local vers Est = 0, Sud = 90, Ouest = 180, Nord = 270
	float Yaw = 0.0f;
	if (FMath::Abs(DeltaY) >= FMath::Abs(DeltaX)) {
		if (DeltaY < 0.0f) {
			Yaw = 180.0f;
		}
	}
	else if (DeltaX >= 0.0f) {
		Yaw = 270.0f;
	}
	else {
		Yaw = 90.0f;
	}

	DoorRoot->SetRelativeRotation(FRotator(0.0f, Yaw - GetPathYaw(), 0.0f));
}
