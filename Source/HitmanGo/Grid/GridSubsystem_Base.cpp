#include "GridSubsystem_Base.h"

#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include "Grid_Base.h"
#include "Cells/OccupiableCell_Base.h"
#include "Pawns/GridEntity_Base.h"
#include "Path/GridPath_Base.h"
#include "GridSaveGame_Base.h"
#include "Pawns/GridAIController_Base.h"

namespace
{
	// Classe sauvegardee, ou classe de base si elle n'existe plus (Blueprint supprime / renomme)
	template <typename ActorType>
	UClass* ResolveSavedClass(const TSoftClassPtr<ActorType>& SoftClass)
	{
		UClass* LoadedClass = SoftClass.LoadSynchronous();
		if (LoadedClass)
		{
			return LoadedClass;
		}
		return ActorType::StaticClass();
	}
}

bool UGridSubsystem_Base::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// No subsystem in editor
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGridSubsystem_Base::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

#if WITH_EDITOR
	// Relie les chemins pas encore relies (poses avant cette version, par exemple)
	AGrid_Base::RefreshAllPaths(&InWorld);
#endif

	RebuildGrid();
}

void UGridSubsystem_Base::RebuildGrid()
{
	GridCells.Empty();

	UWorld* World = GetWorld();
	AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
	GridActor = Grid;
	if (!World || !Grid)
	{
		return;
	}

	Grid->ClearCellHighlights();

	// 1. Cellules
	for (AOccupiableCell_Base* CellActor : TActorRange<AOccupiableCell_Base>(World))
	{
		if (!IsValid(CellActor) || CellActor->IsActorBeingDestroyed())
		{
			continue;
		}
		FGridCell_Base& NewCell = GridCells.FindOrAdd(Grid->WorldToCell(CellActor->GetActorLocation()));
		NewCell.CellActor = CellActor;
	}

	// 2. Entites : rangees dans la cellule ou elles se trouvent
	for (AGridEntity_Base* EntityActor : TActorRange<AGridEntity_Base>(World))
	{
		if (!IsValid(EntityActor) || EntityActor->IsActorBeingDestroyed())
		{
			continue;
		}
		if (FGridCell_Base* Cell = GridCells.Find(Grid->WorldToCell(EntityActor->GetActorLocation())))
		{
			Cell->Occupants.AddUnique(EntityActor);
		}
	}

	// 3. Pions : rangés par camp, avec leur cellule et leur direction de depart
	RegisterPawns();

	// 4. Slots (les pions se placent directement), liens de chemins
	for (const TPair<FIntPoint, FGridCell_Base>& Pair : GridCells)
	{
		RefreshCellSlots(Pair.Key, true);
	}

	BuildPathLinks(*World);

	// 5. Controleurs : le joueur possede son pion, les allies et les ennemis recoivent leur IA
	AssignControllers();

	DebugGrid();
}

