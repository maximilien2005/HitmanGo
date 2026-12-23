#include "GridManager.h"
#include "MainCellComponent.h"
#include "MainPathComponent.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Pawns/EnemyPawn.h"
#include "Pawns/HugoPawn.h"
#include "GM_PlagueTaleGo.h"
#include "HitmanGo.h"
#include "LeverComponent.h"
#include "Engine/Engine.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"


AGridManager::AGridManager() {
	PrimaryActorTick.bCanEverTick = false;

	Board = CreateDefaultSubobject<USceneComponent>(TEXT("Board"));
	SetRootComponent(Board);

	Cells = CreateDefaultSubobject<USceneComponent>(TEXT("Cells"));
	Cells->SetupAttachment(Board);

	Paths = CreateDefaultSubobject<USceneComponent>(TEXT("Paths"));
	Paths->SetupAttachment(Board);

	HighlightInstancedMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("HighlightInstancedMesh"));
	HighlightInstancedMesh->SetupAttachment(Cells);
	HighlightInstancedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGridManager::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);

	if (!ensure(IsValid(HighlightInstancedMesh))) {
		return;
	}

#if WITH_EDITOR
	RefreshDebugCoords();
	EnsurePathVisuals();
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

// La grille est construite dans l'éditeur et sauvegardée dans le niveau :
// en jeu on ne construit rien, on enregistre seulement les acteurs déjà présents.
void AGridManager::RegisterLevelGridActors() {
	UWorld* World = GetWorld();
	if (!World) {
		return;
	}

	RuntimeCells.Empty();
	RuntimePaths.Empty();

	for (TActorIterator<AMainCell> CellIterator(World); CellIterator; ++CellIterator) {
		AMainCell* CellActor = *CellIterator;
		if (!IsValid(CellActor)) {
			continue;
		}

		CellActor->GridManager = this;
		if (CellActor->GetAttachParentActor() != this) {
			CellActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}
		RuntimeCells.Add(CellActor->CellCoordinates, CellActor);
	}

	// Un chemin doit avoir une case à chacune de ses deux extrémités, sinon il est détruit
	TSet<FIntVector2> ConnectedCellCoordinates;
	TArray<AMainPath*> DanglingPaths;

	for (TActorIterator<AMainPath> PathIterator(World); PathIterator; ++PathIterator) {
		AMainPath* PathActor = *PathIterator;
		if (!IsValid(PathActor)) {
			continue;
		}

		FPathSegment PathSegment;
		PathSegment.GridCellPositionA = PathActor->GridCellPositionA;
		PathSegment.GridCellPositionB = PathActor->GridCellPositionB;

		const bool bHasBothCells = RuntimeCells.Contains(PathSegment.GridCellPositionA) && RuntimeCells.Contains(PathSegment.GridCellPositionB);
		if (!PathSegment.IsValidSegment() || !bHasBothCells) {
			DanglingPaths.Add(PathActor);
			continue;
		}

		PathActor->GridManager = this;
		if (PathActor->GetAttachParentActor() != this) {
			PathActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}

		// Les tuiles sont transitoires : on les régénère (sans déplacer l'acteur)
		PathActor->RebuildSegments();
		RuntimePaths.Add(PathActor);

		ConnectedCellCoordinates.Add(PathSegment.GridCellPositionA);
		ConnectedCellCoordinates.Add(PathSegment.GridCellPositionB);
	}

	for (AMainPath* DanglingPath : DanglingPaths) {
		UE_LOG(LogHitmanGo, Warning, TEXT("Chemin %s détruit : il ne relie pas deux cases."), *GetNameSafe(DanglingPath));
		DanglingPath->Destroy();
	}

	// Une case qui n'est reliée à aucun chemin est détruite
	TArray<AMainCell*> OrphanCells;
	for (const TPair<FIntVector2, AMainCell*>& CellPair : RuntimeCells) {
		if (!ConnectedCellCoordinates.Contains(CellPair.Key)) {
			OrphanCells.Add(CellPair.Value);
		}
	}

	for (AMainCell* OrphanCell : OrphanCells) {
		UE_LOG(LogHitmanGo, Warning, TEXT("Case (%d, %d) détruite : aucun chemin n'y arrive."), OrphanCell->CellCoordinates.X, OrphanCell->CellCoordinates.Y);
		RuntimeCells.Remove(OrphanCell->CellCoordinates);
		OrphanCell->Destroy();
	}

	// Table de liens (case -> direction -> chemin / case d'arrivée) + forme des cases
	RefreshCellShapes();


	TArray<AMasterPawn*> Pawns;
	for (const TPair<FIntVector2, AMainCell*>& CellPair : RuntimeCells) {
		if (!ConnectedCellCoordinates.Contains(CellPair.Key)) {
			OrphanCells.Add(CellPair.Value);
		}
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
		if (WorldToGridLocation(PawnItem->GetActorLocation(), SnappedCell, EspaceCells * 0.75f)) {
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
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	if (PropertyName == GET_MEMBER_NAME_CHECKED(AGridManager, bLookCoords) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGridManager, EspaceCells)) {
		RefreshDebugCoords();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

AMainPath* AGridManager::SpawnEditorPathActor(const FPathSegment& PathData) {
	UWorld* World = GetWorld();
	if (!World) {
		return nullptr;
	}

	TSubclassOf<AMainPath> PathClass = AMainPath::StaticClass();
	if (PathData.SpecialPathClass) {
		PathClass = PathData.SpecialPathClass;
	}

	const FVector2D MiddleCoordinates((PathData.GridCellPositionA.X + PathData.GridCellPositionB.X) * 0.5f, (PathData.GridCellPositionA.Y + PathData.GridCellPositionB.Y) * 0.5f);
	const FVector LocalPosition(MiddleCoordinates.X * EspaceCells, MiddleCoordinates.Y * EspaceCells, 0.0f);

	// Acteur au milieu du chemin, rotation de la grille : les tuiles portent l'orientation (voir AMainPath::RebuildSegments)
	FTransform SpawnTransform(GetActorQuat(), GetActorTransform().TransformPosition(LocalPosition));

	AMainPath* SpawnedPath = World->SpawnActorDeferred<AMainPath>(
		PathClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (IsValid(SpawnedPath)) {
		SpawnedPath->GridManager = this;
		SpawnedPath->PathCoordinates = MiddleCoordinates;
		SpawnedPath->GridCellPositionA = PathData.GridCellPositionA;
		SpawnedPath->GridCellPositionB = PathData.GridCellPositionB;
		SpawnedPath->FinishSpawning(SpawnTransform);
		SpawnedPath->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);
		SpawnedPath->ApplyEndpoints(PathData.GridCellPositionA, PathData.GridCellPositionB);
	}

	return SpawnedPath;
}

bool AGridManager::ResolvePathsToCells(AMainPath* IgnoredPath, AMainCell* IgnoredCell) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return false;
	}

	TSet<FIntVector2> CellCoordinatesSet;
	for (TActorIterator<AMainCell> Iterator(World); Iterator; ++Iterator) {
		AMainCell* CellActor = *Iterator;
		if (IsValid(CellActor) && CellActor != IgnoredCell && !CellActor->IsActorBeingDestroyed()) {
			CellCoordinatesSet.Add(CellActor->CellCoordinates);
		}
	}

	TArray<AMainPath*> PathActors;
	for (TActorIterator<AMainPath> Iterator(World); Iterator; ++Iterator) {
		AMainPath* PathActor = *Iterator;
		if (IsValid(PathActor) && PathActor != IgnoredPath && !PathActor->IsActorBeingDestroyed() && !PathActor->IsEditorPreview()) {
			PathActors.Add(PathActor);
		}
	}

	const int32 MaximumSearchDistance = 256;

	TArray<TArray<FPathSegment>> PiecesPerPath;
	TArray<bool> IsUnchangedPerPath;

	for (AMainPath* PathActor : PathActors) {
		TArray<FPathSegment> Pieces;
		bool bUnchanged = false;

		TSubclassOf<AMainPath> PathClass = nullptr;
		if (PathActor->GetClass() != AMainPath::StaticClass()) {
			PathClass = PathActor->GetClass();
		}

		FPathSegment CurrentSegment;
		CurrentSegment.GridCellPositionA = PathActor->GridCellPositionA;
		CurrentSegment.GridCellPositionB = PathActor->GridCellPositionB;
		CurrentSegment.SpecialPathClass = PathClass;

		if (!CurrentSegment.IsValidSegment()) {
			Pieces.Add(CurrentSegment);
			PiecesPerPath.Add(Pieces);
			IsUnchangedPerPath.Add(true);
			continue;
		}

		const bool bVaryingY = (CurrentSegment.GridCellPositionA.X == CurrentSegment.GridCellPositionB.X);
		int32 FixedValue = 0;
		int32 LowValue = 0;
		int32 HighValue = 0;
		if (bVaryingY) {
			FixedValue = CurrentSegment.GridCellPositionA.X;
			LowValue = FMath::Min(CurrentSegment.GridCellPositionA.Y, CurrentSegment.GridCellPositionB.Y);
			HighValue = FMath::Max(CurrentSegment.GridCellPositionA.Y, CurrentSegment.GridCellPositionB.Y);
		}
		else {
			FixedValue = CurrentSegment.GridCellPositionA.Y;
			LowValue = FMath::Min(CurrentSegment.GridCellPositionA.X, CurrentSegment.GridCellPositionB.X);
			HighValue = FMath::Max(CurrentSegment.GridCellPositionA.X, CurrentSegment.GridCellPositionB.X);
		}

		auto MakeCell = [bVaryingY, FixedValue](int32 Value) {
			if (bVaryingY) {
				return FIntVector2(FixedValue, Value);
			}
			return FIntVector2(Value, FixedValue);
		};

		auto HasCell = [&MakeCell, &CellCoordinatesSet](int32 Value) {
			return CellCoordinatesSet.Contains(MakeCell(Value));
		};

		// Une extrémité sans cellule cherche la cellule la plus proche : d'abord vers l'extérieur, puis vers l'intérieur
		int32 NewLowValue = LowValue;
		bool bLowFound = HasCell(LowValue);
		for (int32 Distance = 1; !bLowFound && Distance <= MaximumSearchDistance; ++Distance) {
			if (HasCell(LowValue - Distance)) {
				NewLowValue = LowValue - Distance;
				bLowFound = true;
			}
		}
		for (int32 Value = LowValue + 1; !bLowFound && Value < HighValue; ++Value) {
			if (HasCell(Value)) {
				NewLowValue = Value;
				bLowFound = true;
			}
		}

		int32 NewHighValue = HighValue;
		bool bHighFound = HasCell(HighValue);
		for (int32 Distance = 1; !bHighFound && Distance <= MaximumSearchDistance; ++Distance) {
			if (HasCell(HighValue + Distance)) {
				NewHighValue = HighValue + Distance;
				bHighFound = true;
			}
		}
		for (int32 Value = HighValue - 1; !bHighFound && Value > LowValue; --Value) {
			if (HasCell(Value)) {
				NewHighValue = Value;
				bHighFound = true;
			}
		}

		// Pas de paire de cellules : le chemin garde sa taille de base (une case) autour de son centre.
		// Il sera détruit au BeginPlay s'il ne relie toujours pas deux cellules.
		if (!bLowFound || !bHighFound || NewHighValue <= NewLowValue) {
			const int32 CenterValue = FMath::FloorToInt((LowValue + HighValue) * 0.5f);

			FPathSegment BasicPiece;
			BasicPiece.GridCellPositionA = MakeCell(CenterValue - 1);
			BasicPiece.GridCellPositionB = MakeCell(CenterValue + 1);
			BasicPiece.SpecialPathClass = PathClass;
			Pieces.Add(BasicPiece);

			PiecesPerPath.Add(Pieces);
			IsUnchangedPerPath.Add(BasicPiece.MakeKey() == CurrentSegment.MakeKey());
			continue;
		}

		// Chaque cellule rencontrée entre les deux extrémités coupe le chemin
		int32 PieceStartValue = NewLowValue;
		for (int32 Value = NewLowValue + 1; Value <= NewHighValue; ++Value) {
			if (HasCell(Value)) {
				FPathSegment Piece;
				Piece.GridCellPositionA = MakeCell(PieceStartValue);
				Piece.GridCellPositionB = MakeCell(Value);
				Piece.SpecialPathClass = PathClass;
				Pieces.Add(Piece);
				PieceStartValue = Value;
			}
		}

		if (Pieces.Num() == 1 && Pieces[0].MakeKey() == CurrentSegment.MakeKey()) {
			bUnchanged = true;
		}

		PiecesPerPath.Add(Pieces);
		IsUnchangedPerPath.Add(bUnchanged);
	}

	// Les chemins inchangés sont prioritaires : un doublon créé par un étirement est refusé
	TArray<FPathSegment> AcceptedSegments;
	for (int32 PathIndex = 0; PathIndex < PathActors.Num(); ++PathIndex) {
		if (IsUnchangedPerPath[PathIndex]) {
			FPathSegment ExistingSegment;
			ExistingSegment.GridCellPositionA = PathActors[PathIndex]->GridCellPositionA;
			ExistingSegment.GridCellPositionB = PathActors[PathIndex]->GridCellPositionB;
			AcceptedSegments.Add(ExistingSegment);
		}
	}

	bool bChangedAny = false;
	TGuardValue<bool> SyncGuard(bIsUpdatingLevel, true);

	for (int32 PathIndex = 0; PathIndex < PathActors.Num(); ++PathIndex) {
		if (IsUnchangedPerPath[PathIndex]) {
			continue;
		}

		AMainPath* ChangedPath = PathActors[PathIndex];
		bool bPathReused = false;

		for (const FPathSegment& Piece : PiecesPerPath[PathIndex]) {
			bool bOverlaps = false;
			for (const FPathSegment& AcceptedSegment : AcceptedSegments) {
				if (Piece.OverlapsWith(AcceptedSegment)) {
					bOverlaps = true;
					break;
				}
			}
			if (bOverlaps) {
				continue;
			}

			AcceptedSegments.Add(Piece);

			if (!bPathReused) {
				ChangedPath->ApplyEndpoints(Piece.GridCellPositionA, Piece.GridCellPositionB);
				bPathReused = true;
			}
			else {
				SpawnEditorPathActor(Piece);
			}
		}

		if (!bPathReused) {
			ChangedPath->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			World->DestroyActor(ChangedPath);
		}
		bChangedAny = true;
	}

	return bChangedAny;
}

// Les tuiles sont transitoires : régénère celles qui manquent (chargement du niveau)
void AGridManager::EnsurePathVisuals() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	for (TActorIterator<AMainPath> Iterator(World); Iterator; ++Iterator) {
		AMainPath* PathActor = *Iterator;
		if (IsValid(PathActor) && !PathActor->IsActorBeingDestroyed() && PathActor->SegmentComponents.Num() == 0) {
			PathActor->GridManager = this;
			PathActor->RebuildSegments();
		}
	}
}

