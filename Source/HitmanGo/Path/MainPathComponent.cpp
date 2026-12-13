#include "MainPathComponent.h"
#include "Grid/GridManager.h"
#include "Cells/MainCellComponent.h"
#include "Pawns/MasterPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AMainPath::AMainPath() {
	PrimaryActorTick.bCanEverTick = false;

	PathMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PathMesh"));
	SetRootComponent(PathMesh);
	PathMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PathMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	PathMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AMainPath::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);
	RebuildSegments();
}

void AMainPath::BeginPlay() {
	Super::BeginPlay();

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
	}
	RebuildSegments();
}

void AMainPath::PostActorCreated() {
	Super::PostActorCreated();

	if (HasAnyFlags(RF_Transient)) {
		return;
	}

#if WITH_EDITOR
	SnapToNearestCellInEditor();
#endif
}

bool AMainPath::IsLinkedToTwoCells() const {
	return IsValid(CellA) && IsValid(CellB) && CellA != CellB;
}

AMainCell* AMainPath::GetOtherCell(const AMainCell* ActualCell) const {
	if (!IsValid(ActualCell)) {
		return nullptr;
	}
	if (ActualCell == CellA) {
		return CellB;
	}
	if (ActualCell == CellB) {
		return CellA;
	}
	return nullptr;
}

FRotator AMainPath::ComputeVisualRotation(EGridDirection Direction) const {
	FRotator Rot = IsValid(GridManager) ? GridManager->DirectionToWorldRotation(Direction) : FRotator::ZeroRotator;

	const bool bAlongX = (Direction == EGridDirection::North || Direction == EGridDirection::South);
	Rot.Yaw += bAlongX ? YawOffsetAxisX : YawOffsetAxisY;

	if (bFlipFacing) {
		Rot.Yaw += 180.0f;
	}

	Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw);
	return Rot;
}

bool AMainPath::IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const {
	return true;
}

AMainCell* AMainPath::GetDestinationCell(const AMainCell* ActualCell, AActor* MovingActor) const {
	AMainCell* TargetCell = GetOtherCell(ActualCell);
	if (!IsValid(TargetCell)) {
		return nullptr;
	}

	if (!IsPraticable(MovingActor, ActualCell->CellCoordinates)) {
		return nullptr;
	}

	return TargetCell;
}

void AMainPath::ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords) {}

void AMainPath::RebuildSegments() {
	for (UStaticMeshComponent* SegComp : SegmentComponents) {
		if (IsValid(SegComp)) {
			SegComp->DestroyComponent();
		}
	}
	SegmentComponents.Empty();

	if (!IsValid(GridManager)) {
		UWorld* World = GetWorld();
		if (World) {
			GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
		}
	}

	if (!IsValid(GridManager) || !IsLinkedToTwoCells()) {
		if (IsValid(PathMesh)) {
			PathMesh->SetVisibility(true, false);
			PathMesh->SetRelativeScale3D(FVector::OneVector);
		}
		return;
	}

	const FIntVector2 CoordsA = CellA->CellCoordinates;
	const FIntVector2 CoordsB = CellB->CellCoordinates;

	const FVector WorldA = GridManager->GridToWorldLocation(CoordsA);
	const FVector WorldB = GridManager->GridToWorldLocation(CoordsB);
	const FVector MidWorld = (WorldA + WorldB) * 0.5f;

	EGridDirection DirAToB;
	if (!GridManager->GetDirectionBetweenCells(CoordsA, CoordsB, DirAToB)) {
		return;
	}

	// Rotation visuelle (offset par axe + flip). La logique de direction reste inchangée.
	const FRotator VisualRot = ComputeVisualRotation(DirAToB);
	SetActorLocationAndRotation(MidWorld, VisualRot);

	const int32 GridSteps = FMath::Abs(CoordsB.X - CoordsA.X) + FMath::Abs(CoordsB.Y - CoordsA.Y);
	const int32 EmptySlots = FMath::Max(1, GridSteps - 1);

	if (IsValid(SegmentMesh)) {
		PathMesh->SetVisibility(false, false);
		PathMesh->SetRelativeScale3D(FVector::OneVector);

		const FIntVector2 StepOffset = GridManager->DirectionToOffset(DirAToB);
		for (int32 i = 1; i < GridSteps; ++i) {
			FIntVector2 SlotCoords(CoordsA.X + StepOffset.X * i, CoordsA.Y + StepOffset.Y * i);
			FVector SlotWorldPos = GridManager->GridToWorldLocation(SlotCoords);

			UStaticMeshComponent* Seg = NewObject<UStaticMeshComponent>(this);
			Seg->SetupAttachment(PathMesh);
			Seg->SetStaticMesh(SegmentMesh);
			Seg->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Seg->SetCollisionResponseToAllChannels(ECR_Ignore);
			Seg->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Seg->RegisterComponent();
			Seg->SetWorldLocationAndRotation(SlotWorldPos, VisualRot);

			SegmentComponents.Add(Seg);
		}
	}
	else if (IsValid(PathMesh)) {
		PathMesh->SetVisibility(true, false);

		// L'axe local qui longe le chemin dépend de l'offset appliqué (90° => axe Y local)
		const bool bAlongX = (DirAToB == EGridDirection::North || DirAToB == EGridDirection::South);
		const float AppliedOffset = bAlongX ? YawOffsetAxisX : YawOffsetAxisY;
		const bool bLocalYAlongPath = (FMath::Abs(FMath::RoundToInt(AppliedOffset / 90.0f)) % 2) == 1;

		const float Stretch = static_cast<float>(EmptySlots);
		PathMesh->SetRelativeScale3D(bLocalYAlongPath ? FVector(1.0f, Stretch, 1.0f) : FVector(Stretch, 1.0f, 1.0f));
	}
}