void UGridSubsystem_Base::RegisterPawns()
{
	PlayerPawn = nullptr;
	AllyPawns.Empty();
	EnemyPawns.Empty();

	UWorld* World = GetWorld();
	if (!World || !GridActor)
	{
		return;
	}

	for (AGridEntity_Base* Pawn : TActorRange<AGridEntity_Base>(World))
	{
		if (!IsValid(Pawn) || Pawn->IsActorBeingDestroyed())
		{
			continue;
		}

		switch (Pawn->PawnTeam)
		{
		case EGridPawnTeam_Base::Player:
			if (IsValid(PlayerPawn))
			{
				UE_LOG(LogTemp, Warning, TEXT("UGridSubsystem_Base : plusieurs pions Player ('%s' et '%s'). Seul le premier est controle par le joueur."), *PlayerPawn->GetName(), *Pawn->GetName());
			}
			else
			{
				PlayerPawn = Pawn;
			}
			break;
		case EGridPawnTeam_Base::Ally:
			AllyPawns.Add(Pawn);
			break;
		case EGridPawnTeam_Base::Enemy:
			EnemyPawns.Add(Pawn);
			break;
		default:
			// Neutral : decor, ni controleur ni tour
			break;
		}
	}

	// Le joueur d'abord : Hugo (allie) cherche sa cible dans PlayerPawn
	TArray<AGridEntity_Base*> PawnsToInitialize;
	if (IsValid(PlayerPawn))
	{
		PawnsToInitialize.Add(PlayerPawn);
	}
	for (AGridEntity_Base* AllyPawn : AllyPawns)
	{
		PawnsToInitialize.Add(AllyPawn);
	}
	for (AGridEntity_Base* EnemyPawn : EnemyPawns)
	{
		PawnsToInitialize.Add(EnemyPawn);
	}

	for (AGridEntity_Base* Pawn : PawnsToInitialize)
	{
		const FIntPoint StartCell = GridActor->WorldToCell(Pawn->GetActorLocation());
		if (!GridCells.Contains(StartCell))
		{
			UE_LOG(LogTemp, Warning, TEXT("UGridSubsystem_Base : le pion '%s' n'est sur aucune cellule (%d, %d)."), *Pawn->GetName(), StartCell.X, StartCell.Y);
		}
		Pawn->InitializePawnOnGrid(StartCell, GridActor->WorldRotationToDirection(Pawn->GetActorRotation()));
	}

	// Mode duo : le joueur a un partenaire (Hugo) dans le niveau
	if (IsValid(PlayerPawn))
	{
		PlayerPawn->OnDuoModeChanged(AllyPawns.Num() > 0);
	}
}

void UGridSubsystem_Base::AssignControllers()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Player : le premier PlayerController possede le pion du joueur
	if (IsValid(PlayerPawn))
	{
		APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0);
		if (PlayerController)
		{
			if (PlayerController->GetPawn() != PlayerPawn)
			{
				PlayerController->Possess(PlayerPawn);
			}
			if (IsValid(GridActor) && GridActor->bPlayerUsesGridCamera)
			{
				PlayerController->SetViewTarget(GridActor);
			}
		}
	}

	// Ally / Enemy : controleur IA du pion (AIControllerClass), seulement s'ils n'en ont pas deja un
	for (AGridEntity_Base* AllyPawn : AllyPawns)
	{
		if (IsValid(AllyPawn) && !AllyPawn->GetController())
		{
			AllyPawn->SpawnDefaultController();
		}
	}
	for (AGridEntity_Base* EnemyPawn : EnemyPawns)
	{
		if (IsValid(EnemyPawn) && !EnemyPawn->GetController())
		{
			EnemyPawn->SpawnDefaultController();
		}
	}
}

void UGridSubsystem_Base::ExecuteTurnOfPawn(AGridEntity_Base* Pawn)
{
	if (!IsValid(Pawn))
	{
		return;
	}

	// Un PNJ joue via son controleur IA ; sans controleur, on appelle directement son tour
	AGridAIController_Base* AIController = Cast<AGridAIController_Base>(Pawn->GetController());
	if (AIController)
	{
		AIController->ExecuteTurn();
	}
	else
	{
		Pawn->ExecutePawnTurn();
	}
}

bool UGridSubsystem_Base::IsAnyPawnMoving() const
{
	if (IsValid(PlayerPawn) && PlayerPawn->bIsMovingSmoothly)
	{
		return true;
	}
	for (const AGridEntity_Base* AllyPawn : AllyPawns)
	{
		if (IsValid(AllyPawn) && AllyPawn->bIsMovingSmoothly)
		{
			return true;
		}
	}
	for (const AGridEntity_Base* EnemyPawn : EnemyPawns)
	{
		if (IsValid(EnemyPawn) && EnemyPawn->bIsMovingSmoothly)
		{
			return true;
		}
	}
	return false;
}