void AGridManager::RefreshGridVisuals() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	for (TActorIterator<AMainPath> Iterator(World); Iterator; ++Iterator) {
		AMainPath* PathActor = *Iterator;
		if (IsValid(PathActor) && !PathActor->IsActorBeingDestroyed()) {
			PathActor->GridManager = this;
			PathActor->ApplyEndpoints(PathActor->GridCellPositionA, PathActor->GridCellPositionB);
		}
	}

	RefreshCellShapes();
}

void AGridManager::RefreshLevelLayout(AMainPath* IgnoredPath, AMainCell* IgnoredCell) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld() || bIsUpdatingLevel) {
		return;
	}

	ResolvePathsToCells(IgnoredPath, IgnoredCell);
	RefreshCellShapes(IgnoredPath);

	for (TActorIterator<AMasterPawn> Iterator(World); Iterator; ++Iterator) {
		AMasterPawn* PawnActor = *Iterator;
		if (IsValid(PawnActor) && !PawnActor->IsActorBeingDestroyed()) {
			PawnActor->SetActorLocation(GridToWorldLocation(PawnActor->CurrentGridPosition));
		}
	}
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

void AGridManager::ClearGrid() {
	HighlightInstancedMesh->ClearInstances();
	RuntimeCells.Empty();
	RuntimePaths.Empty();
	Links.Reset();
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

FVector2D AGridManager::GetPathCoordsKey(FIntVector2 GridCellPositionA, FIntVector2 GridCellPositionB) const {
	return FVector2D(
		(GridCellPositionA.X + GridCellPositionB.X) / 2.0f,
		(GridCellPositionA.Y + GridCellPositionB.Y) / 2.0f
	);
}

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

AMainPath* AGridManager::GetSpecialPathBetween(FIntVector2 CellA, FIntVector2 CellB) const {
	EGridDirection Direction;
	if (!GetDirectionBetweenCells(CellA, CellB, Direction)) {
		return nullptr;
	}

	const FCellLinks* CellLinks = Links.Find(CellA);
	if (!CellLinks) {
		return nullptr;
	}

	const FPathLink& Link = CellLinks->Directions[static_cast<int32>(Direction)];
	if (Link.Path.IsValid() && Link.Target == CellB) {
		return Link.Path.Get();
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

// Deux cases sont reliées si elles sont alignées sur un axe : la direction est celle de cet axe
bool AGridManager::GetDirectionBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, EGridDirection& OutDirection) const {
	const int32 DeltaX = TargetCell.X - StartCell.X;
	const int32 DeltaY = TargetCell.Y - StartCell.Y;

	if ((DeltaX != 0) == (DeltaY != 0)) {
		return false;
	}

	if (DeltaX > 0) {
		OutDirection = EGridDirection::North;
	}
	else if (DeltaX < 0) {
		OutDirection = EGridDirection::South;
	}
	else if (DeltaY > 0) {
		OutDirection = EGridDirection::East;
	}
	else {
		OutDirection = EGridDirection::West;
	}
	return true;
}

// Le voisin dans une direction est la case au bout du chemin qui part de cette case, à distance quelconque
bool AGridManager::CanMoveInDirection(FIntVector2 StartCell, EGridDirection Direction, AActor* MovingActor, FIntVector2& OutTargetCell) const {
	const FCellLinks* CellLinks = Links.Find(StartCell);
	if (!CellLinks) {
		return false;
	}

	const FPathLink& Link = CellLinks->Directions[static_cast<int32>(Direction)];
	AMainPath* PathActor = Link.Path.Get();
	if (!IsValid(PathActor) || !PathActor->IsPraticable(MovingActor, StartCell)) {
		return false;
	}

	OutTargetCell = Link.Target;
	return true;
}

FIntVector2 AGridManager::DirectionToOffset(EGridDirection Direction) {
	switch (Direction) {
	case EGridDirection::North:
		return FIntVector2(1, 0);
	case EGridDirection::East:
		return FIntVector2(0, 1);
	case EGridDirection::South:
		return FIntVector2(-1, 0);
	case EGridDirection::West:
		return FIntVector2(0, -1);
	default:
		return FIntVector2(0, 0);
	}
}

EGridDirection AGridManager::GetOppositeDirection(EGridDirection Direction) {
	switch (Direction) {
	case EGridDirection::North:
		return EGridDirection::South;
	case EGridDirection::East:
		return EGridDirection::West;
	case EGridDirection::South:
		return EGridDirection::North;
	case EGridDirection::West:
		return EGridDirection::East;
	default:
		return EGridDirection::North;
	}
}

FRotator AGridManager::DirectionToLocalRotation(EGridDirection Direction) {
	float LocalYaw = 0.0f;
	switch (Direction) {
	case EGridDirection::North:
		LocalYaw = 180.0f;
		break;
	case EGridDirection::East:
		LocalYaw = -90.0f;
		break;
	case EGridDirection::South:
		LocalYaw = 0.0f;
		break;
	case EGridDirection::West:
		LocalYaw = 90.0f;
		break;
	}
	return FRotator(0.0f, LocalYaw, 0.0f);
}

FRotator AGridManager::DirectionToWorldRotation(EGridDirection Direction) const {
	FRotator LocalRotation = DirectionToLocalRotation(Direction);
	return GetActorTransform().TransformRotation(LocalRotation.Quaternion()).Rotator();
}

EGridDirection AGridManager::WorldRotationToDirection(FRotator WorldRotation) const {
	FRotator LocalRotation = GetActorTransform().InverseTransformRotation(WorldRotation.Quaternion()).Rotator();
	float NormalizedYaw = FRotator::NormalizeAxis(LocalRotation.Yaw);

	if (NormalizedYaw >= -45.0f && NormalizedYaw < 45.0f) {
		return EGridDirection::South;
	}
	if (NormalizedYaw >= 45.0f && NormalizedYaw < 135.0f) {
		return EGridDirection::West;
	}
	if (NormalizedYaw >= -135.0f && NormalizedYaw < -45.0f) {
		return EGridDirection::East;
	}
	return EGridDirection::North;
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
		if (!IsValid(CellActor)) {
			return;
		}

		if (CellActor->CanBeActivatedBy(TargetPawn)) {
			CellActor->ExecuteCellLogic(TargetPawn);
		}

		TArray<ULeverComponent*> Levers;
		CellActor->GetComponents<ULeverComponent>(Levers);
		for (ULeverComponent* Lever : Levers) {
			if (IsValid(Lever) && Lever->CanBeActivatedBy(TargetPawn)) {
				Lever->ActivateLever(TargetPawn);
			}
		}
	}
}

void AGridManager::TriggerPathBetween(FIntVector2 StartCell, FIntVector2 TargetCell, AMasterPawn* TargetPawn) {
	if (!ensure(IsValid(TargetPawn))) {
		return;
	}

	AMainPath* PathActor = GetSpecialPathBetween(StartCell, TargetCell);
	if (IsValid(PathActor)) {
		PathActor->ExecutePathLogic(TargetPawn, PathActor->PathCoordinates);
	}
}

void AGridManager::RebuildLinks(AMainPath* IgnoredPath) {
	Links.Reset();

	UWorld* World = GetWorld();
	if (!World) {
		return;
	}

	auto AddLink = [this](FIntVector2 From, EGridDirection Direction, AMainPath* PathActor, FIntVector2 To) {
		FPathLink& Link = Links.FindOrAdd(From).Directions[static_cast<int32>(Direction)];
		if (Link.Path.IsValid() && Link.Path.Get() != PathActor) {
			UE_LOG(LogHitmanGo, Warning, TEXT("Deux chemins partent de (%d, %d) dans la même direction : %s et %s"),
				From.X, From.Y, *GetNameSafe(Link.Path.Get()), *GetNameSafe(PathActor));
		}
		Link.Path = PathActor;
		Link.Target = To;
	};

	for (TActorIterator<AMainPath> Iterator(World); Iterator; ++Iterator) {
		AMainPath* PathActor = *Iterator;
		if (!IsValid(PathActor) || PathActor == IgnoredPath || PathActor->IsActorBeingDestroyed()) {
			continue;
		}

		EGridDirection Direction;
		if (!GetDirectionBetweenCells(PathActor->GridCellPositionA, PathActor->GridCellPositionB, Direction)) {
			continue;
		}

		AddLink(PathActor->GridCellPositionA, Direction, PathActor, PathActor->GridCellPositionB);
		AddLink(PathActor->GridCellPositionB, GetOppositeDirection(Direction), PathActor, PathActor->GridCellPositionA);
	}
}

uint8 AGridManager::ComputeConnectionMask(FIntVector2 CellCoords) const {
	uint8 Mask = 0;
	if (const FCellLinks* CellLinks = Links.Find(CellCoords)) {
		for (int32 Index = 0; Index < 4; ++Index) {
			if (CellLinks->Directions[Index].Path.IsValid()) {
				Mask |= static_cast<uint8>(1 << Index);
			}
		}
	}
	return Mask;
}

void AGridManager::RefreshCellShapes(AMainPath* IgnoredPath) {
	RebuildLinks(IgnoredPath);

	UWorld* World = GetWorld();
	if (!World) {
		return;
	}

	for (TActorIterator<AMainCell> Iterator(World); Iterator; ++Iterator) {
		AMainCell* CellActor = *Iterator;
		if (IsValid(CellActor) && !CellActor->IsActorBeingDestroyed()) {
			CellActor->ApplyConnectionMask(ComputeConnectionMask(CellActor->CellCoordinates));
			CellActor->SetActorLocation(GridToWorldLocation(CellActor->CellCoordinates));
		}
	}
}