void AMainPath::ResolvePathConnections() {
	UWorld* World = GetWorld();
	if (!World) {
		return;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}
	if (!IsValid(GridManager) || GridManager->EspaceCells <= 0.0f) {
		return;
	}

	if (IsValid(CellA)) {
		CellA->RemovePath(this);
	}
	if (IsValid(CellB)) {
		CellB->RemovePath(this);
	}

	const FVector LocalLoc = GridManager->GetActorTransform().InverseTransformPosition(GetActorLocation());
	const float PivotGridX = LocalLoc.X / GridManager->EspaceCells;
	const float PivotGridY = LocalLoc.Y / GridManager->EspaceCells;
	const int32 RoundedX = FMath::RoundToInt(PivotGridX);
	const int32 RoundedY = FMath::RoundToInt(PivotGridY);

	auto FindCellsOnAxis = [&](bool bHorizontalLeftRight, AMainCell*& OutBefore, AMainCell*& OutAfter) -> bool {
		OutBefore = nullptr;
		OutAfter = nullptr;

		TArray<AMainCell*> AlignedCells;
		for (TActorIterator<AMainCell> It(World); It; ++It) {
			AMainCell* Candidate = *It;
			if (!IsValid(Candidate) || Candidate->IsActorBeingDestroyed()) {
				continue;
			}

			if (bHorizontalLeftRight && Candidate->CellCoordinates.X == RoundedX) {
				AlignedCells.Add(Candidate);
			}
			else if (!bHorizontalLeftRight && Candidate->CellCoordinates.Y == RoundedY) {
				AlignedCells.Add(Candidate);
			}
		}

		AlignedCells.Sort([bHorizontalLeftRight](const AMainCell& A, const AMainCell& B) {
			return bHorizontalLeftRight ? (A.CellCoordinates.Y < B.CellCoordinates.Y) : (A.CellCoordinates.X < B.CellCoordinates.X);
			});

		const float PivotAxisCoord = bHorizontalLeftRight ? PivotGridY : PivotGridX;
		for (AMainCell* Candidate : AlignedCells) {
			const float CandCoord = static_cast<float>(bHorizontalLeftRight ? Candidate->CellCoordinates.Y : Candidate->CellCoordinates.X);
			if (CandCoord < PivotAxisCoord - 0.01f) {
				OutBefore = Candidate;
			}
			else if (CandCoord > PivotAxisCoord + 0.01f && !IsValid(OutAfter)) {
				OutAfter = Candidate;
			}
		}

		return IsValid(OutBefore) && IsValid(OutAfter);
		};

	auto AreCellsFreeToLink = [&](AMainCell* A, AMainCell* B) -> bool {
		EGridDirection Dir;
		if (!IsValid(A) || !IsValid(B) || !GridManager->GetDirectionBetweenCells(A->CellCoordinates, B->CellCoordinates, Dir)) {
			return false;
		}
		AMainPath* ExistingA = A->GetPathInDirection(Dir);
		AMainPath* ExistingB = B->GetPathInDirection(AGridManager::GetOppositeDirection(Dir));
		return (!IsValid(ExistingA) || ExistingA == this) && (!IsValid(ExistingB) || ExistingB == this);
		};

	const bool bIsHalfX = !FMath::IsNearlyEqual(PivotGridX, static_cast<float>(RoundedX), 0.1f);
	const bool bIsHalfY = !FMath::IsNearlyEqual(PivotGridY, static_cast<float>(RoundedY), 0.1f);

	AMainCell* FoundBefore = nullptr;
	AMainCell* FoundAfter = nullptr;
	bool bChosenHorizontal = true;

	if (!bIsHalfX && bIsHalfY) {
		bChosenHorizontal = true;
		FindCellsOnAxis(true, FoundBefore, FoundAfter);
	}
	else if (bIsHalfX && !bIsHalfY) {
		bChosenHorizontal = false;
		FindCellsOnAxis(false, FoundBefore, FoundAfter);
	}
	else {
		AMainCell* LeftRightA = nullptr;
		AMainCell* LeftRightB = nullptr;
		AMainCell* UpDownA = nullptr;
		AMainCell* UpDownB = nullptr;

		const bool bHasLeftRight = FindCellsOnAxis(true, LeftRightA, LeftRightB);
		const bool bHasUpDown = FindCellsOnAxis(false, UpDownA, UpDownB);

		if (bHasLeftRight && AreCellsFreeToLink(LeftRightA, LeftRightB)) {
			bChosenHorizontal = true;
			FoundBefore = LeftRightA;
			FoundAfter = LeftRightB;
		}
		else if (bHasUpDown && AreCellsFreeToLink(UpDownA, UpDownB)) {
			bChosenHorizontal = false;
			FoundBefore = UpDownA;
			FoundAfter = UpDownB;
		}
		else if (bHasLeftRight) {
			bChosenHorizontal = true;
			FoundBefore = LeftRightA;
			FoundAfter = LeftRightB;
		}
		else if (bHasUpDown) {
			bChosenHorizontal = false;
			FoundBefore = UpDownA;
			FoundAfter = UpDownB;
		}
	}

	PathAxis = bChosenHorizontal ? EGridDirection::East : EGridDirection::North;
	CellA = FoundBefore;
	CellB = FoundAfter;

	if (!IsLinkedToTwoCells()) {
		RebuildSegments();
		return;
	}

	TArray<AMainCell*> IntervalCells;
	const int32 MinCoord = bChosenHorizontal ? CellA->CellCoordinates.Y : CellA->CellCoordinates.X;
	const int32 MaxCoord = bChosenHorizontal ? CellB->CellCoordinates.Y : CellB->CellCoordinates.X;

	for (TActorIterator<AMainCell> It(World); It; ++It) {
		AMainCell* Candidate = *It;
		if (!IsValid(Candidate) || Candidate->IsActorBeingDestroyed()) {
			continue;
		}

		const bool bSameLine = bChosenHorizontal ? (Candidate->CellCoordinates.X == RoundedX) : (Candidate->CellCoordinates.Y == RoundedY);
		if (!bSameLine) {
			continue;
		}

		const int32 CandCoord = bChosenHorizontal ? Candidate->CellCoordinates.Y : Candidate->CellCoordinates.X;
		if (CandCoord >= MinCoord && CandCoord <= MaxCoord) {
			IntervalCells.Add(Candidate);
		}
	}

	IntervalCells.Sort([bChosenHorizontal](const AMainCell& A, const AMainCell& B) {
		return bChosenHorizontal ? (A.CellCoordinates.Y < B.CellCoordinates.Y) : (A.CellCoordinates.X < B.CellCoordinates.X);
		});

	if (IntervalCells.Num() > 2) {
		CellA = IntervalCells[0];
		CellB = IntervalCells[1];

		for (int32 i = 1; i < IntervalCells.Num() - 1; ++i) {
			AMainCell* SubA = IntervalCells[i];
			AMainCell* SubB = IntervalCells[i + 1];

			EGridDirection DirSub;
			if (!GridManager->GetDirectionBetweenCells(SubA->CellCoordinates, SubB->CellCoordinates, DirSub)) {
				continue;
			}

			AMainPath* ExistingLink = SubA->GetPathInDirection(DirSub);
			if (!IsValid(ExistingLink) || ExistingLink == this) {
				FVector MidPos = (GridManager->GridToWorldLocation(SubA->CellCoordinates) + GridManager->GridToWorldLocation(SubB->CellCoordinates)) * 0.5f;
				FRotator SubRot = GridManager->DirectionToWorldRotation(DirSub);

				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

				AMainPath* SplitPath = World->SpawnActor<AMainPath>(GetClass(), MidPos, SubRot, SpawnParams);
				if (IsValid(SplitPath)) {
					SplitPath->SegmentMesh = SegmentMesh;
					SplitPath->GridManager = GridManager;
					SplitPath->YawOffsetAxisX = YawOffsetAxisX;
					SplitPath->YawOffsetAxisY = YawOffsetAxisY;
					SplitPath->bFlipFacing = bFlipFacing;
					SplitPath->CellA = SubA;
					SplitPath->CellB = SubB;

					SubA->SetPathInDirection(DirSub, SplitPath);
					SubB->SetPathInDirection(AGridManager::GetOppositeDirection(DirSub), SplitPath);
					SplitPath->RebuildSegments();
				}
			}
		}
	}

	EGridDirection DirAToB;
	if (GridManager->GetDirectionBetweenCells(CellA->CellCoordinates, CellB->CellCoordinates, DirAToB)) {
		CellA->SetPathInDirection(DirAToB, this);
		CellB->SetPathInDirection(AGridManager::GetOppositeDirection(DirAToB), this);
	}

	RebuildSegments();
}

