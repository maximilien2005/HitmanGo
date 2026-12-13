#include "GridManager.h"
#include "Cells/MainCellComponent.h"
#include "Path/MainPathComponent.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Pawns/EnemyPawn.h"
#include "Pawns/HugoPawn.h"
#include "GM_PlagueTaleGo.h"
#include "HitmanGo.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"

AGridManager::AGridManager() {
	PrimaryActorTick.bCanEverTick = false;

	HighlightInstancedMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("HighlightInstancedMesh"));
	HighlightInstancedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGridManager::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);

	if (!ensure(IsValid(HighlightInstancedMesh))) {
		return;
	}

#if WITH_EDITOR
	RefreshDebugCoords();
#endif
}

void AGridManager::BeginPlay() {
	Super::BeginPlay();

	ClearCellHighlights();

#if WITH_EDITOR
	ClearDebugCoords();
#endif

	RegisterLevelGridActors();
	RegisterLevelPawnsAtBeginPlay();
}

EGridDirection AGridManager::GetOppositeDirection(EGridDirection Direction) {
	EGridDirection OutDirection;
	switch (Direction) {
	case EGridDirection::North:
		OutDirection = EGridDirection::South;
		break;
	case EGridDirection::South:
		OutDirection = EGridDirection::North;
		break;
	case EGridDirection::East:
		OutDirection = EGridDirection::West;
		break;
	case EGridDirection::West:
		OutDirection = EGridDirection::East;
		break;
	default:
		OutDirection = Direction;
		break;
	}
	return OutDirection;
}


void AGridManager::RegisterLevelGridActors() {
	UWorld* World = GetWorld();
	if (!World) {
		return;
	}

	RuntimeCells.Empty();
	RuntimePaths.Empty();

	for (TActorIterator<AMainCell> CellIterator(World); CellIterator; ++CellIterator) {
		AMainCell* CellActor = *CellIterator;
		if (!IsValid(CellActor) || CellActor->IsActorBeingDestroyed()) {
			continue;
		}

		FIntVector2 SnappedCoords = CellActor->CellCoordinates;
		if (WorldToGridLocation(CellActor->GetActorLocation(), SnappedCoords, EspaceCells * 100.0f)) {
			SnappedCoords = CellActor->CellCoordinates;
		}
		CellActor->InitializeCell(this, CellActor->CellCoordinates);
		if (CellActor->GetAttachParentActor() != this) {
			CellActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}
		RuntimeCells.Add(CellActor->CellCoordinates, CellActor);
	}

	TArray<AMainPath*> InitialPaths;
	for (TActorIterator<AMainPath> PathIterator(World); PathIterator; ++PathIterator) {
		AMainPath* PathActor = *PathIterator;
		if (IsValid(PathActor) && !PathActor->IsActorBeingDestroyed()) {
			InitialPaths.Add(PathActor);
		}
	}

	for (AMainPath* PathActor : InitialPaths) {
		if (IsValid(PathActor) && !PathActor->IsActorBeingDestroyed()) {
			PathActor->GridManager = this;
			PathActor->ResolvePathConnections();
		}
	}

	TArray<AMainPath*> DanglingPaths;
	for (TActorIterator<AMainPath> PathIterator(World); PathIterator; ++PathIterator) {
		AMainPath* PathActor = *PathIterator;
		if (!IsValid(PathActor) || PathActor->IsActorBeingDestroyed()) {
			continue;
		}

		if (!PathActor->IsLinkedToTwoCells()) {
			DanglingPaths.Add(PathActor);
			continue;
		}

		if (PathActor->GetAttachParentActor() != this) {
			PathActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}
		RuntimePaths.Add(PathActor);
	}

	for (AMainPath* DanglingPath : DanglingPaths) {
		UE_LOG(LogHitmanGo, Warning, TEXT("Chemin %s détruit : il ne relie pas deux cellules."), *GetNameSafe(DanglingPath));
		DanglingPath->Destroy();
	}

	TArray<AMainCell*> OrphanCells;
	for (const TPair<FIntVector2, AMainCell*>& CellPair : RuntimeCells) {
		AMainCell* CellActor = CellPair.Value;
		CellActor->RemoveInvalidLinks();
		if (!CellActor->HasAnyPath()) {
			OrphanCells.Add(CellActor);
		}
	}

	for (AMainCell* OrphanCell : OrphanCells) {
		UE_LOG(LogHitmanGo, Warning, TEXT("Cellule (%d, %d) détruite : aucun chemin n'y arrive."), OrphanCell->CellCoordinates.X, OrphanCell->CellCoordinates.Y);
		RuntimeCells.Remove(OrphanCell->CellCoordinates);
		OrphanCell->Destroy();
	}
}

