#include "GridManager.h"
#include "MainCellComponent.h"
#include "MainPathComponent.h"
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
	if (!bIsSyncingFromDataAsset) {
		PreviousGridData = GridData;
	}
	RefreshDebugCoords();
#endif
}

void AGridManager::BeginPlay() {
	Super::BeginPlay();

	ClearCellHighlights();

#if WITH_EDITOR
	ClearDebugCoords();
#endif

	if (!ensure(IsValid(GridData))) {
		return;
	}

	CheckLevelMatchesGridData();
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

	RuntimePaths.Empty();
	for (TActorIterator<AMainPath> PathIterator(World); PathIterator; ++PathIterator) {
		AMainPath* PathActor = *PathIterator;
		if (!IsValid(PathActor)) {
			continue;
		}

		PathActor->GridManager = this;
		if (PathActor->GetAttachParentActor() != this) {
			PathActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		}

		FVector2D PathKey = GetPathCoordsKey(PathActor->GridCellPositionA, PathActor->GridCellPositionB);
		RuntimePaths.Add(PathKey, PathActor);
	}

	RuntimeCells.Empty();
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
}

void AGridManager::CollectLevelMismatches(TArray<FString>& OutMismatches) const {
	OutMismatches.Reset();

	UWorld* World = GetWorld();
	if (!World || !IsValid(GridData)) {
		OutMismatches.Add(TEXT("Aucun GridData assigné ou monde invalide."));
		return;
	}

	// 1. Ce que contient réellement le niveau
	TSet<FVector2D> LevelPathKeys;
	for (TActorIterator<AMainPath> PathIterator(World); PathIterator; ++PathIterator) {
		AMainPath* PathActor = *PathIterator;
		if (IsValid(PathActor) && !PathActor->IsActorBeingDestroyed()) {
			LevelPathKeys.Add(GetPathCoordsKey(PathActor->GridCellPositionA, PathActor->GridCellPositionB));
		}
	}

	TSet<FIntVector2> LevelCellCoordinates;
	for (TActorIterator<AMainCell> CellIterator(World); CellIterator; ++CellIterator) {
		AMainCell* CellActor = *CellIterator;
		if (IsValid(CellActor) && !CellActor->IsActorBeingDestroyed()) {
			LevelCellCoordinates.Add(CellActor->CellCoordinates);
		}
	}

	TSet<FIntVector2> LevelPlayerCells;
	TSet<FIntVector2> LevelAllyCells;
	TSet<FIntVector2> LevelEnemyCells;
	for (TActorIterator<AMasterPawn> PawnIterator(World); PawnIterator; ++PawnIterator) {
		AMasterPawn* PawnActor = *PawnIterator;
		if (!IsValid(PawnActor) || PawnActor->IsActorBeingDestroyed()) {
			continue;
		}

		if (PawnActor->PawnTeam == EPawnTeam::Player) {
			LevelPlayerCells.Add(PawnActor->CurrentGridPosition);
		}
		else if (PawnActor->PawnTeam == EPawnTeam::Ally) {
			LevelAllyCells.Add(PawnActor->CurrentGridPosition);
		}
		else {
			LevelEnemyCells.Add(PawnActor->CurrentGridPosition);
		}
	}

	// 2. Chemins et cases attendus par le DataAsset
	TSet<FIntVector2> ExpectedCells;
	for (const TPair<FVector2D, FChemainStruct>& PathPair : GridData->listChemainData) {
		ExpectedCells.Add(PathPair.Value.GridCellPositionA);
		ExpectedCells.Add(PathPair.Value.GridCellPositionB);

		if (!LevelPathKeys.Contains(PathPair.Key)) {
			OutMismatches.Add(FString::Printf(TEXT("Chemin manquant dans le niveau : %s"), *PathPair.Key.ToString()));
		}
	}

	for (const FIntVector2& ExpectedCell : ExpectedCells) {
		if (!LevelCellCoordinates.Contains(ExpectedCell)) {
			OutMismatches.Add(FString::Printf(TEXT("Case manquante dans le niveau : (%d, %d)"), ExpectedCell.X, ExpectedCell.Y));
		}
	}

	// 3. Acteurs présents dans le niveau mais absents du DataAsset
	for (const FVector2D& LevelPathKey : LevelPathKeys) {
		if (!GridData->listChemainData.Contains(LevelPathKey)) {
			OutMismatches.Add(FString::Printf(TEXT("Chemin en trop dans le niveau : %s"), *LevelPathKey.ToString()));
		}
	}

	for (const FIntVector2& LevelCell : LevelCellCoordinates) {
		if (!ExpectedCells.Contains(LevelCell)) {
			OutMismatches.Add(FString::Printf(TEXT("Case en trop dans le niveau : (%d, %d)"), LevelCell.X, LevelCell.Y));
		}
	}

	// 4. Pions : départ du joueur, alliés et ennemis
	if (IsValid(GridData->PlayerClass) && !LevelPlayerCells.Contains(GridData->PlayerStart)) {
		OutMismatches.Add(FString::Printf(TEXT("Joueur absent de sa case de départ : (%d, %d)"), GridData->PlayerStart.X, GridData->PlayerStart.Y));
	}

	for (const TPair<FIntVector2, FPawnSpawnData>& AllyPair : GridData->listAlliersStart) {
		if (!LevelAllyCells.Contains(AllyPair.Key)) {
			OutMismatches.Add(FString::Printf(TEXT("Allié manquant dans le niveau : (%d, %d)"), AllyPair.Key.X, AllyPair.Key.Y));
		}
	}

	for (const TPair<FIntVector2, FPawnSpawnData>& EnemyPair : GridData->listEnemiesStart) {
		if (!LevelEnemyCells.Contains(EnemyPair.Key)) {
			OutMismatches.Add(FString::Printf(TEXT("Ennemi manquant dans le niveau : (%d, %d)"), EnemyPair.Key.X, EnemyPair.Key.Y));
		}
	}

	for (const FIntVector2& LevelAllyCell : LevelAllyCells) {
		if (!GridData->listAlliersStart.Contains(LevelAllyCell)) {
			OutMismatches.Add(FString::Printf(TEXT("Allié en trop dans le niveau : (%d, %d)"), LevelAllyCell.X, LevelAllyCell.Y));
		}
	}

	for (const FIntVector2& LevelEnemyCell : LevelEnemyCells) {
		if (!GridData->listEnemiesStart.Contains(LevelEnemyCell)) {
			OutMismatches.Add(FString::Printf(TEXT("Ennemi en trop dans le niveau : (%d, %d)"), LevelEnemyCell.X, LevelEnemyCell.Y));
		}
	}
}