#if WITH_EDITOR
void AMainPath::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (bFinished) {
		SnapToNearestCellInEditor();
	}
}

void AMainPath::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld()) {
		RebuildSegments();
	}
}

void AMainPath::Destroyed() {
	if (IsValid(CellA)) {
		CellA->RemovePath(this);
	}
	if (IsValid(CellB)) {
		CellB->RemovePath(this);
	}

	Super::Destroyed();
}

void AMainPath::SnapToNearestCellInEditor() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(World, AGridManager::StaticClass()));
	}

	if (!IsValid(GridManager) || GridManager->EspaceCells <= 0.0f) {
		return;
	}

	const float HalfStep = GridManager->EspaceCells * 0.5f;
	FVector LocalLoc = GridManager->GetActorTransform().InverseTransformPosition(GetActorLocation());

	const int32 HalfX = FMath::RoundToInt(LocalLoc.X / HalfStep);
	const int32 HalfY = FMath::RoundToInt(LocalLoc.Y / HalfStep);

	const bool bIsHalfX = (FMath::Abs(HalfX) % 2 == 1);
	const bool bIsHalfY = (FMath::Abs(HalfY) % 2 == 1);

	if (bIsHalfX && bIsHalfY) {
		return;
	}

	if (!bIsHalfX && !bIsHalfY) {
		const FIntVector2 CellGrid(HalfX / 2, HalfY / 2);
		for (TActorIterator<AMainCell> CellIt(World); CellIt; ++CellIt) {
			AMainCell* Cell = *CellIt;
			if (IsValid(Cell) && !Cell->IsActorBeingDestroyed() && Cell->CellCoordinates == CellGrid) {
				return;
			}
		}
	}

	FVector SnappedLocal(HalfX * HalfStep, HalfY * HalfStep, 0.0f);
	EGridDirection InitialDir = bIsHalfX ? EGridDirection::North : EGridDirection::East;

	SetActorLocationAndRotation(
		GridManager->GetActorTransform().TransformPosition(SnappedLocal),
		ComputeVisualRotation(InitialDir)
	);
}
#endif