void UGridSubsystem_Base::BuildPathLinks(UWorld& InWorld)
{
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(&InWorld))
	{
		if (!IsValid(Path) || Path->IsActorBeingDestroyed())
		{
			continue;
		}
		if (!Path->IsResolved())
		{
			UE_LOG(LogTemp, Warning, TEXT("GridPath '%s' : pas relie a deux cellules (aucune cellule alignee a portee)."), *Path->GetName());
			continue;
		}

		FGridCell_Base* CellA = GridCells.Find(Path->CellACoordinates);
		FGridCell_Base* CellB = GridCells.Find(Path->CellBCoordinates);
		if (!CellA || !CellB)
		{
			UE_LOG(LogTemp, Warning, TEXT("GridPath '%s' : cellule manquante en (%d, %d) ou (%d, %d)."),
				*Path->GetName(), Path->CellACoordinates.X, Path->CellACoordinates.Y, Path->CellBCoordinates.X, Path->CellBCoordinates.Y);
			continue;
		}

		// A a la plus petite coordonnee : A -> B = Nord (axe X) ou Est (axe Y)
		const EGridDirection_Base DirectionFromAToB = Path->GetDirectionFromAToB();
		CellA->Links.Add(DirectionFromAToB, Path);
		CellB->Links.Add(GridDirectionHelpers::Opposite(DirectionFromAToB), Path);
	}
}

bool UGridSubsystem_Base::TryGetStepDestination(const FIntPoint FromCellCoordinates, const EGridDirection_Base Direction, FIntPoint& OutDestinationCoordinates, AActor* MovingActor) const
{
	const FGridCell_Base* Cell = GridCells.Find(FromCellCoordinates);
	if (!Cell)
	{
		return false;
	}

	const TObjectPtr<AGridPath_Base>* Path = Cell->Links.Find(Direction);
	if (!Path || !IsValid(Path->Get()) || !(*Path)->IsPraticable(MovingActor, FromCellCoordinates))
	{
		return false;
	}

	OutDestinationCoordinates = (*Path)->GetOtherCell(FromCellCoordinates);
	return GridCells.Contains(OutDestinationCoordinates);
}

bool UGridSubsystem_Base::CanStep(const FIntPoint FromCellCoordinates, const EGridDirection_Base Direction, AActor* MovingActor) const
{
	FIntPoint DestinationCoordinates;
	return TryGetStepDestination(FromCellCoordinates, Direction, DestinationCoordinates, MovingActor);
}

bool UGridSubsystem_Base::CanStep(const FIntPoint FromCellCoordinates, const FIntPoint StepOffset, AActor* MovingActor) const
{
	EGridDirection_Base Direction;
	return GridDirectionHelpers::FromOffset(StepOffset, Direction) && CanStep(FromCellCoordinates, Direction, MovingActor);
}

bool UGridSubsystem_Base::GetDirectionBetweenCells(const FIntPoint FromCellCoordinates, const FIntPoint ToCellCoordinates, EGridDirection_Base& OutDirection) const
{
	const FIntPoint Delta = ToCellCoordinates - FromCellCoordinates;

	// Les deux cellules doivent etre differentes et alignees sur un axe
	const bool bSameCell = (Delta.X == 0 && Delta.Y == 0);
	const bool bAligned = (Delta.X == 0 || Delta.Y == 0);
	if (bSameCell || !bAligned)
	{
		return false;
	}

	return GridDirectionHelpers::FromOffset(FIntPoint(FMath::Sign(Delta.X), FMath::Sign(Delta.Y)), OutDirection);
}

bool UGridSubsystem_Base::CanMoveBetweenCells(const FIntPoint FromCellCoordinates, const FIntPoint ToCellCoordinates, AActor* MovingActor) const
{
	EGridDirection_Base Direction;
	if (!GetDirectionBetweenCells(FromCellCoordinates, ToCellCoordinates, Direction))
	{
		return false;
	}

	FIntPoint DestinationCoordinates;
	if (!TryGetStepDestination(FromCellCoordinates, Direction, DestinationCoordinates, MovingActor))
	{
		return false;
	}
	return DestinationCoordinates == ToCellCoordinates;
}

void UGridSubsystem_Base::TriggerCell(const FIntPoint CellCoordinates, AGridEntity_Base* TargetPawn)
{
	const FGridCell_Base* Cell = GridCells.Find(CellCoordinates);
	if (!Cell || !IsValid(Cell->CellActor) || !IsValid(TargetPawn))
	{
		return;
	}

	if (Cell->CellActor->CanBeActivatedBy(TargetPawn))
	{
		Cell->CellActor->ExecuteCellLogic(TargetPawn);
	}
}