void AGridManager::CheckLevelMatchesGridData() {
	TArray<FString> Mismatches;
	CollectLevelMismatches(Mismatches);

	if (Mismatches.Num() == 0) {
		UE_LOG(LogHitmanGo, Log, TEXT("La grille du niveau correspond au GridData."));
		return;
	}

	UE_LOG(LogHitmanGo, Warning, TEXT("La grille du niveau ne correspond plus au GridData (%d différence(s)). Reconstruis la grille dans l'éditeur."), Mismatches.Num());
	for (const FString& Mismatch : Mismatches) {
		UE_LOG(LogHitmanGo, Warning, TEXT("  - %s"), *Mismatch);
	}

	if (GEngine) {
		GEngine->AddOnScreenDebugMessage(
			-1,
			10.0f,
			FColor::Red,
			FString::Printf(TEXT("Grille désynchronisée avec le GridData (%d différence(s)), voir le log."), Mismatches.Num())
		);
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

	for (TActorIterator<AMasterPawn> It(World); It; ++It) {
		AMasterPawn* PawnItem = *It;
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

	if (PropertyName == GET_MEMBER_NAME_CHECKED(AGridManager, GridData)) {
		UGridDataAsset* OldData = PreviousGridData;
		UGridDataAsset* NewData = GridData;
		PreviousGridData = NewData;

		if (!IsValid(NewData)) {
			// Garde active pendant tout le nettoyage : aucun Destroyed() / PostEditMove ne doit resynchroniser l'asset
			TGuardValue<bool> SyncGuard(bIsSyncingFromDataAsset, true);
			ClearGrid();
			ClearDebugCoords();
			ClearEditorLevelActors();
		}
		else {
			bool bLevelHasActors = false;
			if (UWorld* World = GetWorld()) {
				for (TActorIterator<AMasterPawn> It(World); It; ++It) {
					if (IsValid(*It) && !It->IsActorBeingDestroyed()) { bLevelHasActors = true; break; }
				}
				if (!bLevelHasActors) {
					for (TActorIterator<AMainPath> It(World); It; ++It) {
						if (IsValid(*It) && !It->IsActorBeingDestroyed()) { bLevelHasActors = true; break; }
					}
				}
				if (!bLevelHasActors) {
					for (TActorIterator<AMainCell> It(World); It; ++It) {
						if (IsValid(*It) && !It->IsActorBeingDestroyed()) { bLevelHasActors = true; break; }
					}
				}
			}

			UE_LOG(LogHitmanGo, Log, TEXT("GridData assigné : OldData=%s, NewData vide=%d, acteurs présents=%d"),
				*GetNameSafe(OldData), NewData->IsEmpty() ? 1 : 0, bLevelHasActors ? 1 : 0);

			// Sauvegarde la scène uniquement si aucun DataAsset n'était assigné avant, que le nouveau est vide ET que la scène contient déjà des acteurs
			if (!IsValid(OldData) && NewData->IsEmpty() && bLevelHasActors) {
				SyncDataAssetFromLevel();
				RefreshDebugCoords();
			}
			else {
				ApplyGridDataToLevel();
			}
		}

		// Super::PostEditChangeProperty déclenche RerunConstructionScripts (détache / rattache les enfants).
		// On l'exécute sous garde pour qu'aucun événement éditeur d'un enfant ne réécrase le DataAsset.
		{
			TGuardValue<bool> SyncGuard(bIsSyncingFromDataAsset, true);
			Super::PostEditChangeProperty(PropertyChangedEvent);
		}
		return;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AGridManager, bLookCoords) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(AGridManager, EspaceCells)) {
		RefreshDebugCoords();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

AMasterPawn* AGridManager::SpawnEditorLevelPawn(TSubclassOf<AMasterPawn> PawnClass, FIntVector2 CellCoords, EGridDirection Direction, EPawnTeam Team) {
	UWorld* World = GetWorld();
	if (!PawnClass || !World) {
		return nullptr;
	}

	FTransform SpawnTransform(DirectionToWorldRotation(Direction), GridToWorldLocation(CellCoords));
	AMasterPawn* SpawnedPawn = World->SpawnActorDeferred<AMasterPawn>(
		PawnClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (IsValid(SpawnedPawn)) {
		SpawnedPawn->GridManager = this;
		SpawnedPawn->PawnTeam = Team;
		SpawnedPawn->CurrentGridPosition = CellCoords;
		SpawnedPawn->CurrentDirection = Direction;
		SpawnedPawn->FinishSpawning(SpawnTransform);
		SpawnedPawn->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);
		if (USceneComponent* PawnRoot = SpawnedPawn->GetRootComponent()) {
			PawnRoot->SetRelativeLocationAndRotation(
				GridToLocalLocation(CellCoords),
				DirectionToLocalRotation(Direction)
			);
		}
	}

	return SpawnedPawn;
}

AMainPath* AGridManager::SpawnEditorPathActor(const FChemainStruct& PathData) {
	UWorld* World = GetWorld();
	if (!World) {
		return nullptr;
	}

	TSubclassOf<AMainPath> PathClass = PathData.SpecialPathClass ? PathData.SpecialPathClass : TSubclassOf<AMainPath>(AMainPath::StaticClass());

	FVector2D MidCoords((PathData.GridCellPositionA.X + PathData.GridCellPositionB.X) * 0.5f, (PathData.GridCellPositionA.Y + PathData.GridCellPositionB.Y) * 0.5f);
	FVector LocalPos(MidCoords.X * EspaceCells, MidCoords.Y * EspaceCells, 0.0f);
	FRotator LocalRot = (PathData.GridCellPositionA.Y == PathData.GridCellPositionB.Y) ? FRotator(0.0f, 90.0f, 0.0f) : FRotator::ZeroRotator;

	FTransform SpawnTransform(
		GetActorTransform().TransformRotation(LocalRot.Quaternion()).Rotator(),
		GetActorTransform().TransformPosition(LocalPos)
	);

	AMainPath* SpawnedPath = World->SpawnActorDeferred<AMainPath>(
		PathClass,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (IsValid(SpawnedPath)) {
		SpawnedPath->GridManager = this;
		SpawnedPath->PathCoordinates = MidCoords;
		SpawnedPath->GridCellPositionA = PathData.GridCellPositionA;
		SpawnedPath->GridCellPositionB = PathData.GridCellPositionB;
		SpawnedPath->FinishSpawning(SpawnTransform);
		SpawnedPath->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);
		if (USceneComponent* PathRoot = SpawnedPath->GetRootComponent()) {
			PathRoot->SetRelativeLocationAndRotation(LocalPos, LocalRot);
		}
	}

	return SpawnedPath;
}

AMainCell* AGridManager::SpawnEditorCellActor(TSubclassOf<AMainCell> CellClass, FIntVector2 CellCoords, FIntVector2 TargetPos, bool bIsAutoBaseCell) {
	UWorld* World = GetWorld();
	if (!World) {
		return nullptr;
	}

	TSubclassOf<AMainCell> ClassToSpawn = CellClass;
	if (!ClassToSpawn && IsValid(GridData)) {
		ClassToSpawn = GridData->DefaultCellClass;
	}
	if (!ClassToSpawn) {
		ClassToSpawn = AMainCell::StaticClass();
	}

	FTransform SpawnTransform(GetActorRotation(), GridToWorldLocation(CellCoords));
	AMainCell* SpawnedCell = World->SpawnActorDeferred<AMainCell>(
		ClassToSpawn,
		SpawnTransform,
		this,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn
	);

	if (IsValid(SpawnedCell)) {
		FSpecialCellConfig Config;
		Config.CellClass = ClassToSpawn;
		Config.TargetPosition = TargetPos;

		SpawnedCell->bIsAutoGeneratedBaseCell = bIsAutoBaseCell;
		SpawnedCell->InitializeCell(this, CellCoords, Config);
		SpawnedCell->FinishSpawning(SpawnTransform);
		SpawnedCell->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);
		if (USceneComponent* CellRoot = SpawnedCell->GetRootComponent()) {
			CellRoot->SetRelativeLocationAndRotation(GridToLocalLocation(CellCoords), FRotator::ZeroRotator);
		}
	}

	return SpawnedCell;
}

void AGridManager::ClearEditorLevelActors() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	TGuardValue<bool> SyncGuard(bIsSyncingFromDataAsset, true);

	TArray<AActor*> ActorsToDestroy;
	for (TActorIterator<AMasterPawn> It(World); It; ++It) {
		if (IsValid(*It) && !It->IsActorBeingDestroyed()) {
			ActorsToDestroy.Add(*It);
		}
	}
	for (TActorIterator<AMainPath> It(World); It; ++It) {
		if (IsValid(*It) && !It->IsActorBeingDestroyed()) {
			ActorsToDestroy.Add(*It);
		}
	}
	for (TActorIterator<AMainCell> It(World); It; ++It) {
		if (IsValid(*It) && !It->IsActorBeingDestroyed()) {
			ActorsToDestroy.Add(*It);
		}
	}

	for (AActor* ActorItem : ActorsToDestroy) {
		ActorItem->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		World->DestroyActor(ActorItem);
	}
}

void AGridManager::ApplyGridDataToLevel() {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	TGuardValue<bool> SyncGuard(bIsSyncingFromDataAsset, true);

	ClearEditorLevelActors();

	if (IsValid(GridData)) {
		TSet<FIntVector2> ConnectedCells;

		// 1. Chemins
		for (const TPair<FVector2D, FChemainStruct>& PathPair : GridData->listChemainData) {
			SpawnEditorPathActor(PathPair.Value);
			ConnectedCells.Add(PathPair.Value.GridCellPositionA);
			ConnectedCells.Add(PathPair.Value.GridCellPositionB);
		}

		// 2. Cases spéciales (uniquement si reliées à un chemin)
		TSet<FIntVector2> SpecialCellCoords;
		for (const TPair<FIntVector2, FSpecialCellConfig>& CellPair : GridData->listSpecialCells) {
			if (ConnectedCells.Contains(CellPair.Key)) {
				SpawnEditorCellActor(CellPair.Value.CellClass, CellPair.Key, CellPair.Value.TargetPosition, false);
				SpecialCellCoords.Add(CellPair.Key);
			}
		}

		// 3. Cases de base automatiques aux extrémités des chemins (là où il n'y a pas de case spéciale)
		for (const FIntVector2& CellCoords : ConnectedCells) {
			if (!SpecialCellCoords.Contains(CellCoords)) {
				SpawnEditorCellActor(GridData->DefaultCellClass, CellCoords, FIntVector2(0, 0), true);
			}
		}

		// 4. Pions
		TArray<FIntVector2> OccupiedCells;
		bool bHasHugo = false;
		AMasterPawn* EditorPlayer = nullptr;

		if (GridData->PlayerClass) {
			EditorPlayer = SpawnEditorLevelPawn(GridData->PlayerClass, GridData->PlayerStart, GridData->PlayerStartDirection, EPawnTeam::Player);
			OccupiedCells.AddUnique(GridData->PlayerStart);
		}

		for (const TPair<FIntVector2, FPawnSpawnData>& EnemyPair : GridData->listEnemiesStart) {
			if (!EnemyPair.Value.EnemyPawnClass) {
				continue;
			}
			if (EnemyPair.Value.EnemyPawnClass->IsChildOf(AHugoPawn::StaticClass())) {
				bHasHugo = true;
			}
			SpawnEditorLevelPawn(EnemyPair.Value.EnemyPawnClass, EnemyPair.Key, EnemyPair.Value.StartDirection, EPawnTeam::Enemy);
			OccupiedCells.AddUnique(EnemyPair.Key);
		}

		for (const TPair<FIntVector2, FPawnSpawnData>& AllyPair : GridData->listAlliersStart) {
			if (!AllyPair.Value.EnemyPawnClass) {
				continue;
			}
			if (AllyPair.Value.EnemyPawnClass->IsChildOf(AHugoPawn::StaticClass())) {
				bHasHugo = true;
			}
			SpawnEditorLevelPawn(AllyPair.Value.EnemyPawnClass, AllyPair.Key, AllyPair.Value.StartDirection, EPawnTeam::Ally);
			OccupiedCells.AddUnique(AllyPair.Key);
		}

		if (IsValid(EditorPlayer)) {
			EditorPlayer->OnDuoModeChanged(bHasHugo);
		}

		for (const FIntVector2& CellCoords : OccupiedCells) {
			RefreshEditorCellSlots(CellCoords);
		}
	}

	RefreshDebugCoords();
}

void AGridManager::CleanupDisconnectedCells(AMainPath* IgnoredPath, AMainCell* IgnoredCell) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld()) {
		return;
	}

	TSet<FIntVector2> ConnectedCells;
	for (TActorIterator<AMainPath> It(World); It; ++It) {
		AMainPath* PathActor = *It;
		if (IsValid(PathActor) && PathActor != IgnoredPath && !PathActor->IsActorBeingDestroyed()) {
			ConnectedCells.Add(PathActor->GridCellPositionA);
			ConnectedCells.Add(PathActor->GridCellPositionB);
		}
	}

	// Détruit toute case (normale ou spéciale) qui n'est reliée à aucun chemin
	TArray<AMainCell*> OrphansToDestroy;
	for (TActorIterator<AMainCell> It(World); It; ++It) {
		AMainCell* CellActor = *It;
		if (IsValid(CellActor) && CellActor != IgnoredCell && !CellActor->bIsBeingPlaced && !CellActor->IsActorBeingDestroyed()) {
			if (!ConnectedCells.Contains(CellActor->CellCoordinates)) {
				OrphansToDestroy.Add(CellActor);
			}
		}
	}

	bool bPrevSync = bIsSyncingFromDataAsset;
	bIsSyncingFromDataAsset = true;
	for (AMainCell* Orphan : OrphansToDestroy) {
		World->DestroyActor(Orphan);
	}
	bIsSyncingFromDataAsset = bPrevSync;
}

