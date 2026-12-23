#include "MainCellComponent.h"
#include "GridManager.h"
#include "Grid/GridCellBehaviour.h"
#include "Pawns/MasterPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AMainCell::AMainCell() {
	PrimaryActorTick.bCanEverTick = false;

	CellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CellMesh"));
	SetRootComponent(CellMesh);
	// Le mesh et la rotation changent selon les chemins connectés (y compris au runtime)
	CellMesh->SetMobility(EComponentMobility::Movable);
	CellMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CellMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	CellMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AMainCell::InitializeCell(AGridManager* InGridManager, FIntVector2 InCoords) {
	GridManager = InGridManager;
	CellCoordinates = InCoords;
}

// Faire tourner un masque d'un quart de tour horaire : Nord -> Est -> Sud -> Ouest -> Nord
static uint8 RotateMaskClockwise(uint8 Mask) {
	return static_cast<uint8>(((Mask << 1) | (Mask >> 3)) & 0xF);
}

void AMainCell::ApplyConnectionMask(uint8 NewMask) {
	ConnectionMask = NewMask;

	if (ShapeMeshes.Num() == 0 || !IsValid(CellMesh)) {
		return;
	}

	struct FShapeDefinition {
		ECellShape Shape;
		uint8 BaseMask;
	};
	static const FShapeDefinition Definitions[] = {
		{ ECellShape::Isolated,  0b0000 },
		{ ECellShape::DeadEnd,   0b0001 },
		{ ECellShape::Straight,  0b0101 },
		{ ECellShape::Corner,    0b0011 },
		{ ECellShape::TJunction, 0b1011 },
		{ ECellShape::Cross,     0b1111 },
	};

	for (const FShapeDefinition& Definition : Definitions) {
		uint8 RotatedMask = Definition.BaseMask;
		for (int32 Quarter = 0; Quarter < 4; ++Quarter) {
			if (RotatedMask == NewMask) {
				const TObjectPtr<UStaticMesh>* Mesh = ShapeMeshes.Find(Definition.Shape);
				if (Mesh && *Mesh) {
					CellMesh->SetStaticMesh(*Mesh);

					// Un yaw positif tourne Nord (+X) vers Est (+Y), comme l'ordre de EGridDirection
					FQuat GridRotation = FQuat::Identity;
					if (IsValid(GridManager)) {
						GridRotation = GridManager->GetActorQuat();
					}
					SetActorRotation(GridRotation * FRotator(0.0f, 90.0f * Quarter, 0.0f).Quaternion());
				}
				return;
			}
			RotatedMask = RotateMaskClockwise(RotatedMask);
		}
	}
}

bool AMainCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return IsValid(Pawn);
}

void AMainCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn)) {
		return;
	}

	for (UGridCellBehaviour* Behaviour : Behaviours) {
		// Un pion déjà parti (téléporté) ne déclenche pas les comportements suivants
		if (!IsValid(Behaviour) || Pawn->CurrentGridPosition != CellCoordinates) {
			continue;
		}
		if (Behaviour->CanActivate(this, Pawn)) {
			Behaviour->Execute(this, Pawn);
		}
	}
}

bool AMainCell::HasBehaviour(TSubclassOf<UGridCellBehaviour> BehaviourClass) const {
	for (const UGridCellBehaviour* Behaviour : Behaviours) {
		if (IsValid(Behaviour) && Behaviour->IsA(BehaviourClass)) {
			return true;
		}
	}
	return false;
}

void AMainCell::PostActorCreated() {
	Super::PostActorCreated();

	if (HasAnyFlags(RF_Transient)) {
		return;
	}

#if WITH_EDITOR
	bIsBeingPlaced = true;
	SnapToNearestCellInEditor(true);
	bIsBeingPlaced = false;
#endif
}

#if WITH_EDITOR
void AMainCell::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (bFinished) {
		bIsBeingPlaced = true;
		SnapToNearestCellInEditor(true);
		bIsBeingPlaced = false;
	}
}

void AMainCell::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (GetWorld() && !GetWorld()->IsGameWorld()) {
		if (!IsValid(GridManager)) {
			GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
		}

		if (IsValid(GridManager) && !GridManager->bIsUpdatingLevel) {
			bIsBeingPlaced = true;
			SetActorLocation(GridManager->GridToWorldLocation(CellCoordinates));
			GridManager->RefreshLevelLayout();
			bIsBeingPlaced = false;
		}
	}
}

void AMainCell::Destroyed() {
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld()) {
		AGridManager* Manager = GridManager;
		if (!IsValid(Manager)) {
			Manager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
		}

		if (IsValid(Manager) && !Manager->bIsUpdatingLevel) {
			Manager->RefreshLevelLayout(nullptr, this);
		}
	}

	Super::Destroyed();
}

void AMainCell::SnapToNearestCellInEditor(bool bRefreshLayout) {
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

	FIntVector2 SnappedCell;
	if (GridManager->WorldToGridLocation(GetActorLocation(), SnappedCell, GridManager->EspaceCells * 0.75f)) {
		CellCoordinates = SnappedCell;
	}

	SetActorLocation(GridManager->GridToWorldLocation(CellCoordinates));

	if (GetAttachParentActor() != GridManager) {
		AttachToActor(GridManager, FAttachmentTransformRules::KeepWorldTransform);
	}

	if (bRefreshLayout) {
		GridManager->RefreshLevelLayout();
	}
}
#endif