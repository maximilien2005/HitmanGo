#include "MainCellComponent.h"
#include "Grid/GridManager.h"
#include "Path/MainPathComponent.h"

#include "Pawns/MasterPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AMainCell::AMainCell() {
	PrimaryActorTick.bCanEverTick = false;

	CellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CellMesh"));
	SetRootComponent(CellMesh);
	CellMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CellMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	CellMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AMainCell::InitializeCell(AGridManager* InGridManager, FIntVector2 InCoords) {
	GridManager = InGridManager;
	CellCoordinates = InCoords;
}

AMainPath* AMainCell::GetPathInDirection(EGridDirection Direction) const {
	AMainPath* const* FoundPath = CellLinks.Find(Direction);
	if (FoundPath && IsValid(*FoundPath)) {
		return *FoundPath;
	}
	return nullptr;
}

void AMainCell::SetPathInDirection(EGridDirection Direction, AMainPath* PathActor) {
#if WITH_EDITOR
	Modify();
#endif
	if (IsValid(PathActor)) {
		CellLinks.Add(Direction, PathActor);
	}
	else {
		CellLinks.Remove(Direction);
	}
}

void AMainCell::RemovePath(const AMainPath* PathActor) {
	TArray<EGridDirection> DirectionsToRemove;
	for (const TPair<EGridDirection, AMainPath*>& LinkPair : CellLinks) {
		if (LinkPair.Value == PathActor) {
			DirectionsToRemove.Add(LinkPair.Key);
		}
	}

	if (DirectionsToRemove.Num() == 0) {
		return;
	}

#if WITH_EDITOR
	Modify();
#endif
	for (EGridDirection Direction : DirectionsToRemove) {
		CellLinks.Remove(Direction);
	}
}

void AMainCell::RemoveInvalidLinks() {
	TArray<EGridDirection> DirectionsToRemove;
	for (const TPair<EGridDirection, AMainPath*>& LinkPair : CellLinks) {
		if (!IsValid(LinkPair.Value) || LinkPair.Value->IsActorBeingDestroyed()) {
			DirectionsToRemove.Add(LinkPair.Key);
		}
	}
	for (EGridDirection Direction : DirectionsToRemove) {
		CellLinks.Remove(Direction);
	}
}

bool AMainCell::ContainsPath(const AMainPath* PathActor) const {
	for (const TPair<EGridDirection, AMainPath*>& LinkPair : CellLinks) {
		if (LinkPair.Value == PathActor) {
			return true;
		}
	}
	return false;
}

bool AMainCell::HasAnyPath() const {
	for (const TPair<EGridDirection, AMainPath*>& LinkPair : CellLinks) {
		if (IsValid(LinkPair.Value)) {
			return true;
		}
	}
	return false;
}

bool AMainCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return IsValid(Pawn);
}

void AMainCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {}

void AMainCell::PostActorCreated() {
	Super::PostActorCreated();

	if (HasAnyFlags(RF_Transient)) {
		return;
	}

#if WITH_EDITOR
	SnapToNearestCellInEditor();
#endif
}

#if WITH_EDITOR
void AMainCell::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (bFinished) {
		SnapToNearestCellInEditor();
	}
}

void AMainCell::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}

	if (IsValid(GridManager)) {
		SetActorLocation(GridManager->GridToWorldLocation(CellCoordinates));
		GridManager->RefreshDebugCoords();
	}
}

void AMainCell::Destroyed() {
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && IsValid(GridManager)) {
		GridManager->RefreshDebugCoords();
	}

	Super::Destroyed();
}

void AMainCell::SnapToNearestCellInEditor() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}

	if (!IsValid(GridManager)) {
		return;
	}

	FIntVector2 SnappedCell = CellCoordinates;
	if (GridManager->WorldToGridLocation(GetActorLocation(), SnappedCell, GridManager->EspaceCells * 100.0f)) {
		bool bValidPlacement = true;
		for (TActorIterator<AMainCell> It(World); It; ++It) {
			AMainCell* OtherCell = *It;
			if (!IsValid(OtherCell) || OtherCell == this || OtherCell->IsActorBeingDestroyed()) {
				continue;
			}

			const int32 DistX = FMath::Abs(OtherCell->CellCoordinates.X - SnappedCell.X);
			const int32 DistY = FMath::Abs(OtherCell->CellCoordinates.Y - SnappedCell.Y);

			if ((DistX + DistY) <= 1) {
				bValidPlacement = false;
				break;
			}
		}

		if (bValidPlacement) {
			CellCoordinates = SnappedCell;
		}
		else {
			UE_LOG(LogTemp, Warning, TEXT("AMainCell : Placement invalide en (%d, %d) — trop proche d'une autre cellule !"), SnappedCell.X, SnappedCell.Y);
		}
	}

	SetActorLocation(GridManager->GridToWorldLocation(CellCoordinates));
	GridManager->RefreshDebugCoords();
}
#endif