void AGridManager::RegisterLevelPawnsAtBeginPlay() {
	ActivePlayerPawn = nullptr;
	ActiveHugoPawn = nullptr;
	ActiveEnemies.Empty();
	ActiveAlliers.Empty();

	UWorld* World = GetWorld();
	if (!World) {
		return;
	}

	TArray<AMasterPawn*> LevelPawns;
	TArray<FIntVector2> OccupiedCells;

	for (TActorIterator<AMasterPawn> Iterator(World); Iterator; ++Iterator) {
		AMasterPawn* PawnItem = *Iterator;
		if (!IsValid(PawnItem)) {
			continue;
		}

		FIntVector2 SnappedCell;
		if (WorldToGridLocation(PawnItem->GetActorLocation(), SnappedCell, EspaceCells * 100.0f)) {
			PawnItem->CurrentGridPosition = SnappedCell;
		}

		LevelPawns.Add(PawnItem);
		OccupiedCells.AddUnique(PawnItem->CurrentGridPosition);

		if (PawnItem->PawnTeam == EPawnTeam::Player && !IsValid(ActivePlayerPawn)) {
			ActivePlayerPawn = PawnItem;
		}
		else if (AHugoPawn* HugoCast = Cast<AHugoPawn>(PawnItem)) {
			ActiveHugoPawn = HugoCast;
		}
		else if (PawnItem->PawnTeam == EPawnTeam::Ally) {
			ActiveAlliers.Add(PawnItem);
		}
		else {
			ActiveEnemies.Add(PawnItem);
		}
	}

	for (AMasterPawn* PawnItem : LevelPawns) {
		if (PawnItem->GetAttachParentActor() != this) {
			PawnItem->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}
		PawnItem->InitializePawnOnGrid(PawnItem->CurrentGridPosition, PawnItem->CurrentDirection, this);
	}

	if (IsValid(ActivePlayerPawn)) {
		if (AGM_PlagueTaleGo* GameMode = World->GetAuthGameMode<AGM_PlagueTaleGo>()) {
			GameMode->PossessPlayerPawn(ActivePlayerPawn);
		}
		ActivePlayerPawn->OnDuoModeChanged(IsValid(ActiveHugoPawn));
	}

	for (const FIntVector2& CellCoords : OccupiedCells) {
		RefreshCellPawnOffsets(CellCoords, true);
	}
}

#if WITH_EDITOR
void AGridManager::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	const FName PropName = PropertyChangedEvent.GetPropertyName();

	if (PropName == GET_MEMBER_NAME_CHECKED(AGridManager, NorthAxis)
		|| PropName == GET_MEMBER_NAME_CHECKED(AGridManager, EastAxis)) {

		const bool bNorthOnX = (NorthAxis == EGridAxis::PlusX || NorthAxis == EGridAxis::MinusX);
		const bool bEastOnX = (EastAxis == EGridAxis::PlusX || EastAxis == EGridAxis::MinusX);

		if (bNorthOnX == bEastOnX) {
			// Même axe : on force l'Est sur l'axe perpendiculaire
			EastAxis = bNorthOnX ? EGridAxis::PlusY : EGridAxis::PlusX;
		}
		RefreshAllGridPositionsInEditor();
	}
	else if (PropName == GET_MEMBER_NAME_CHECKED(AGridManager, EspaceCells)) {
		RefreshAllGridPositionsInEditor();
	}
}

