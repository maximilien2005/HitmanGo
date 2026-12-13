#include "Grid_Base.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Pawns/GridEntity_Base.h"
#include "Path/GridPath_Base.h"
#include "Cells/OccupiableCell_Base.h"

namespace
{
	void AttachToGridActor(AActor& Actor, AGrid_Base& Grid)
	{
		if (Actor.GetAttachParentActor() == &Grid || !Actor.GetRootComponent())
		{
			return;
		}

#if WITH_EDITOR
		Actor.Modify(); // Records the change for the editor's Undo.
#endif
		Actor.AttachToActor(&Grid, FAttachmentTransformRules::KeepWorldTransform);
	}
}

AGrid_Base::AGrid_Base()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);

	HighlightInstancedMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("HighlightInstancedMesh"));
	HighlightInstancedMesh->SetupAttachment(Root);
	HighlightInstancedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGrid_Base::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Premiere construction : les acteurs du niveau sont (par definition) places avec les tailles de case actuelles
	if (!bAppliedCellSizesInitialized)
	{
		AppliedCellSizeX = CellSizeX;
		AppliedCellSizeY = CellSizeY;
		bAppliedCellSizesInitialized = true;
	}

	const FVector Center(Dimensions.X * CellSizeX * 0.5f, Dimensions.Y * CellSizeY * 0.5f, 0.f);
	const float CameraHeight = FMath::Max(Dimensions.X * CellSizeX, Dimensions.Y * CellSizeY) * 0.8f;
	Camera->SetRelativeLocationAndRotation(Center + FVector(0.f, 0.f, CameraHeight), FRotator(-90.f, 0.f, 0.f));
}

FVector AGrid_Base::LocalToWorld(const FVector& LocalLocation) const
{
	const FTransform GridTransform(GetActorRotation(), GetActorLocation());
	return GridTransform.TransformPosition(LocalLocation);
}

FVector AGrid_Base::WorldToLocal(const FVector& WorldLocation) const
{
	const FTransform GridTransform(GetActorRotation(), GetActorLocation());
	return GridTransform.InverseTransformPosition(WorldLocation);
}

FVector AGrid_Base::CellToWorld(const FIntPoint Cell, const FVector& LocalOffset) const
{
	// LocalOffset.Z = hauteur au-dessus de la grille (0 = a la hauteur de la grille)
	const FVector LocalCenter((Cell.X + 0.5) * CellSizeX, (Cell.Y + 0.5) * CellSizeY, 0.0);
	return LocalToWorld(LocalCenter + LocalOffset);
}

FIntPoint AGrid_Base::WorldToCell(const FVector& WorldLocation) const
{
	const FVector LocalLocation = WorldToLocal(WorldLocation);
	return FIntPoint(FMath::FloorToInt32(LocalLocation.X / CellSizeX), FMath::FloorToInt32(LocalLocation.Y / CellSizeY));
}

void AGrid_Base::AddCellHighlight(const FIntPoint Cell, const float HeightAboveGrid)
{
	if (!IsValid(HighlightInstancedMesh))
	{
		return;
	}

	// Dans le repere de la grille (le composant est attache a la racine de la grille)
	const FVector LocalLocation((Cell.X + 0.5) * CellSizeX, (Cell.Y + 0.5) * CellSizeY, HeightAboveGrid + HighlightHeightOffset);
	HighlightInstancedMesh->AddInstance(FTransform(LocalLocation));
}

void AGrid_Base::ClearCellHighlights()
{
	if (IsValid(HighlightInstancedMesh))
	{
		HighlightInstancedMesh->ClearInstances();
	}
}

FRotator AGrid_Base::DirectionToWorldRotation(const EGridDirection_Base Direction) const
{
	float YawDegrees = 0.f;
	switch (Direction)
	{
	case EGridDirection_Base::East:
		YawDegrees = 90.f;
		break;
	case EGridDirection_Base::South:
		YawDegrees = 180.f;
		break;
	case EGridDirection_Base::West:
		YawDegrees = 270.f;
		break;
	default:
		break;
	}
	return (GetActorQuat() * FQuat(FRotator(0.f, YawDegrees, 0.f))).Rotator();
}