void AGridManager::RefreshAutoBaseCells(const TSet<FIntVector2>& ConnectedCells, const TSet<FIntVector2>& SpecialCells) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld() || !IsValid(GridData)) {
		return;
	}

	bool bPrevSync = bIsSyncingFromDataAsset;
	bIsSyncingFromDataAsset = true;

	TSet<FIntVector2> ExistingAutoCells;
	TArray<AMainCell*> AutoCellsToRemove;

	for (TActorIterator<AMainCell> It(World); It; ++It) {
		AMainCell* CellActor = *It;
		if (!IsValid(CellActor) || CellActor->IsActorBeingDestroyed() || !CellActor->bIsAutoGeneratedBaseCell) {
			continue;
		}

		// Si cette case est désormais recouverte par une case spéciale ou n'est plus reliée, on la retire
		if (SpecialCells.Contains(CellActor->CellCoordinates) || !ConnectedCells.Contains(CellActor->CellCoordinates)) {
			AutoCellsToRemove.Add(CellActor);
		}
		else {
			ExistingAutoCells.Add(CellActor->CellCoordinates);
		}
	}

	for (AMainCell* CellToRemove : AutoCellsToRemove) {
		World->DestroyActor(CellToRemove);
	}

	// Crée les cases de base manquantes aux extrémités des chemins
	for (const FIntVector2& CellCoords : ConnectedCells) {
		if (!SpecialCells.Contains(CellCoords) && !ExistingAutoCells.Contains(CellCoords)) {
			SpawnEditorCellActor(GridData->DefaultCellClass, CellCoords, FIntVector2(0, 0), true);
		}
	}

	bIsSyncingFromDataAsset = bPrevSync;
}