void AGridManager::RefreshAllGridPositionsInEditor() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	TSet<FIntVector2> OccupiedCells;
	for (TActorIterator<AMainCell> CellIt(World); CellIt; ++CellIt) {
		AMainCell* CellActor = *CellIt;
		if (IsValid(CellActor) && !CellActor->IsActorBeingDestroyed()) {
			CellActor->SetActorLocation(GridToWorldLocation(CellActor->CellCoordinates));
		}
	}

	for (TActorIterator<AMasterPawn> PawnIt(World); PawnIt; ++PawnIt) {
		AMasterPawn* PawnActor = *PawnIt;
		if (IsValid(PawnActor) && !PawnActor->IsActorBeingDestroyed()) {
			PawnActor->SetActorLocationAndRotation(
				GridToWorldLocation(PawnActor->CurrentGridPosition),
				DirectionToWorldRotation(PawnActor->CurrentDirection)
			);
			OccupiedCells.Add(PawnActor->CurrentGridPosition);
		}
	}

	for (const FIntVector2& CellCoords : OccupiedCells) {
		RefreshEditorCellSlots(CellCoords);
	}

	for (TActorIterator<AMainPath> PathIt(World); PathIt; ++PathIt) {
		AMainPath* PathActor = *PathIt;
		if (IsValid(PathActor) && !PathActor->IsActorBeingDestroyed()) {
			if (PathActor->IsLinkedToTwoCells()) {
				PathActor->RebuildSegments();
			}
			else {
				FVector LocalPos = GetActorTransform().InverseTransformPosition(PathActor->GetActorLocation());
				float HalfStep = EspaceCells * 0.5f;
				if (HalfStep > 0.0f) {
					LocalPos.X = FMath::RoundToFloat(LocalPos.X / HalfStep) * HalfStep;
					LocalPos.Y = FMath::RoundToFloat(LocalPos.Y / HalfStep) * HalfStep;
					LocalPos.Z = 0.0f;
					PathActor->SetActorLocation(GetActorTransform().TransformPosition(LocalPos));
				}
			}
		}
	}

	RefreshDebugCoords();
}

void AGridManager::EnsureUniquePlayerTeam(AMasterPawn* CandidatePawn) {
	UWorld* World = GetWorld();
	if (!World || !IsValid(CandidatePawn) || CandidatePawn->PawnTeam != EPawnTeam::Player) {
		return;
	}

	TArray<AMasterPawn*> OldPlayers;
	for (TActorIterator<AMasterPawn> Iterator(World); Iterator; ++Iterator) {
		AMasterPawn* OtherPawn = *Iterator;
		if (IsValid(OtherPawn) && OtherPawn != CandidatePawn && !OtherPawn->IsActorBeingDestroyed() && OtherPawn->PawnTeam == EPawnTeam::Player) {
			OldPlayers.Add(OtherPawn);
		}
	}

	for (AMasterPawn* OldPlayer : OldPlayers) {
		World->DestroyActor(OldPlayer);
	}
}

void AGridManager::RefreshEditorCellSlots(FIntVector2 CellCoords) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	TArray<AMasterPawn*> PawnsOnCell;
	for (TActorIterator<AMasterPawn> Iterator(World); Iterator; ++Iterator) {
		AMasterPawn* PawnItem = *Iterator;
		if (IsValid(PawnItem) && !PawnItem->IsActorBeingDestroyed() && PawnItem->CurrentGridPosition == CellCoords) {
			PawnsOnCell.Add(PawnItem);
		}
	}

	int32 TotalPawns = PawnsOnCell.Num();
	FVector BaseWorldLocation = GridToWorldLocation(CellCoords);

	for (int32 Index = 0; Index < TotalPawns; Index++) {
		AMasterPawn* PawnItem = PawnsOnCell[Index];
		FVector LocalOffset = ComputePawnSlotOffset(PawnItem, Index, TotalPawns, PawnsOnCell);
		FVector WorldOffset = GetActorTransform().TransformVector(LocalOffset);
		PawnItem->SetActorLocation(BaseWorldLocation + WorldOffset);
	}
}
#endif

TArray<AMasterPawn*> AGridManager::GetPawnsOnCell(FIntVector2 CellCoords) const {
	TArray<AMasterPawn*> Result;

#if WITH_EDITOR
	if (GetWorld() && !GetWorld()->IsGameWorld()) {
		for (TActorIterator<AMasterPawn> Iterator(GetWorld()); Iterator; ++Iterator) {
			AMasterPawn* PawnItem = *Iterator;
			if (IsValid(PawnItem) && !PawnItem->IsActorBeingDestroyed() && PawnItem->CurrentGridPosition == CellCoords) {
				Result.Add(PawnItem);
			}
		}
		return Result;
	}
#endif

	if (IsValid(ActivePlayerPawn) && ActivePlayerPawn->CurrentGridPosition == CellCoords) {
		Result.Add(ActivePlayerPawn);
	}

	if (IsValid(ActiveHugoPawn) && ActiveHugoPawn->CurrentGridPosition == CellCoords) {
		Result.AddUnique(ActiveHugoPawn);
	}

	for (AMasterPawn* EnemyPawn : ActiveEnemies) {
		if (IsValid(EnemyPawn) && EnemyPawn->CurrentGridPosition == CellCoords) {
			Result.AddUnique(EnemyPawn);
		}
	}

	for (AMasterPawn* AllierPawn : ActiveAlliers) {
		if (IsValid(AllierPawn) && AllierPawn->CurrentGridPosition == CellCoords) {
			Result.AddUnique(AllierPawn);
		}
	}

	return Result;
}

