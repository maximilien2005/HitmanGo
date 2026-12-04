#include "MainPathComponent.h"
#include "GridManager.h"
#include "Pawns/MasterPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AMainPath::AMainPath() {
	PrimaryActorTick.bCanEverTick = false;

	PathMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PathMesh"));
	SetRootComponent(PathMesh);
	PathMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PathMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	PathMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

bool AMainPath::IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const {
	return true;
}

void AMainPath::ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords) {}

void AMainPath::PostActorCreated() {
	Super::PostActorCreated();

	if (HasAnyFlags(RF_Transient)) {
		return;
	}

#if WITH_EDITOR
	SnapToNearestPathSlotInEditor(true);
#endif
}

#if WITH_EDITOR
void AMainPath::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (bFinished) {
		SnapToNearestPathSlotInEditor(true);
	}
}

void AMainPath::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (GetWorld() && !GetWorld()->IsGameWorld()) {
		if (!IsValid(GridManager)) {
			GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
		}

		if (IsValid(GridManager) && !GridManager->bIsSyncingFromDataAsset) {
			PathCoordinates = FVector2D((GridCellPositionA.X + GridCellPositionB.X) * 0.5f, (GridCellPositionA.Y + GridCellPositionB.Y) * 0.5f);
			FVector LocalPos(PathCoordinates.X * GridManager->EspaceCells, PathCoordinates.Y * GridManager->EspaceCells, 0.0f);
			FRotator LocalRot = (GridCellPositionA.Y == GridCellPositionB.Y) ? FRotator(0.0f, 90.0f, 0.0f) : FRotator::ZeroRotator;

			SetActorLocationAndRotation(
				GridManager->GetActorTransform().TransformPosition(LocalPos),
				GridManager->GetActorTransform().TransformRotation(LocalRot.Quaternion()).Rotator()
			);
			GridManager->SyncDataAssetFromLevel();
		}
	}
}

void AMainPath::Destroyed() {
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld()) {
		AGridManager* Manager = IsValid(GridManager)
			? GridManager
			: Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));

		if (IsValid(Manager) && !Manager->bIsSyncingFromDataAsset) {
			Manager->SyncDataAssetFromLevel(nullptr, this, nullptr);
		}
	}

	Super::Destroyed();
}

void AMainPath::SnapToNearestPathSlotInEditor(bool bSyncDataAsset) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}

	if (!IsValid(GridManager) || GridManager->bIsSyncingFromDataAsset || GridManager->EspaceCells <= 0.0f) {
		return;
	}

	FVector LocalLoc = GridManager->GetActorTransform().InverseTransformPosition(GetActorLocation());
	float GridX = LocalLoc.X / GridManager->EspaceCells;
	float GridY = LocalLoc.Y / GridManager->EspaceCells;

	// Candidat horizontal : (X, Y) <-> (X, Y + 1)
	int32 HorizX = FMath::RoundToInt(GridX);
	int32 HorizY = FMath::FloorToInt(GridY);
	FVector2D HorizMid(static_cast<float>(HorizX), static_cast<float>(HorizY) + 0.5f);

	// Candidat vertical : (X, Y) <-> (X + 1, Y)
	int32 VertX = FMath::FloorToInt(GridX);
	int32 VertY = FMath::RoundToInt(GridY);
	FVector2D VertMid(static_cast<float>(VertX) + 0.5f, static_cast<float>(VertY));

	float DistHoriz = FVector2D::Distance(FVector2D(GridX, GridY), HorizMid);
	float DistVert = FVector2D::Distance(FVector2D(GridX, GridY), VertMid);

	FRotator LocalRot;
	if (DistHoriz <= DistVert) {
		GridCellPositionA = FIntVector2(HorizX, HorizY);
		GridCellPositionB = FIntVector2(HorizX, HorizY + 1);
		PathCoordinates = HorizMid;
		LocalRot = FRotator::ZeroRotator;
	}
	else {
		GridCellPositionA = FIntVector2(VertX, VertY);
		GridCellPositionB = FIntVector2(VertX + 1, VertY);
		PathCoordinates = VertMid;
		LocalRot = FRotator(0.0f, 90.0f, 0.0f);
	}

	FVector SnappedLocalPos(PathCoordinates.X * GridManager->EspaceCells, PathCoordinates.Y * GridManager->EspaceCells, 0.0f);
	SetActorLocationAndRotation(
		GridManager->GetActorTransform().TransformPosition(SnappedLocalPos),
		GridManager->GetActorTransform().TransformRotation(LocalRot.Quaternion()).Rotator()
	);

	if (bSyncDataAsset) {
		GridManager->SyncDataAssetFromLevel();
	}
}
#endif