void AGridManager::SyncDataAssetFromLevel(AMasterPawn* IgnoredPawn, AMainPath* IgnoredPath, AMainCell* IgnoredCell) {
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld() || !IsValid(GridData) || bIsSyncingFromDataAsset) {
		return;
	}

	CleanupDisconnectedCells(IgnoredPath, IgnoredCell);

	GridData->Modify();
	GridData->PlayerClass = nullptr;
	GridData->listEnemiesStart.Empty();
	GridData->listAlliersStart.Empty();
	GridData->listChemainData.Empty();
	GridData->listSpecialCells.Empty();

	// 1. Chemins présents dans la scène
	TSet<FIntVector2> ConnectedCells;
	for (TActorIterator<AMainPath> It(World); It; ++It) {
		AMainPath* PathActor = *It;
		if (!IsValid(PathActor) || PathActor == IgnoredPath || PathActor->IsActorBeingDestroyed()) {
			continue;
		}

		FChemainStruct PathStruct;
		PathStruct.GridCellPositionA = PathActor->GridCellPositionA;
		PathStruct.GridCellPositionB = PathActor->GridCellPositionB;
		PathStruct.SpecialPathClass = (PathActor->GetClass() == AMainPath::StaticClass()) ? nullptr : PathActor->GetClass();

		FVector2D PathKey = GetPathCoordsKey(PathActor->GridCellPositionA, PathActor->GridCellPositionB);
		GridData->listChemainData.Add(PathKey, PathStruct);

		ConnectedCells.Add(PathActor->GridCellPositionA);
		ConnectedCells.Add(PathActor->GridCellPositionB);
	}

	// 2. Cases spéciales posées par l'utilisateur et reliées à un chemin
	TSet<FIntVector2> SpecialCells;
	for (TActorIterator<AMainCell> It(World); It; ++It) {
		AMainCell* CellActor = *It;
		if (!IsValid(CellActor) || (CellActor == IgnoredCell && CellActor->IsActorBeingDestroyed()) || CellActor->IsActorBeingDestroyed() || CellActor->bIsAutoGeneratedBaseCell) {
			continue;
		}

		if (!ConnectedCells.Contains(CellActor->CellCoordinates)) {
			continue;
		}

		FSpecialCellConfig CellConfig;
		CellConfig.CellClass = CellActor->GetClass();
		CellConfig.TargetPosition = CellActor->TargetPosition;
		GridData->listSpecialCells.Add(CellActor->CellCoordinates, CellConfig);
		SpecialCells.Add(CellActor->CellCoordinates);
	}

	// Met à jour les cases de base automatiques aux extrémités des chemins
	RefreshAutoBaseCells(ConnectedCells, SpecialCells);

	// 3. Pions présents dans la scène
	bool bHasHugo = false;
	AMasterPawn* EditorPlayer = nullptr;

	for (TActorIterator<AMasterPawn> It(World); It; ++It) {
		AMasterPawn* PawnItem = *It;
		if (!IsValid(PawnItem) || PawnItem == IgnoredPawn || PawnItem->IsActorBeingDestroyed()) {
			continue;
		}

		if (PawnItem->IsA<AHugoPawn>()) {
			bHasHugo = true;
		}

		if (PawnItem->PawnTeam == EPawnTeam::Player) {
			EditorPlayer = PawnItem;
			GridData->PlayerClass = PawnItem->GetClass();
			GridData->PlayerStart = PawnItem->CurrentGridPosition;
			GridData->PlayerStartDirection = PawnItem->CurrentDirection;
			continue;
		}

		FPawnSpawnData SpawnData;
		SpawnData.EnemyPawnClass = PawnItem->GetClass();
		SpawnData.StartDirection = PawnItem->CurrentDirection;

		if (PawnItem->PawnTeam == EPawnTeam::Ally) {
			GridData->listAlliersStart.Add(PawnItem->CurrentGridPosition, SpawnData);
		}
		else {
			GridData->listEnemiesStart.Add(PawnItem->CurrentGridPosition, SpawnData);
		}
	}

	if (IsValid(EditorPlayer)) {
		EditorPlayer->OnDuoModeChanged(bHasHugo);
	}

	GridData->MarkPackageDirty();
	RerunConstructionScripts();
}