EGridDirection_Base AGrid_Base::WorldRotationToDirection(const FRotator& WorldRotation) const
{
	const FRotator LocalRotation = (GetActorQuat().Inverse() * WorldRotation.Quaternion()).Rotator();

	int32 Quadrant = FMath::RoundToInt32(LocalRotation.Yaw / 90.f) % 4;
	if (Quadrant < 0)
	{
		Quadrant += 4;
	}

	switch (Quadrant)
	{
	case 1:
		return EGridDirection_Base::East;
	case 2:
		return EGridDirection_Base::South;
	case 3:
		return EGridDirection_Base::West;
	default:
		return EGridDirection_Base::North;
	}
}

float AGrid_Base::GetHeightAboveGrid(const FVector& WorldLocation) const
{
	return static_cast<float>(WorldToLocal(WorldLocation).Z);
}

float AGrid_Base::GetSlotStepX(const int32 TotalEntities) const
{
	// Les lignes de slots sont espacees sur X
	const int32 ColumnCount = FMath::CeilToInt(FMath::Sqrt(static_cast<float>(FMath::Max(1, TotalEntities))));
	const int32 RowCount = FMath::DivideAndRoundUp(FMath::Max(1, TotalEntities), ColumnCount);
	const float UsableSizeX = FMath::Max(1.f, CellSizeX - 2.f * SlotPadding);
	return UsableSizeX / static_cast<float>(RowCount);
}

float AGrid_Base::GetSlotStepY(const int32 TotalEntities) const
{
	// Les colonnes de slots sont espacees sur Y
	const int32 ColumnCount = FMath::CeilToInt(FMath::Sqrt(static_cast<float>(FMath::Max(1, TotalEntities))));
	const float UsableSizeY = FMath::Max(1.f, CellSizeY - 2.f * SlotPadding);
	return UsableSizeY / static_cast<float>(ColumnCount);
}

FVector AGrid_Base::ComputeSlotOffset(const int32 SlotIndex, const int32 TotalEntities) const
{
	if (TotalEntities <= 1)
	{
		return FVector::ZeroVector;
	}

	// 2 -> 2 cote a cote (axe Y), 3-4 -> 2x2, 5-9 -> 3x3 ... ; chaque ligne est centree
	const int32 ColumnCount = FMath::CeilToInt(FMath::Sqrt(static_cast<float>(TotalEntities)));
	const int32 RowCount = FMath::DivideAndRoundUp(TotalEntities, ColumnCount);

	const int32 RowIndex = SlotIndex / ColumnCount;
	const int32 ColumnIndex = SlotIndex % ColumnCount;

	int32 EntitiesInRow = ColumnCount;
	if (RowIndex == RowCount - 1)
	{
		EntitiesInRow = TotalEntities - RowIndex * ColumnCount;
	}

	const float OffsetX = (RowIndex - (RowCount - 1) * 0.5f) * GetSlotStepX(TotalEntities);
	const float OffsetY = (ColumnIndex - (EntitiesInRow - 1) * 0.5f) * GetSlotStepY(TotalEntities);
	return FVector(OffsetX, OffsetY, 0.f);
}

AGrid_Base* AGrid_Base::FindInWorld(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	for (AGrid_Base* Grid : TActorRange<AGrid_Base>(World))
	{
		return Grid; // First one.
	}
	return nullptr;
}

void AGrid_Base::AttachActorToGrid(AActor& Actor)
{
	AGrid_Base* Grid = FindInWorld(Actor.GetWorld());
	if (Grid)
	{
		AttachToGridActor(Actor, *Grid);
	}
}