FVector AGridManager::ComputePawnSlotOffset(const AMasterPawn* TargetPawn, int32 PawnIndex, int32 TotalPawns, const TArray<AMasterPawn*>& PawnsOnCell) const {
	if (!IsValid(TargetPawn) || TotalPawns <= 1) {
		return FVector::ZeroVector;
	}

	float MaxCellRadius = FMath::Max(0.0f, EspaceCells * 0.35f);
	float TargetRadius = FMath::Max(1.0f, TargetPawn->PawnRadius);

	if (TotalPawns == 2) {
		const AMasterPawn* OtherPawn = nullptr;
		if (PawnsOnCell.IsValidIndex(1 - PawnIndex)) {
			OtherPawn = PawnsOnCell[1 - PawnIndex];
		}
		float NeighborRadius = TargetRadius;
		if (IsValid(OtherPawn)) {
			NeighborRadius = FMath::Max(1.0f, OtherPawn->PawnRadius);
		}
		float RequiredHalfDistance = (TargetRadius + NeighborRadius + PawnSlotPadding) * 0.5f;
		float PairOffset = FMath::Min(RequiredHalfDistance, MaxCellRadius);
		float Sign = 1.0f;
		if (PawnIndex == 0) {
			Sign = -1.0f;
		}

		return FVector(0.0f, Sign * PairOffset, 0.0f);
	}

	float AverageRadius = 0.0f;
	int32 ValidCount = 0;
	for (const AMasterPawn* PawnItem : PawnsOnCell) {
		if (IsValid(PawnItem)) {
			AverageRadius += FMath::Max(1.0f, PawnItem->PawnRadius);
			ValidCount++;
		}
	}
	if (ValidCount > 0) {
		AverageRadius /= static_cast<float>(ValidCount);
	}

	float ChordFactor = FMath::Sin(PI / static_cast<float>(TotalPawns));
	float NeededCircleRadius = MaxCellRadius;
	if (ChordFactor > KINDA_SMALL_NUMBER) {
		NeededCircleRadius = (AverageRadius + PawnSlotPadding * 0.5f) / ChordFactor;
	}

	float CircleRadius = FMath::Clamp(NeededCircleRadius, TargetRadius * 0.5f, MaxCellRadius);
	float Angle = (2.0f * PI * static_cast<float>(PawnIndex)) / static_cast<float>(TotalPawns);

	return FVector(
		FMath::Cos(Angle) * CircleRadius,
		FMath::Sin(Angle) * CircleRadius,
		0.0f
	);
}

void AGridManager::RefreshCellPawnOffsets(FIntVector2 CellCoords, bool bSnapImmediately) {
	TArray<AMasterPawn*> PawnsOnCell = GetPawnsOnCell(CellCoords);
	int32 TotalPawns = PawnsOnCell.Num();

	for (int32 Index = 0; Index < TotalPawns; Index++) {
		AMasterPawn* PawnItem = PawnsOnCell[Index];
		if (!ensure(IsValid(PawnItem))) {
			continue;
		}

		FVector SlotOffset = ComputePawnSlotOffset(PawnItem, Index, TotalPawns, PawnsOnCell);
		PawnItem->ApplyCellSlotOffset(SlotOffset, bSnapImmediately);
	}
}

#if WITH_EDITOR
void AGridManager::ClearDebugCoords() {
	if (UWorld* World = GetWorld()) {
		FlushDebugStrings(World);
	}
}

void AGridManager::RefreshDebugCoords() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	FlushDebugStrings(World);

	if (!bLookCoords) {
		return;
	}

	for (TActorIterator<AMainCell> Iterator(World); Iterator; ++Iterator) {
		AMainCell* CellActor = *Iterator;
		if (!IsValid(CellActor) || CellActor->IsActorBeingDestroyed()) {
			continue;
		}

		const FIntVector2 CellCoordinates = CellActor->CellCoordinates;
		FVector WorldPosition = GridToWorldLocation(CellCoordinates) + FVector(0.0f, 0.0f, 10.0f);
		DrawDebugString(
			World,
			WorldPosition,
			FString::Printf(TEXT("(%d, %d)"), CellCoordinates.X, CellCoordinates.Y),
			nullptr,
			FColor::White,
			-1.0f,
			true,
			1.2f
		);
	}
}
#endif