void UGridSubsystem_Base::TriggerPathBetween(const FIntPoint FromCellCoordinates, const FIntPoint ToCellCoordinates, AGridEntity_Base* TargetPawn)
{
	const FGridCell_Base* Cell = GridCells.Find(FromCellCoordinates);
	EGridDirection_Base Direction;
	if (!Cell || !IsValid(TargetPawn) || !GetDirectionBetweenCells(FromCellCoordinates, ToCellCoordinates, Direction))
	{
		return;
	}

	const TObjectPtr<AGridPath_Base>* Path = Cell->Links.Find(Direction);
	if (Path && IsValid(Path->Get()))
	{
		(*Path)->ExecutePathLogic(TargetPawn, FromCellCoordinates, ToCellCoordinates);
	}
}

TArray<AGridEntity_Base*> UGridSubsystem_Base::GetEntitiesOnCell(const FIntPoint CellCoordinates) const
{
	TArray<AGridEntity_Base*> EntitiesOnCell;

	const FGridCell_Base* Cell = GridCells.Find(CellCoordinates);
	if (!Cell)
	{
		return EntitiesOnCell;
	}

	for (AGridEntity_Base* Occupant : Cell->Occupants)
	{
		if (IsValid(Occupant))
		{
			EntitiesOnCell.Add(Occupant);
		}
	}
	return EntitiesOnCell;
}

TArray<FIntPoint> UGridSubsystem_Base::GetConnectedCells(const FIntPoint FromCellCoordinates, AActor* MovingActor) const
{
	TArray<FIntPoint> ConnectedCells;

	for (const EGridDirection_Base Direction : { EGridDirection_Base::North, EGridDirection_Base::East, EGridDirection_Base::South, EGridDirection_Base::West })
	{
		FIntPoint DestinationCoordinates;
		if (TryGetStepDestination(FromCellCoordinates, Direction, DestinationCoordinates, MovingActor))
		{
			ConnectedCells.Add(DestinationCoordinates);
		}
	}
	return ConnectedCells;
}

bool UGridSubsystem_Base::GetCellAtWorldLocation(const FVector WorldLocation, FIntPoint& OutCellCoordinates) const
{
	if (!IsValid(GridActor))
	{
		return false;
	}

	const FIntPoint CellCoordinates = GridActor->WorldToCell(WorldLocation);
	if (!GridCells.Contains(CellCoordinates))
	{
		return false;
	}

	OutCellCoordinates = CellCoordinates;
	return true;
}

void UGridSubsystem_Base::ShowCellHighlights(const TArray<FIntPoint>& CellsToHighlight)
{
	if (!IsValid(GridActor))
	{
		return;
	}

	GridActor->ClearCellHighlights();

	for (const FIntPoint& CellCoordinates : CellsToHighlight)
	{
		// La surbrillance suit la hauteur de la cellule
		float HeightAboveGrid = 0.f;
		const FGridCell_Base* Cell = GridCells.Find(CellCoordinates);
		if (Cell && IsValid(Cell->CellActor))
		{
			HeightAboveGrid = GridActor->GetHeightAboveGrid(Cell->CellActor->GetActorLocation());
		}
		GridActor->AddCellHighlight(CellCoordinates, HeightAboveGrid);
	}
}

void UGridSubsystem_Base::ClearCellHighlights()
{
	if (IsValid(GridActor))
	{
		GridActor->ClearCellHighlights();
	}
}

