#include "MainPathComponent.h"
#include "GridManager.h"
#include "Grid/GridPathBehaviour.h"
#include "HitmanGo.h"
#include "MainCellComponent.h"
#include "EngineUtils.h"
#include "Pawns/MasterPawn.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Containers/Ticker.h"

AMainPath::AMainPath() {
	PrimaryActorTick.bCanEverTick = false;

	PathRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PathRoot"));
	SetRootComponent(PathRoot);

	MiddleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MiddleMesh"));
	LeftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftMesh"));
	RightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightMesh"));
	SetupPathMesh(MiddleMesh);
	SetupPathMesh(LeftMesh);
	SetupPathMesh(RightMesh);
}

void AMainPath::SetupPathMesh(UStaticMeshComponent* Mesh) {
	Mesh->SetupAttachment(PathRoot);
	// Déplacés et étirés quand la distance change
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

float AMainPath::GetPathYaw() const {
	const int32 DeltaX = GridCellPositionB.X - GridCellPositionA.X;
	const int32 DeltaY = GridCellPositionB.Y - GridCellPositionA.Y;
	if (DeltaX == 0 && DeltaY == 0) {
		return 0.0f;
	}
	return FVector(DeltaX, DeltaY, 0.0f).Rotation().Yaw;
}

bool AMainPath::IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const {
	// Il faut que tous les comportements acceptent
	for (const UGridPathBehaviour* Behaviour : Behaviours) {
		if (IsValid(Behaviour) && !Behaviour->IsPraticable(this, MovingActor, FromCell)) {
			return false;
		}
	}
	return true;
}

void AMainPath::ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords) {
	for (UGridPathBehaviour* Behaviour : Behaviours) {
		if (IsValid(Behaviour)) {
			Behaviour->OnTraversed(this, Pawn);
		}
	}
}

bool AMainPath::ReceiveSignal(AMasterPawn* Sender) {
	bool bReacted = false;
	for (UGridPathBehaviour* Behaviour : Behaviours) {
		if (IsValid(Behaviour) && Behaviour->OnSignal(this, Sender)) {
			bReacted = true;
		}
	}
	return bReacted;
}

void AMainPath::CopyBehavioursFrom(const AMainPath& Source) {
	Modify();
	Behaviours.Reset();
	for (const UGridPathBehaviour* Behaviour : Source.Behaviours) {
		if (IsValid(Behaviour)) {
			Behaviours.Add(DuplicateObject<UGridPathBehaviour>(Behaviour, this));
		}
	}
}

void AMainPath::ApplyEndpoints(FIntVector2 NewCellA, FIntVector2 NewCellB) {
	GridCellPositionA = NewCellA;
	GridCellPositionB = NewCellB;
	PathCoordinates = FVector2D((NewCellA.X + NewCellB.X) * 0.5f, (NewCellA.Y + NewCellB.Y) * 0.5f);

	// L'acteur est placé au milieu du chemin et orienté de A vers B
	if (IsValid(GridManager) && GridManager->EspaceCells > 0.0f) {
		const float Spacing = GridManager->EspaceCells;
		const FTransform& GridTransform = GridManager->GetActorTransform();
		SetActorLocationAndRotation(
			GridTransform.TransformPosition(FVector(PathCoordinates.X * Spacing, PathCoordinates.Y * Spacing, 0.0f)),
			GridTransform.GetRotation() * FRotator(0.0f, GetPathYaw(), 0.0f).Quaternion()
		);
	}

	RebuildSegments();
}

void AMainPath::RebuildSegments() {
	const int32 DeltaX = GridCellPositionB.X - GridCellPositionA.X;
	const int32 DeltaY = GridCellPositionB.Y - GridCellPositionA.Y;

	bInvalidSegment = ((DeltaX != 0) == (DeltaY != 0));
	PathLength = FMath::Abs(DeltaX) + FMath::Abs(DeltaY);

	if (bInvalidSegment || !IsValid(GridManager) || GridManager->EspaceCells <= 0.0f) {
		return;
	}
	if (!IsValid(MiddleMesh) || !IsValid(LeftMesh) || !IsValid(RightMesh)) {
		return;
	}

	// Exemple : 200 entre les cases donne un scale de 1 et des extrémités à -100 / +100
	const float Distance = PathLength * GridManager->EspaceCells;
	const float MiddleLength = FMath::Max(Distance - 2.0f * EndOffset, 0.0f);
	const float EndPosition = MiddleLength * 0.5f + EndOffset;

	// Seul l'axe X change : Y et Z restent ceux réglés dans le Blueprint
	FVector MiddleScale = MiddleMesh->GetRelativeScale3D();
	MiddleScale.X = MiddleLength / MiddleBaseLength;
	MiddleMesh->SetRelativeScale3D(MiddleScale);

	FVector LeftLocation = LeftMesh->GetRelativeLocation();
	LeftLocation.X = -EndPosition;
	LeftMesh->SetRelativeLocation(LeftLocation);

	FVector RightLocation = RightMesh->GetRelativeLocation();
	RightLocation.X = EndPosition;
	RightMesh->SetRelativeLocation(RightLocation);
}