FVector AGridManager::GridToWorldLocation(FIntVector2 CellCoords) const {
	return GetActorTransform().TransformPosition(GridToLocalLocation(CellCoords));
}

FVector AGridManager::GridToLocalLocation(FIntVector2 CellCoords) const {
	return FVector(CellCoords.X * EspaceCells, CellCoords.Y * EspaceCells, 0.0f);
}

bool AGridManager::WorldToGridLocation(FVector WorldLocation, FIntVector2& OutCellCoords, float MaxDistanceTolerance) const {
	if (EspaceCells <= 0.0f) {
		return false;
	}

	FVector LocalLocation = GetActorTransform().InverseTransformPosition(WorldLocation);
	int32 ClosestX = FMath::RoundToInt(LocalLocation.X / EspaceCells);
	int32 ClosestY = FMath::RoundToInt(LocalLocation.Y / EspaceCells);

	FVector CellCenterLocal = GridToLocalLocation(FIntVector2(ClosestX, ClosestY));
	float Distance2D = FVector::Dist2D(LocalLocation, CellCenterLocal);

	if (Distance2D <= MaxDistanceTolerance) {
		OutCellCoords = FIntVector2(ClosestX, ClosestY);
		return true;
	}

	return false;
}

AMainCell* AGridManager::GetCellAt(FIntVector2 CellCoordinates) const {
	AMainCell* const* FoundCell = RuntimeCells.Find(CellCoordinates);
	if (FoundCell && IsValid(*FoundCell)) {
		return *FoundCell;
	}
	return nullptr;
}

AMainCell* AGridManager::GetCellFromWorldLocation(FVector WorldLocation) const {
	FIntVector2 CellCoordinates;
	if (!WorldToGridLocation(WorldLocation, CellCoordinates, EspaceCells * 0.75f)) {
		return nullptr;
	}
	return GetCellAt(CellCoordinates);
}

AMainPath* AGridManager::GetSpecialPathBetween(FIntVector2 CellA, FIntVector2 CellB) const {
	AMainCell* FirstCell = GetCellAt(CellA);
	AMainCell* SecondCell = GetCellAt(CellB);

	EGridDirection Direction;
	if (!IsValid(FirstCell) || !IsValid(SecondCell) || !GetDirectionBetweenCells(CellA, CellB, Direction)) {
		return nullptr;
	}

	AMainPath* PathActor = FirstCell->GetPathInDirection(Direction);
	if (IsValid(PathActor) && PathActor->GetOtherCell(FirstCell) == SecondCell) {
		return PathActor;
	}
	return nullptr;
}

bool AGridManager::CanMoveBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, AActor* MovingActor) const {
	if (StartCell == TargetCell) {
		return false;
	}

	EGridDirection Direction;
	if (!GetDirectionBetweenCells(StartCell, TargetCell, Direction)) {
		return false;
	}

	FIntVector2 FoundCell;
	return CanMoveInDirection(StartCell, Direction, MovingActor, FoundCell) && FoundCell == TargetCell;
}

TArray<FIntVector2> AGridManager::GetConnectedCells(FIntVector2 PositionCheck, AActor* MovingActor) const {
	TArray<FIntVector2> OutConnectedCells;

	for (EGridDirection Direction : {EGridDirection::North, EGridDirection::East, EGridDirection::South, EGridDirection::West}) {
		FIntVector2 ReachableCell;
		if (CanMoveInDirection(PositionCheck, Direction, MovingActor, ReachableCell)) {
			OutConnectedCells.Add(ReachableCell);
		}
	}
	return OutConnectedCells;
}

FIntVector2 AGridManager::AxisToOffset(EGridAxis Axis) {
	switch (Axis) {
	case EGridAxis::PlusX:  return FIntVector2(1, 0);
	case EGridAxis::MinusX: return FIntVector2(-1, 0);
	case EGridAxis::PlusY:  return FIntVector2(0, 1);
	case EGridAxis::MinusY: return FIntVector2(0, -1);
	}
	return FIntVector2(0, 0);
}
bool AGridManager::CanMoveInDirection(FIntVector2 StartCell, EGridDirection Direction, AActor* MovingActor, FIntVector2& OutTargetCell) const {
	// Implementation for checking if an actor can move in a specific direction from a given cell
	return false;
}
FIntVector2 AGridManager::DirectionToOffset(EGridDirection Direction) const {
	const FIntVector2 N = AxisToOffset(NorthAxis);
	const FIntVector2 E = AxisToOffset(EastAxis);

	switch (Direction) {
	case EGridDirection::North: return N;
	case EGridDirection::East:  return E;
	case EGridDirection::South: return FIntVector2(-N.X, -N.Y);
	case EGridDirection::West:  return FIntVector2(-E.X, -E.Y);
	}
	return FIntVector2(0, 0);
}