void UGridSubsystem_Base::RefreshCellSlots(const FIntPoint CellCoordinates, const bool bSnapImmediately)
{
	const AGrid_Base* Grid = GridActor;
	const FGridCell_Base* GridCell = GridCells.Find(CellCoordinates);
	if (!Grid || !GridCell)
	{
		return;
	}

	const int32 TotalEntities = GridCell->Occupants.Num();
	for (int32 SlotIndex = 0; SlotIndex < TotalEntities; ++SlotIndex)
	{
		AGridEntity_Base* Entity = GridCell->Occupants[SlotIndex];
		if (!IsValid(Entity))
		{
			continue;
		}
		// L'entite garde sa hauteur
		const FVector HeightOffset(0.f, 0.f, Grid->GetHeightAboveGrid(Entity->GetActorLocation()));
		Entity->SetGridTargetLocation(Grid->CellToWorld(CellCoordinates, Grid->ComputeSlotOffset(SlotIndex, TotalEntities) + HeightOffset), bSnapImmediately);
	}
}

bool UGridSubsystem_Base::MoveEntity(AGridEntity_Base* Entity, const FIntPoint FromCellCoordinates, const FIntPoint ToCellCoordinates, const bool bSnapImmediately)
{
	FGridCell_Base* FromCell = GridCells.Find(FromCellCoordinates);
	FGridCell_Base* ToCell = GridCells.Find(ToCellCoordinates);
	if (!IsValid(Entity) || !FromCell || !ToCell)
	{
		return false;
	}

	FromCell->Occupants.Remove(Entity);
	ToCell->Occupants.AddUnique(Entity);

	RefreshCellSlots(FromCellCoordinates, bSnapImmediately);
	RefreshCellSlots(ToCellCoordinates, bSnapImmediately);
	return true;
}

void UGridSubsystem_Base::DebugGrid()
{
	FlushPersistentDebugLines(GetWorld());

	AGrid_Base* Grid = AGrid_Base::FindInWorld(GetWorld());
	if (!Grid)
	{
		return;
	}

	for (TPair<FIntPoint, FGridCell_Base>& Cell : GridCells)
	{
		FColor ColorCells = FColor::Red;
		const TArray<TObjectPtr<AGridEntity_Base>>& Occupants = Cell.Value.Occupants;
		if (Occupants.Num() > 0)
		{
			ColorCells = FColor::Green;
			const float BoxHalfExtentX = FMath::Min(Grid->GetSlotStepX(Occupants.Num()) * 0.4f, Grid->CellSizeX * 0.4f);
			const float BoxHalfExtentY = FMath::Min(Grid->GetSlotStepY(Occupants.Num()) * 0.4f, Grid->CellSizeY * 0.4f);

			for (AGridEntity_Base* Occupant : Occupants)
			{
				if (IsValid(Occupant))
				{
					DrawDebugBox(GetWorld(), Occupant->GetActorLocation() + FVector(0, 0, 40.0f), FVector(BoxHalfExtentX, BoxHalfExtentY, 40.f), Grid->GetActorQuat(), FColor::White, true, -1.f, 0, 1.f);
				}
			}
			DrawDebugString(GetWorld(), Grid->CellToWorld(Cell.Key) + FVector(0.f, 0.f, 50.f), FString::Printf(TEXT("(%d, %d) x%d"), Cell.Key.X, Cell.Key.Y, Occupants.Num()), nullptr, FColor::White, -1);
		}
		DrawDebugBox(GetWorld(), Grid->CellToWorld(Cell.Key), FVector(Grid->CellSizeX * 0.48f, Grid->CellSizeY * 0.48f, 0.1f), Grid->GetActorQuat(), ColorCells, true, -1.f, 0, 1.f);

		// Chemins : une seule ligne par lien (Nord et Est suffisent pour ne pas dessiner deux fois)
		for (const TPair<EGridDirection_Base, TObjectPtr<AGridPath_Base>>& Link : Cell.Value.Links)
		{
			if (Link.Key != EGridDirection_Base::North && Link.Key != EGridDirection_Base::East)
			{
				continue;
			}
			if (!IsValid(Link.Value))
			{
				continue;
			}
			const FIntPoint LinkedCellCoordinates = Link.Value->CellBCoordinates;
			FColor PathColor = FColor::Orange;
			if (Link.Value->IsPassable())
			{
				PathColor = FColor::Cyan;
			}
			DrawDebugLine(GetWorld(), Grid->CellToWorld(Cell.Key) + FVector(0, 0, 5.f), Grid->CellToWorld(LinkedCellCoordinates) + FVector(0, 0, 5.f), PathColor, true, -1.f, 0, 4.f);
		}
	}
}