void AGridManager::EnsureUniquePlayerTeam(AMasterPawn* CandidatePawn) {
	UWorld* World = GetWorld();
	if (!World || !IsValid(CandidatePawn) || CandidatePawn->PawnTeam != EPawnTeam::Player) {
		return;
	}

	TArray<AMasterPawn*> OldPlayers;
	for (TActorIterator<AMasterPawn> It(World); It; ++It) {
		AMasterPawn* OtherPawn = *It;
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
	for (TActorIterator<AMasterPawn> It(World); It; ++It) {
		AMasterPawn* PawnItem = *It;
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
		for (TActorIterator<AMasterPawn> It(GetWorld()); It; ++It) {
			AMasterPawn* PawnItem = *It;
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
		const AMasterPawn* OtherPawn = PawnsOnCell.IsValidIndex(1 - PawnIndex) ? PawnsOnCell[1 - PawnIndex] : nullptr;
		float NeighborRadius = IsValid(OtherPawn) ? FMath::Max(1.0f, OtherPawn->PawnRadius) : TargetRadius;
		float RequiredHalfDistance = (TargetRadius + NeighborRadius + PawnSlotPadding) * 0.5f;
		float PairOffset = FMath::Min(RequiredHalfDistance, MaxCellRadius);
		float Sign = (PawnIndex == 0) ? -1.0f : 1.0f;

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
	float NeededCircleRadius = (ChordFactor > KINDA_SMALL_NUMBER)
		? ((AverageRadius + PawnSlotPadding * 0.5f) / ChordFactor)
		: MaxCellRadius;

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

	if (!bLookCoords || !IsValid(GridData)) {
		return;
	}

	for (int32 CoordX = 0; CoordX < GridData->MapSize.X; CoordX++) {
		for (int32 CoordY = 0; CoordY < GridData->MapSize.Y; CoordY++) {
			FVector WorldPos = GridToWorldLocation(FIntVector2(CoordX, CoordY)) + FVector(0.0f, 0.0f, 10.0f);
			DrawDebugString(
				World,
				WorldPos,
				FString::Printf(TEXT("(%d, %d)"), CoordX, CoordY),
				nullptr,
				FColor::White,
				-1.0f,
				true,
				1.2f
			);
		}
	}
}
#endif

FVector2D AGridManager::GetPathCoordsKey(FIntVector2 GridCellPositionA, FIntVector2 GridCellPositionB) const {
	if (IsValid(GridData)) {
		return GridData->GetPathCoordsKey(GridCellPositionA, GridCellPositionB);
	}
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
	FVector2D PathKey = GetPathCoordsKey(CellA, CellB);
	if (RuntimePaths.Contains(PathKey)) {
		return RuntimePaths[PathKey];
	}
	return nullptr;
}

bool AGridManager::CanMoveBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, AActor* MovingActor) const {
	if (!IsValid(GridData) || StartCell == TargetCell) {
		return false;
	}

	FVector2D PathKey = GetPathCoordsKey(StartCell, TargetCell);
	const FChemainStruct* FoundPath = GridData->listChemainData.Find(PathKey);

	if (!FoundPath) {
		return false;
	}

	bool bMatchesEndpoints =
		(FoundPath->GridCellPositionA == StartCell && FoundPath->GridCellPositionB == TargetCell) ||
		(FoundPath->GridCellPositionB == StartCell && FoundPath->GridCellPositionA == TargetCell);

	if (!bMatchesEndpoints) {
		return false;
	}

	if (RuntimePaths.Contains(PathKey) && IsValid(RuntimePaths[PathKey])) {
		return RuntimePaths[PathKey]->IsPraticable(MovingActor, StartCell);
	}

	return true;
}

TArray<FIntVector2> AGridManager::GetConnectedCells(FIntVector2 PositionCheck, AActor* MovingActor) const {
	TArray<FIntVector2> OutConnectedCells;

	if (!ensure(IsValid(GridData))) {
		return OutConnectedCells;
	}

	for (EGridDirection Direction : {EGridDirection::North, EGridDirection::East, EGridDirection::South, EGridDirection::West}) {
		FIntVector2 AdjacentCell;
		if (CanMoveInDirection(PositionCheck, Direction, MovingActor, AdjacentCell)) {
			OutConnectedCells.Add(AdjacentCell);
		}
	}
	return OutConnectedCells;
}

bool AGridManager::GetDirectionBetweenCells(FIntVector2 StartCell, FIntVector2 TargetCell, EGridDirection& OutDirection) const {
	int32 DeltaX = TargetCell.X - StartCell.X;
	int32 DeltaY = TargetCell.Y - StartCell.Y;

	if (DeltaX == 0 && DeltaY == 0) {
		return false;
	}

	if (FMath::Abs(DeltaX) >= FMath::Abs(DeltaY)) {
		OutDirection = (DeltaX > 0) ? EGridDirection::North : EGridDirection::South;
	}
	else {
		OutDirection = (DeltaY > 0) ? EGridDirection::East : EGridDirection::West;
	}
	return true;
}

bool AGridManager::CanMoveInDirection(FIntVector2 StartCell, EGridDirection Direction, AActor* MovingActor, FIntVector2& OutTargetCell) const {
	FIntVector2 CandidateCell = StartCell + DirectionToOffset(Direction);

	if (CanMoveBetweenCells(StartCell, CandidateCell, MovingActor)) {
		OutTargetCell = CandidateCell;
		return true;
	}
	return false;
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
	FRotator LocalRot = DirectionToLocalRotation(Direction);
	return GetActorTransform().TransformRotation(LocalRot.Quaternion()).Rotator();
}

EGridDirection AGridManager::WorldRotationToDirection(FRotator WorldRotation) const {
	FRotator LocalRot = GetActorTransform().InverseTransformRotation(WorldRotation.Quaternion()).Rotator();
	float NormalizedYaw = FRotator::NormalizeAxis(LocalRot.Yaw);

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

	for (const FIntVector2& CellPos : CellsToHighlight) {
		FVector LocalPos = GridToLocalLocation(CellPos);
		LocalPos.Z += 2.0f;
		HighlightInstancedMesh->AddInstance(FTransform(LocalPos));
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

void AGridManager::TriggerPath(FVector2D PathCoords, AMasterPawn* TargetPawn) {
	if (!ensure(IsValid(TargetPawn))) {
		return;
	}

	if (RuntimePaths.Contains(PathCoords)) {
		AMainPath* PathActor = RuntimePaths[PathCoords];
		if (IsValid(PathActor)) {
			PathActor->ExecutePathLogic(TargetPawn, PathCoords);
		}
	}
}