#if WITH_EDITOR
namespace
{
	// Place chaque entite sur sa cellule (donnee par CellOfEntity), decalee selon son slot si elles sont plusieurs
	void LayoutEntities(const AGrid_Base& Grid, const TMap<AGridEntity_Base*, FIntPoint>& CellOfEntity)
	{
		TMap<FIntPoint, TArray<AGridEntity_Base*>> EntitiesByCell;
		for (const TPair<AGridEntity_Base*, FIntPoint>& EntityAndCell : CellOfEntity)
		{
			EntitiesByCell.FindOrAdd(EntityAndCell.Value).Add(EntityAndCell.Key);
		}

		for (TPair<FIntPoint, TArray<AGridEntity_Base*>>& CellAndEntities : EntitiesByCell)
		{
			// Ordre stable en editeur : par nom
			CellAndEntities.Value.Sort([](const AGridEntity_Base& FirstEntity, const AGridEntity_Base& SecondEntity)
			{
				return FirstEntity.GetFName().LexicalLess(SecondEntity.GetFName());
			});

			const int32 TotalEntities = CellAndEntities.Value.Num();
			for (int32 SlotIndex = 0; SlotIndex < TotalEntities; ++SlotIndex)
			{
				AGridEntity_Base* Entity = CellAndEntities.Value[SlotIndex];
				const FVector CurrentLocation = Entity->GetActorLocation();
				const FVector HeightOffset(0.f, 0.f, Grid.GetHeightAboveGrid(CurrentLocation));
				const FVector TargetLocation = Grid.CellToWorld(CellAndEntities.Key, Grid.ComputeSlotOffset(SlotIndex, TotalEntities) + HeightOffset);

				if (!TargetLocation.Equals(CurrentLocation))
				{
					Entity->Modify(); // Records the change for the editor's Undo.
					Entity->SetActorLocation(TargetLocation);
				}
			}
		}
	}
}

namespace
{
	// Une cellule ne peut pas etre sur la meme case qu'une autre, ni sur une case voisine (distance de Manhattan <= 1)
	bool IsCellPlacementAllowed(UWorld* World, const AGrid_Base& Grid, const FIntPoint CellCoordinates, const AActor* IgnoredCell)
	{
		for (AOccupiableCell_Base* OtherCell : TActorRange<AOccupiableCell_Base>(World))
		{
			if (!IsValid(OtherCell) || OtherCell == IgnoredCell || OtherCell->IsActorBeingDestroyed())
			{
				continue;
			}
			const FIntPoint OtherCoordinates = Grid.WorldToCell(OtherCell->GetActorLocation());
			const int32 ManhattanDistance = FMath::Abs(OtherCoordinates.X - CellCoordinates.X) + FMath::Abs(OtherCoordinates.Y - CellCoordinates.Y);
			if (ManhattanDistance <= 1)
			{
				return false;
			}
		}
		return true;
	}
}