// ---------------------------------------------------------------------------
// Sauvegarde
// ---------------------------------------------------------------------------

bool UGridSubsystem_Base::DoesSaveExist(const FString& SlotName, const int32 UserIndex) const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

bool UGridSubsystem_Base::SaveGrid(const FString& SlotName, const int32 UserIndex) const
{
	UWorld* World = GetWorld();
	const AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
	if (!World || !Grid)
	{
		return false;
	}

	UGridSaveGame_Base* SaveGameObject = Cast<UGridSaveGame_Base>(UGameplayStatics::CreateSaveGameObject(UGridSaveGame_Base::StaticClass()));
	if (!SaveGameObject)
	{
		return false;
	}

	SaveGameObject->CellSizeX = Grid->CellSizeX;
	SaveGameObject->CellSizeY = Grid->CellSizeY;

	// Cellules + entites (dans l'ordre des slots de chaque cellule)
	for (const TPair<FIntPoint, FGridCell_Base>& Pair : GridCells)
	{
		if (IsValid(Pair.Value.CellActor))
		{
			FGridCellSave_Base CellSave;
			CellSave.ActorClass = TSoftClassPtr<AOccupiableCell_Base>(Pair.Value.CellActor->GetClass());
			CellSave.Cell = Pair.Key;
			CellSave.HeightAboveGrid = Grid->GetHeightAboveGrid(Pair.Value.CellActor->GetActorLocation());
			SaveGameObject->Cells.Add(CellSave);
		}

		for (AGridEntity_Base* Entity : Pair.Value.Occupants)
		{
			if (!IsValid(Entity))
			{
				continue;
			}
			FGridEntitySave_Base EntitySave;
			EntitySave.ActorClass = TSoftClassPtr<AGridEntity_Base>(Entity->GetClass());
			EntitySave.Cell = Pair.Key;
			EntitySave.HeightAboveGrid = Grid->GetHeightAboveGrid(Entity->GetActorLocation());
			EntitySave.Direction = Grid->WorldRotationToDirection(Entity->GetActorRotation());
			EntitySave.bIsPushable = Entity->IsPushable();
			EntitySave.bIsPullable = Entity->IsPullable();
			EntitySave.bIsSwapable = Entity->IsSwapable();
			SaveGameObject->Entities.Add(EntitySave);
		}
	}

	// Chemins (y compris ceux qui ne sont pas relies)
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(World))
	{
		if (!IsValid(Path) || Path->IsActorBeingDestroyed() || !Path->IsResolved())
		{
			continue;
		}
		FGridPathSave_Base PathSave;
		PathSave.ActorClass = TSoftClassPtr<AGridPath_Base>(Path->GetClass());
		PathSave.CellA = Path->CellACoordinates;
		PathSave.CellB = Path->CellBCoordinates;
		PathSave.StretchAxis = Path->StretchAxis;
		PathSave.HeightAboveGrid = Grid->GetHeightAboveGrid(Path->GetActorLocation());
		PathSave.bIsPassable = Path->IsPassable();
		SaveGameObject->Paths.Add(PathSave);
	}

	return UGameplayStatics::SaveGameToSlot(SaveGameObject, SlotName, UserIndex);
}

