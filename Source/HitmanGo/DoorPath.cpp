#include "DoorPath.h"
#include "LeverCell.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

ADoorPath::ADoorPath() {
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
	UpdateDoorOrientation();
}

bool ADoorPath::IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const {
	return bIsOpen;
}

void ADoorPath::SetDoorOpen() {
	if (bIsOpen) {
		return;
	}
	bIsOpen = true;
	OnDoorStateChanged(true);
}

bool ADoorPath::FindLeverCell(FIntVector2& OutLeverCell) const {
	UWorld* World = GetWorld();
	if (!World) {
		return false;
	}

	// Fonctionne dans l'éditeur comme en jeu, sans dépendre de l'enregistrement dans la grille
	for (TActorIterator<ALeverCell> It(World); It; ++It) {
		const ALeverCell* Lever = *It;
		if (!IsValid(Lever)) {
			continue;
		}
		if (Lever->CellCoordinates == GridCellPositionA || Lever->CellCoordinates == GridCellPositionB) {
			OutLeverCell = Lever->CellCoordinates;
			return true;
		}
	}
	return false;
}

void ADoorPath::UpdateDoorOrientation() {
	if (!IsValid(DoorRoot)) {
		return;
	}

	// Côté visé : le levier s'il existe, sinon B par défaut
	FIntVector2 TargetCell = GridCellPositionB;
	FIntVector2 LeverCell;
	if (FindLeverCell(LeverCell)) {
		TargetCell = LeverCell;
	}

	// Direction du milieu du chemin vers la case visée, en coordonnées de grille
	const float DeltaX = TargetCell.X - PathCoordinates.X;
	const float DeltaY = TargetCell.Y - PathCoordinates.Y;

	// Même convention que les tuiles d'AMainPath : +Y local vers Est = 0, Sud = 90, Ouest = 180, Nord = 270
	float Yaw = 0.0f;
	if (FMath::Abs(DeltaY) >= FMath::Abs(DeltaX)) {
		Yaw = (DeltaY >= 0.0f) ? 0.0f : 180.0f;
	}
	else {
		Yaw = (DeltaX >= 0.0f) ? 270.0f : 90.0f;
	}

	DoorRoot->SetRelativeRotation(FRotator(0.0f, Yaw, 0.0f));
}