void AGrid_Base::SnapCellToGrid(AOccupiableCell_Base& CellActor)
{
	UWorld* World = CellActor.GetWorld();
	const AGrid_Base* Grid = FindInWorld(World);
	if (!Grid)
	{
		return;
	}

	const FVector CurrentLocation = CellActor.GetActorLocation();
	const FIntPoint DroppedCell = Grid->WorldToCell(CurrentLocation);
	FIntPoint TargetCell = DroppedCell;

	if (!IsCellPlacementAllowed(World, *Grid, DroppedCell, &CellActor))
	{
		// On cherche la case libre valide la plus proche, par anneaux de plus en plus grands autour de la case visee
		const int32 MaxSearchRadius = 20;
		bool bFoundCell = false;
		for (int32 SearchRadius = 1; SearchRadius <= MaxSearchRadius && !bFoundCell; ++SearchRadius)
		{
			for (int32 OffsetX = -SearchRadius; OffsetX <= SearchRadius && !bFoundCell; ++OffsetX)
			{
				const int32 OffsetY = SearchRadius - FMath::Abs(OffsetX);
				const FIntPoint FirstCandidate(DroppedCell.X + OffsetX, DroppedCell.Y + OffsetY);
				const FIntPoint SecondCandidate(DroppedCell.X + OffsetX, DroppedCell.Y - OffsetY);

				if (IsCellPlacementAllowed(World, *Grid, FirstCandidate, &CellActor))
				{
					TargetCell = FirstCandidate;
					bFoundCell = true;
				}
				else if (IsCellPlacementAllowed(World, *Grid, SecondCandidate, &CellActor))
				{
					TargetCell = SecondCandidate;
					bFoundCell = true;
				}
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("AOccupiableCell_Base : placement invalide en (%d, %d) - trop proche d'une autre cellule. Deplacee en (%d, %d)."),
			DroppedCell.X, DroppedCell.Y, TargetCell.X, TargetCell.Y);
	}

	const FVector HeightOffset(0.f, 0.f, Grid->GetHeightAboveGrid(CurrentLocation));
	const FVector SnappedLocation = Grid->CellToWorld(TargetCell, HeightOffset);

	if (!SnappedLocation.Equals(CurrentLocation))
	{
		CellActor.Modify(); // Records the change for the editor's Undo.
		CellActor.SetActorLocation(SnappedLocation);
	}
}

void AGrid_Base::AttachAllToGrid(UWorld* World, const AActor* IgnoredActor)
{
	AGrid_Base* Grid = FindInWorld(World);
	if (!Grid)
	{
		return;
	}

	for (AOccupiableCell_Base* CellActor : TActorRange<AOccupiableCell_Base>(World))
	{
		if (IsValid(CellActor) && CellActor != IgnoredActor && !CellActor->IsActorBeingDestroyed())
		{
			AttachToGridActor(*CellActor, *Grid);
		}
	}
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(World))
	{
		if (IsValid(Path) && Path != IgnoredActor && !Path->IsActorBeingDestroyed())
		{
			AttachToGridActor(*Path, *Grid);
		}
	}
	for (AGridEntity_Base* Entity : TActorRange<AGridEntity_Base>(World))
	{
		if (IsValid(Entity) && Entity != IgnoredActor && !Entity->IsActorBeingDestroyed())
		{
			AttachToGridActor(*Entity, *Grid);
		}
	}
}

void AGrid_Base::RefreshEntitySlots(UWorld* World)
{
	AGrid_Base* Grid = FindInWorld(World);
	if (!Grid)
	{
		return;
	}

	TMap<AGridEntity_Base*, FIntPoint> CellOfEntity;
	for (AGridEntity_Base* Entity : TActorRange<AGridEntity_Base>(World))
	{
		if (IsValid(Entity) && !Entity->IsActorBeingDestroyed())
		{
			AttachToGridActor(*Entity, *Grid);
			CellOfEntity.Add(Entity, Grid->WorldToCell(Entity->GetActorLocation()));
		}
	}

	LayoutEntities(*Grid, CellOfEntity);
}

void AGrid_Base::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld())
	{
		return;
	}

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	if (PropertyName == GET_MEMBER_NAME_CHECKED(AGrid_Base, CellSizeX) || PropertyName == GET_MEMBER_NAME_CHECKED(AGrid_Base, CellSizeY))
	{
		const float OldCellSizeX = AppliedCellSizeX;
		const float OldCellSizeY = AppliedCellSizeY;
		AppliedCellSizeX = CellSizeX;
		AppliedCellSizeY = CellSizeY;
		ApplyCellSizeChange(OldCellSizeX, OldCellSizeY);
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AGrid_Base, SlotPadding))
	{
		RefreshEntitySlots(World);
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AGrid_Base, MaxEmptySlots))
	{
		RefreshAllPaths(World);
	}
}