void AMainPath::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && FindGridManagerInEditor()) {
		RebuildSegments();
	}
#endif
}

void AMainPath::PostActorCreated() {
	Super::PostActorCreated();

	if (HasAnyFlags(RF_Transient)) {
		return;
	}

#if WITH_EDITOR
	// Les chemins créés par le GridManager (garde active) reçoivent leurs extrémités autrement.
	if (FindGridManagerInEditor() && !GridManager->bIsUpdatingLevel) {
		bPendingDropPlacement = true;
		PlaceFromWorldLocation();
		RequestDeferredSync();
	}
#endif
}

#if WITH_EDITOR
// La synchro peut remplacer ou supprimer ce chemin : on la lance à la frame suivante
void AMainPath::RequestDeferredSync() {
	TWeakObjectPtr<AGridManager> WeakManager(GridManager);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakManager](float DeltaTime) {
		AGridManager* Manager = WeakManager.Get();
		if (IsValid(Manager)) {
			Manager->RefreshLevelLayout();
		}
		return false;
	}));
}

bool AMainPath::FindGridManagerInEditor() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return false;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}

	return IsValid(GridManager) && GridManager->EspaceCells > 0.0f;
}

void AMainPath::PlaceFromWorldLocation() {
	const float Spacing = GridManager->EspaceCells;
	const FVector LocalLocation = GridManager->GetActorTransform().InverseTransformPosition(GetActorLocation());
	const float DropX = LocalLocation.X / Spacing;
	const float DropY = LocalLocation.Y / Spacing;
	const int32 RowX = FMath::RoundToInt(DropX);
	const int32 ColumnY = FMath::RoundToInt(DropY);

	bool bFoundLowX = false, bFoundHighX = false, bFoundLowY = false, bFoundHighY = false;
	int32 LowX = 0, HighX = 0, LowY = 0, HighY = 0;

	for (TActorIterator<AMainCell> Iterator(GetWorld()); Iterator; ++Iterator) {
		const AMainCell* CellActor = *Iterator;
		if (!IsValid(CellActor) || CellActor->IsActorBeingDestroyed()) {
			continue;
		}

		const FIntVector2 Cell = CellActor->CellCoordinates;
		if (Cell.X == RowX) {
			if (Cell.Y < DropY && (!bFoundLowY || Cell.Y > LowY)) {
				LowY = Cell.Y;
				bFoundLowY = true;
			}
			if (Cell.Y > DropY && (!bFoundHighY || Cell.Y < HighY)) {
				HighY = Cell.Y;
				bFoundHighY = true;
			}
		}
		if (Cell.Y == ColumnY) {
			if (Cell.X < DropX && (!bFoundLowX || Cell.X > LowX)) {
				LowX = Cell.X;
				bFoundLowX = true;
			}
			if (Cell.X > DropX && (!bFoundHighX || Cell.X < HighX)) {
				HighX = Cell.X;
				bFoundHighX = true;
			}
		}
	}

	const bool bCanLinkAlongX = bFoundLowX && bFoundHighX;
	const bool bCanLinkAlongY = bFoundLowY && bFoundHighY;

	bool bAlongX = FMath::Abs(DropY - ColumnY) < FMath::Abs(DropX - RowX);
	if (bCanLinkAlongX != bCanLinkAlongY) {
		bAlongX = bCanLinkAlongX;
	}

	if (bAlongX) {
		ApplyEndpoints(
			FIntVector2(bCanLinkAlongX ? LowX : RowX - 1, ColumnY),
			FIntVector2(bCanLinkAlongX ? HighX : RowX + 1, ColumnY)
		);
	}
	else {
		ApplyEndpoints(
			FIntVector2(RowX, bCanLinkAlongY ? LowY : ColumnY - 1),
			FIntVector2(RowX, bCanLinkAlongY ? HighY : ColumnY + 1)
		);
	}

	if (GetAttachParentActor() != GridManager) {
		AttachToActor(GridManager, FAttachmentTransformRules::KeepWorldTransform);
	}
}