FRotator AGridManager::DirectionToLocalRotation(EGridDirection Direction) const {
	const FIntVector2 O = DirectionToOffset(Direction);
	return FVector(static_cast<double>(O.X), static_cast<double>(O.Y), 0.0).Rotation();
}

FRotator AGridManager::DirectionToWorldRotation(EGridDirection Direction) const {
	const FIntVector2 O = DirectionToOffset(Direction);
	const FVector LocalDir(static_cast<double>(O.X), static_cast<double>(O.Y), 0.0);
	return GetActorTransform().TransformVectorNoScale(LocalDir).Rotation();
}

EGridDirection AGridManager::WorldRotationToDirection(FRotator WorldRotation) const {
	const FVector LocalFwd = GetActorTransform().InverseTransformVectorNoScale(WorldRotation.Vector());

	EGridDirection Best = EGridDirection::North;
	double BestDot = -TNumericLimits<double>::Max();

	for (EGridDirection Dir : { EGridDirection::North, EGridDirection::East, EGridDirection::South, EGridDirection::West }) {
		const FIntVector2 O = DirectionToOffset(Dir);
		const double Dot = LocalFwd.X * O.X + LocalFwd.Y * O.Y;
		if (Dot > BestDot) {
			BestDot = Dot;
			Best = Dir;
		}
	}
	return Best;
}

bool AGridManager::GetDirectionBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, EGridDirection& OutDirection) const {
	const int32 DX = TargetCell.X - StartCell.X;
	const int32 DY = TargetCell.Y - StartCell.Y;

	// Cellules identiques ou non alignées : pas de direction
	if ((DX == 0 && DY == 0) || (DX != 0 && DY != 0)) {
		return false;
	}

	const FIntVector2 Step(FMath::Sign(DX), FMath::Sign(DY));

	for (EGridDirection Dir : { EGridDirection::North, EGridDirection::East, EGridDirection::South, EGridDirection::West }) {
		if (DirectionToOffset(Dir) == Step) {
			OutDirection = Dir;
			return true;
		}
	}
	return false;
}

void AGridManager::ShowCellHighlights(const TArray<FIntVector2>& CellsToHighlight) {
	if (!ensure(IsValid(HighlightInstancedMesh))) {
		return;
	}

	ClearCellHighlights();

	for (const FIntVector2& CellPosition : CellsToHighlight) {
		FVector LocalPosition = GridToLocalLocation(CellPosition);
		LocalPosition.Z += 2.0f;
		HighlightInstancedMesh->AddInstance(FTransform(LocalPosition));
	}
}

void AGridManager::ClearCellHighlights() {
	if (IsValid(HighlightInstancedMesh)) {
		HighlightInstancedMesh->ClearInstances();
	}
}

void AGridManager::TriggerCell(FIntVector2 CellCoords, AMasterPawn* TargetPawn) {
	if (!ensure(IsValid(TargetPawn))) {
		return;
	}

	if (RuntimeCells.Contains(CellCoords)) {
		AMainCell* CellActor = RuntimeCells[CellCoords];
		if (IsValid(CellActor) && CellActor->CanBeActivatedBy(TargetPawn)) {
			CellActor->ExecuteCellLogic(TargetPawn);
		}
	}
}

void AGridManager::TriggerPathBetween(FIntVector2 StartCell, FIntVector2 TargetCell, AMasterPawn* TargetPawn) {
	if (!ensure(IsValid(TargetPawn))) {
		return;
	}

	AMainPath* PathActor = GetSpecialPathBetween(StartCell, TargetCell);
	if (IsValid(PathActor)) {
		const FVector2D MiddleCoordinates((StartCell.X + TargetCell.X) * 0.5f, (StartCell.Y + TargetCell.Y) * 0.5f);
		PathActor->ExecutePathLogic(TargetPawn, MiddleCoordinates);
	}
}