void AGrid_Base::ApplyCellSizeChange(const float OldCellSizeX, const float OldCellSizeY)
{
	UWorld* World = GetWorld();
	if (!World || OldCellSizeX <= 0.f || OldCellSizeY <= 0.f)
	{
		return;
	}
	if (FMath::IsNearlyEqual(OldCellSizeX, CellSizeX) && FMath::IsNearlyEqual(OldCellSizeY, CellSizeY))
	{
		return;
	}

	// Les acteurs sont encore places avec les anciennes tailles : ce sont elles qui donnent leur cellule
	auto FindCellWithOldSizes = [this, OldCellSizeX, OldCellSizeY](const FVector& ActorLocation)
	{
		const FVector LocalLocation = WorldToLocal(ActorLocation);
		return FIntPoint(FMath::FloorToInt32(LocalLocation.X / OldCellSizeX), FMath::FloorToInt32(LocalLocation.Y / OldCellSizeY));
	};

	// 1. Cellules : memes coordonnees, nouvelle position
	for (AOccupiableCell_Base* CellActor : TActorRange<AOccupiableCell_Base>(World))
	{
		if (!IsValid(CellActor) || CellActor->IsActorBeingDestroyed())
		{
			continue;
		}
		const FVector CurrentLocation = CellActor->GetActorLocation();
		const FVector HeightOffset(0.f, 0.f, GetHeightAboveGrid(CurrentLocation));
		const FVector TargetLocation = CellToWorld(FindCellWithOldSizes(CurrentLocation), HeightOffset);

		CellActor->Modify(); // Records the change for the editor's Undo.
		CellActor->SetActorLocation(TargetLocation);
	}

	// 2. Entites : meme cellule, slots recalcules avec les nouvelles tailles
	TMap<AGridEntity_Base*, FIntPoint> CellOfEntity;
	for (AGridEntity_Base* Entity : TActorRange<AGridEntity_Base>(World))
	{
		if (IsValid(Entity) && !Entity->IsActorBeingDestroyed())
		{
			CellOfEntity.Add(Entity, FindCellWithOldSizes(Entity->GetActorLocation()));
		}
	}
	LayoutEntities(*this, CellOfEntity);

	// 3. Chemins pas relies : on garde leur position proportionnelle (les chemins relies sont recalcules juste apres)
	const float SizeRatioX = CellSizeX / OldCellSizeX;
	const float SizeRatioY = CellSizeY / OldCellSizeY;
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(World))
	{
		if (!IsValid(Path) || Path->IsActorBeingDestroyed() || Path->IsResolved())
		{
			continue;
		}
		const FVector LocalLocation = WorldToLocal(Path->GetActorLocation());
		Path->Modify();
		Path->SetActorLocation(LocalToWorld(FVector(LocalLocation.X * SizeRatioX, LocalLocation.Y * SizeRatioY, LocalLocation.Z)));
	}

	// 4. Chemins relies : se replacent entre leurs cellules et se re-etirent
	RefreshAllPaths(World);
}

// ---------------------------------------------------------------------------
// Chemins (editeur)
// ---------------------------------------------------------------------------
namespace
{
	using FCellMap = TMap<FIntPoint, AOccupiableCell_Base*>;

	// Coordonnees d'une case sur une ligne : bAlongX -> la ligne est Y = LineCoordinate et la position varie en X (sinon l'inverse)
	FIntPoint MakeCellCoordinates(const bool bAlongX, const int32 LineCoordinate, const int32 CoordinateAlongLine)
	{
		if (bAlongX)
		{
			return FIntPoint(CoordinateAlongLine, LineCoordinate);
		}
		return FIntPoint(LineCoordinate, CoordinateAlongLine);
	}

	// Plus proche index de demi-case impair (= centre d'une cellule : la cellule c est a la demi-case 2c+1)
	int32 SnapToCellCenterHalfIndex(const float HalfCellsValue)
	{
		return 2 * FMath::FloorToInt32(HalfCellsValue * 0.5f) + 1;
	}