void AMainPath::RotateQuarterTurn() {
	const float CenterX = (GridCellPositionA.X + GridCellPositionB.X) * 0.5f;
	const float CenterY = (GridCellPositionA.Y + GridCellPositionB.Y) * 0.5f;
	const float HalfDistance = PathLength * 0.5f;

	if (GridCellPositionA.X == GridCellPositionB.X) {
		ApplyEndpoints(
			FIntVector2(FMath::RoundToInt(CenterX - HalfDistance), FMath::RoundToInt(CenterY)),
			FIntVector2(FMath::RoundToInt(CenterX + HalfDistance), FMath::RoundToInt(CenterY))
		);
	}
	else {
		ApplyEndpoints(
			FIntVector2(FMath::RoundToInt(CenterX), FMath::RoundToInt(CenterY - HalfDistance)),
			FIntVector2(FMath::RoundToInt(CenterX), FMath::RoundToInt(CenterY + HalfDistance))
		);
	}
}

void AMainPath::RemoveOverlappingPaths() {
	UWorld* World = GetWorld();
	if (!World || !IsValid(GridManager)) {
		return;
	}

	FPathSegment NewSegment;
	NewSegment.GridCellPositionA = GridCellPositionA;
	NewSegment.GridCellPositionB = GridCellPositionB;
	if (!NewSegment.IsValidSegment()) {
		return;
	}

	TArray<AMainPath*> PathsToRemove;
	for (TActorIterator<AMainPath> Iterator(World); Iterator; ++Iterator) {
		AMainPath* OtherPath = *Iterator;
		if (!IsValid(OtherPath) || OtherPath == this || OtherPath->IsActorBeingDestroyed() || OtherPath->IsEditorPreview()) {
			continue;
		}

		FPathSegment OtherSegment;
		OtherSegment.GridCellPositionA = OtherPath->GridCellPositionA;
		OtherSegment.GridCellPositionB = OtherPath->GridCellPositionB;
		if (OtherSegment.IsValidSegment() && NewSegment.OverlapsWith(OtherSegment)) {
			PathsToRemove.Add(OtherPath);
		}
	}

	TGuardValue<bool> SyncGuard(GridManager->bIsUpdatingLevel, true);
	for (AMainPath* OldPath : PathsToRemove) {
		UE_LOG(LogHitmanGo, Warning, TEXT("Chemin %s remplacé par %s"), *GetNameSafe(OldPath), *GetNameSafe(this));
		OldPath->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		World->DestroyActor(OldPath);
	}
}

void AMainPath::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (!bFinished || IsEditorPreview() || !FindGridManagerInEditor() || GridManager->bIsUpdatingLevel) {
		return;
	}

	bPendingDropPlacement = false;

	const FTransform& GridTransform = GridManager->GetActorTransform();
	const float Spacing = GridManager->EspaceCells;
	const FVector LocalLocation = GridTransform.InverseTransformPosition(GetActorLocation());
	const bool bMoved = !FMath::IsNearlyEqual(LocalLocation.X / Spacing, PathCoordinates.X, 0.05f)
		|| !FMath::IsNearlyEqual(LocalLocation.Y / Spacing, PathCoordinates.Y, 0.05f);

	// Écart avec l'orientation attendue : un quart de tour demandé par l'utilisateur
	const float CurrentYaw = GridTransform.InverseTransformRotation(GetActorQuat()).Rotator().Yaw;
	const float LocalYaw = FMath::Abs(FRotator::NormalizeAxis(CurrentYaw - GetPathYaw()));
	const bool bRotatedQuarterTurn = (LocalYaw > 45.0f && LocalYaw < 135.0f);

	if (!bMoved && bRotatedQuarterTurn) {
		RotateQuarterTurn();
	}
	else {
		PlaceFromWorldLocation();
		RemoveOverlappingPaths();
	}

	RequestDeferredSync();
}

void AMainPath::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (IsEditorPreview() || !FindGridManagerInEditor() || GridManager->bIsUpdatingLevel) {
		return;
	}

	ApplyEndpoints(GridCellPositionA, GridCellPositionB);
	RequestDeferredSync();
}

void AMainPath::Destroyed() {
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && !IsEditorPreview()) {
		AGridManager* Manager = GridManager;
		if (!IsValid(Manager)) {
			Manager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
		}

		if (IsValid(Manager) && !Manager->bIsUpdatingLevel) {
			Manager->RefreshLevelLayout(this, nullptr);
		}
	}

	Super::Destroyed();
}
#endif