bool UGridSubsystem_Base::LoadGrid(const FString& SlotName, const int32 UserIndex)
{
	UWorld* World = GetWorld();
	AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
	if (!World || !Grid || !UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex))
	{
		return false;
	}

	const UGridSaveGame_Base* SaveGameObject = Cast<UGridSaveGame_Base>(UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
	if (!SaveGameObject)
	{
		return false;
	}

	const bool bSameCellSizeX = FMath::IsNearlyEqual(SaveGameObject->CellSizeX, Grid->CellSizeX);
	const bool bSameCellSizeY = FMath::IsNearlyEqual(SaveGameObject->CellSizeY, Grid->CellSizeY);
	if (!bSameCellSizeX || !bSameCellSizeY)
	{
		UE_LOG(LogTemp, Warning, TEXT("LoadGrid : tailles de case sauvegardees (%.1f x %.1f) differentes de celles du niveau (%.1f x %.1f). Les coordonnees de grille sont conservees."),
			SaveGameObject->CellSizeX, SaveGameObject->CellSizeY, Grid->CellSizeX, Grid->CellSizeY);
	}

	// 1. On supprime ce qui existe
	TArray<AActor*> ToDestroy;
	for (AOccupiableCell_Base* Cell : TActorRange<AOccupiableCell_Base>(World)) { ToDestroy.Add(Cell); }
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(World)) { ToDestroy.Add(Path); }
	for (AGridEntity_Base* Entity : TActorRange<AGridEntity_Base>(World)) { ToDestroy.Add(Entity); }
	for (AActor* Actor : ToDestroy)
	{
		Actor->Destroy();
	}
	GridCells.Empty();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 2. Cellules
	for (const FGridCellSave_Base& CellSave : SaveGameObject->Cells)
	{
		AOccupiableCell_Base* CellActor = World->SpawnActor<AOccupiableCell_Base>(ResolveSavedClass(CellSave.ActorClass), Grid->CellToWorld(CellSave.Cell, FVector(0.f, 0.f, CellSave.HeightAboveGrid)), Grid->GetActorRotation(), SpawnParams);
		if (CellActor)
		{
			AGrid_Base::AttachActorToGrid(*CellActor);
		}
	}

	// 3. Chemins : on les replace entre leurs deux cellules (SetSpan les etire et les tourne)
	for (const FGridPathSave_Base& PathSave : SaveGameObject->Paths)
	{
		const FVector HeightOffset(0.f, 0.f, PathSave.HeightAboveGrid);
		const FVector MidpointLocation = (Grid->CellToWorld(PathSave.CellA, HeightOffset) + Grid->CellToWorld(PathSave.CellB, HeightOffset)) * 0.5f;

		AGridPath_Base* Path = World->SpawnActor<AGridPath_Base>(ResolveSavedClass(PathSave.ActorClass), MidpointLocation, Grid->GetActorRotation(), SpawnParams);
		if (Path)
		{
			AGrid_Base::AttachActorToGrid(*Path);
			Path->SetPassable(PathSave.bIsPassable);
			Path->StretchAxis = PathSave.StretchAxis;
			Path->SetSpan(*Grid, PathSave.CellA, PathSave.CellB);
		}
	}

	// 4. Entites (on retient l'ordre de sauvegarde pour retrouver les memes slots)
	TMap<const AGridEntity_Base*, int32> SpawnOrder;
	for (const FGridEntitySave_Base& EntitySave : SaveGameObject->Entities)
	{
		AGridEntity_Base* Entity = World->SpawnActor<AGridEntity_Base>(ResolveSavedClass(EntitySave.ActorClass), Grid->CellToWorld(EntitySave.Cell, FVector(0.f, 0.f, EntitySave.HeightAboveGrid)), Grid->DirectionToWorldRotation(EntitySave.Direction), SpawnParams);
		if (Entity)
		{
			AGrid_Base::AttachActorToGrid(*Entity);
			Entity->SetGridFlags(EntitySave.bIsPushable, EntitySave.bIsPullable, EntitySave.bIsSwapable);
			SpawnOrder.Add(Entity, SpawnOrder.Num());
		}
	}

	// 5. On reconstruit la grille, puis on remet les occupants dans l'ordre sauvegarde
	RebuildGrid();

	for (TPair<FIntPoint, FGridCell_Base>& Pair : GridCells)
	{
		// TArray<TObjectPtr<T>>::Sort dereference les elements : le predicat recoit des const T&
		Pair.Value.Occupants.Sort([&SpawnOrder](const AGridEntity_Base& FirstEntity, const AGridEntity_Base& SecondEntity)
		{
			return SpawnOrder.FindRef(&FirstEntity) < SpawnOrder.FindRef(&SecondEntity);
		});
		RefreshCellSlots(Pair.Key, true);
	}

	DebugGrid();
	return true;
}