	// Recale un chemin deja relie :
	//  - extremite supprimee -> on etire vers la cellule suivante (dans la limite de MaxEmptySlots),
	//  - cellules au milieu -> le chemin est coupe en plusieurs (les morceaux en plus sont des nouveaux acteurs).
	bool ReconcilePath(AGridPath_Base& Path, AGrid_Base& Grid, const FCellMap& CellsByCoordinates)
	{
		const bool bAlongX = Path.IsAlongX();

		int32 LineCoordinate = Path.CellACoordinates.X;
		int32 StartCoordinate = Path.CellACoordinates.Y;
		int32 EndCoordinate = Path.CellBCoordinates.Y;
		if (bAlongX)
		{
			LineCoordinate = Path.CellACoordinates.Y;
			StartCoordinate = Path.CellACoordinates.X;
			EndCoordinate = Path.CellBCoordinates.X;
		}
		if (StartCoordinate > EndCoordinate)
		{
			Swap(StartCoordinate, EndCoordinate);
		}

		const int32 MaxStepsBetweenCells = Grid.MaxEmptySlots + 1; // ecart max (en cases) entre deux cellules reliees
		auto HasCellAt = [&](const int32 CoordinateAlongLine)
		{
			return CellsByCoordinates.Contains(MakeCellCoordinates(bAlongX, LineCoordinate, CoordinateAlongLine));
		};

		if (!HasCellAt(StartCoordinate))
		{
			bool bFoundCell = false;
			for (int32 CoordinateAlongLine = StartCoordinate - 1; CoordinateAlongLine >= StartCoordinate - MaxStepsBetweenCells; --CoordinateAlongLine)
			{
				if (HasCellAt(CoordinateAlongLine))
				{
					StartCoordinate = CoordinateAlongLine;
					bFoundCell = true;
					break;
				}
			}
			if (!bFoundCell)
			{
				Path.ClearSpan();
				return false;
			}
		}
		if (!HasCellAt(EndCoordinate))
		{
			bool bFoundCell = false;
			for (int32 CoordinateAlongLine = EndCoordinate + 1; CoordinateAlongLine <= EndCoordinate + MaxStepsBetweenCells; ++CoordinateAlongLine)
			{
				if (HasCellAt(CoordinateAlongLine))
				{
					EndCoordinate = CoordinateAlongLine;
					bFoundCell = true;
					break;
				}
			}
			if (!bFoundCell)
			{
				Path.ClearSpan();
				return false;
			}
		}

		TArray<int32> CellCoordinatesAlongLine;
		for (int32 CoordinateAlongLine = StartCoordinate; CoordinateAlongLine <= EndCoordinate; ++CoordinateAlongLine)
		{
			if (HasCellAt(CoordinateAlongLine))
			{
				CellCoordinatesAlongLine.Add(CoordinateAlongLine);
			}
		}

		bool bPathUsed = false;
		for (int32 PieceIndex = 0; PieceIndex + 1 < CellCoordinatesAlongLine.Num(); ++PieceIndex)
		{
			const int32 StepsInPiece = CellCoordinatesAlongLine[PieceIndex + 1] - CellCoordinatesAlongLine[PieceIndex];
			if (StepsInPiece > MaxStepsBetweenCells)
			{
				continue; // trop de cases vides : pas de chemin pour ce morceau
			}

			const FIntPoint PieceFirstCell = MakeCellCoordinates(bAlongX, LineCoordinate, CellCoordinatesAlongLine[PieceIndex]);
			const FIntPoint PieceSecondCell = MakeCellCoordinates(bAlongX, LineCoordinate, CellCoordinatesAlongLine[PieceIndex + 1]);

			if (!bPathUsed)
			{
				Path.SetSpan(Grid, PieceFirstCell, PieceSecondCell);
				bPathUsed = true;
				continue;
			}

			UWorld* World = Path.GetWorld();
			if (!World)
			{
				continue;
			}

			FActorSpawnParameters SpawnParameters;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AGridPath_Base* NewPath = World->SpawnActor<AGridPath_Base>(Path.GetClass(), Path.GetActorLocation(), Path.GetActorRotation(), SpawnParameters);
			if (NewPath)
			{
				AttachToGridActor(*NewPath, Grid);
				NewPath->CopySettingsFrom(Path);
				NewPath->SetSpan(Grid, PieceFirstCell, PieceSecondCell);
			}
		}

		if (!bPathUsed)
		{
			Path.ClearSpan();
			return false;
		}
		return true;
	}

	// Chemin pose a la main : on cherche, sur son axe, la cellule avant et la cellule apres sa position
	bool PlaceFromPivot(AGridPath_Base& Path, AGrid_Base& Grid, const FCellMap& CellsByCoordinates)
	{
		const FVector LocalLocation = Grid.WorldToLocal(Path.GetActorLocation());
		const float HalfCellsX = LocalLocation.X / (Grid.CellSizeX * 0.5f);
		const float HalfCellsY = LocalLocation.Y / (Grid.CellSizeY * 0.5f);

		struct FPathCandidate
		{
			bool bAlongX;
			int32 LineCoordinate;
			int32 PivotHalfIndex; // position sur la ligne, en demi-cases
			float DistanceToLine;
		};

		// Lien sur l'axe X : la ligne est la rangee Y la plus proche ; lien sur l'axe Y : l'inverse
		FPathCandidate Candidates[2] = {
			{ true,  (SnapToCellCenterHalfIndex(HalfCellsY) - 1) / 2, FMath::RoundToInt32(HalfCellsX), FMath::Abs(HalfCellsY - SnapToCellCenterHalfIndex(HalfCellsY)) },
			{ false, (SnapToCellCenterHalfIndex(HalfCellsX) - 1) / 2, FMath::RoundToInt32(HalfCellsY), FMath::Abs(HalfCellsX - SnapToCellCenterHalfIndex(HalfCellsX)) }
		};
		if (Candidates[1].DistanceToLine < Candidates[0].DistanceToLine)
		{
			Swap(Candidates[0], Candidates[1]);
		}

		const int32 MaxStepsBetweenCells = Grid.MaxEmptySlots + 1;

		for (const FPathCandidate& Candidate : Candidates)
		{
			auto HasCellAt = [&](const int32 CoordinateAlongLine)
			{
				return CellsByCoordinates.Contains(MakeCellCoordinates(Candidate.bAlongX, Candidate.LineCoordinate, CoordinateAlongLine));
			};

			// Une cellule c est a la demi-case 2c+1 : cellules avant = 2c+1 < pivot, apres = 2c+1 > pivot
			const float PivotInCellUnits = (Candidate.PivotHalfIndex - 1) * 0.5f;
			const int32 FirstCoordinateBefore = FMath::CeilToInt32(PivotInCellUnits) - 1;
			const int32 FirstCoordinateAfter = FMath::FloorToInt32(PivotInCellUnits) + 1;

			bool bHasCellBefore = false;
			bool bHasCellAfter = false;
			int32 CoordinateBefore = 0;
			int32 CoordinateAfter = 0;
			for (int32 CoordinateAlongLine = FirstCoordinateBefore; CoordinateAlongLine >= FirstCoordinateBefore - MaxStepsBetweenCells && !bHasCellBefore; --CoordinateAlongLine)
			{
				if (HasCellAt(CoordinateAlongLine))
				{
					CoordinateBefore = CoordinateAlongLine;
					bHasCellBefore = true;
				}
			}
			for (int32 CoordinateAlongLine = FirstCoordinateAfter; CoordinateAlongLine <= FirstCoordinateAfter + MaxStepsBetweenCells && !bHasCellAfter; ++CoordinateAlongLine)
			{
				if (HasCellAt(CoordinateAlongLine))
				{
					CoordinateAfter = CoordinateAlongLine;
					bHasCellAfter = true;
				}
			}
			if (!bHasCellBefore || !bHasCellAfter)
			{
				continue;
			}

			// Si le chemin est pose sur une cellule, la plage la traverse : ReconcilePath le coupera en deux
			Path.SetSpan(
				Grid,
				MakeCellCoordinates(Candidate.bAlongX, Candidate.LineCoordinate, CoordinateBefore),
				MakeCellCoordinates(Candidate.bAlongX, Candidate.LineCoordinate, CoordinateAfter));
			if (ReconcilePath(Path, Grid, CellsByCoordinates))
			{
				return true;
			}
		}
		return false;
	}

	// Pas de cellules des deux cotes : on le range quand meme proprement entre deux cases
	void SnapUnresolved(AGridPath_Base& Path, const AGrid_Base& Grid)
	{
		const FVector CurrentLocation = Path.GetActorLocation();
		const FVector LocalLocation = Grid.WorldToLocal(CurrentLocation);
		const float HalfCellSizeX = Grid.CellSizeX * 0.5f;
		const float HalfCellSizeY = Grid.CellSizeY * 0.5f;
		const float HalfCellsX = LocalLocation.X / HalfCellSizeX;
		const float HalfCellsY = LocalLocation.Y / HalfCellSizeY;

		const float DistanceToRowCenter = FMath::Abs(HalfCellsY - SnapToCellCenterHalfIndex(HalfCellsY));
		const float DistanceToColumnCenter = FMath::Abs(HalfCellsX - SnapToCellCenterHalfIndex(HalfCellsX));
		const bool bAlongX = DistanceToRowCenter <= DistanceToColumnCenter;

		int32 HalfIndexX = SnapToCellCenterHalfIndex(HalfCellsX);
		int32 HalfIndexY = 2 * FMath::RoundToInt32(HalfCellsY * 0.5f);
		float YawDegrees = 90.f;
		if (bAlongX)
		{
			HalfIndexX = 2 * FMath::RoundToInt32(HalfCellsX * 0.5f);
			HalfIndexY = SnapToCellCenterHalfIndex(HalfCellsY);
			YawDegrees = 0.f;
		}

		// On garde la hauteur du chemin
		const FVector SnappedLocation = Grid.LocalToWorld(FVector(HalfIndexX * HalfCellSizeX, HalfIndexY * HalfCellSizeY, LocalLocation.Z));
		const FRotator SnappedRotation = (Grid.GetActorQuat() * FQuat(FRotator(0.f, YawDegrees, 0.f))).Rotator();

		if (!SnappedLocation.Equals(CurrentLocation) || !Path.GetActorRotation().Equals(SnappedRotation))
		{
			Path.Modify();
			Path.SetActorLocationAndRotation(SnappedLocation, SnappedRotation);
		}
	}
}

void AGrid_Base::RefreshAllPaths(UWorld* World, const AActor* IgnoredCell)
{
	static bool bIsRefreshing = false;
	if (bIsRefreshing || !World || World->bIsTearingDown)
	{
		return;
	}

	AGrid_Base* Grid = FindInWorld(World);
	if (!Grid)
	{
		return;
	}

	bIsRefreshing = true;

	// Cellules, chemins et entites sont des enfants de la grille (rattrape aussi les acteurs poses avant cette version)
	AttachAllToGrid(World, IgnoredCell);

	FCellMap CellsByCoordinates;
	for (AOccupiableCell_Base* CellActor : TActorRange<AOccupiableCell_Base>(World))
	{
		if (IsValid(CellActor) && CellActor != IgnoredCell && !CellActor->IsActorBeingDestroyed())
		{
			CellsByCoordinates.Add(Grid->WorldToCell(CellActor->GetActorLocation()), CellActor);
		}
	}

	TArray<AGridPath_Base*> AllPaths;
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(World))
	{
		if (IsValid(Path) && !Path->IsActorBeingDestroyed())
		{
			AllPaths.Add(Path);
		}
	}

	// 1. Chemins deja relies : recalage / etirement / decoupage
	for (AGridPath_Base* Path : AllPaths)
	{
		if (Path->IsResolved())
		{
			ReconcilePath(*Path, *Grid, CellsByCoordinates);
		}
	}

	// 2. Chemins pas relies (poses ou deplaces a la main, ou orphelins) : on cherche leurs deux cellules
	for (AGridPath_Base* Path : AllPaths)
	{
		if (!Path->IsResolved() && !PlaceFromPivot(*Path, *Grid, CellsByCoordinates))
		{
			SnapUnresolved(*Path, *Grid);
		}
	}

	// 3. Doublons : deux chemins entre les memes cellules -> on garde le premier
	TSet<TTuple<FIntPoint, FIntPoint>> SeenSpans;
	for (AGridPath_Base* Path : TActorRange<AGridPath_Base>(World))
	{
		if (!IsValid(Path) || Path->IsActorBeingDestroyed() || !Path->IsResolved())
		{
			continue;
		}
		const TTuple<FIntPoint, FIntPoint> SpanKey(Path->CellACoordinates, Path->CellBCoordinates);
		if (SeenSpans.Contains(SpanKey))
		{
			Path->Destroy();
		}
		else
		{
			SeenSpans.Add(SpanKey);
		}
	}

	bIsRefreshing = false;
}
#endif
