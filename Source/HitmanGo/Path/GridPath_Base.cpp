#include "GridPath_Base.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Grid/Grid_Base.h"
#include "UObject/ConstructorHelpers.h"

AGridPath_Base::AGridPath_Base()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// Placeholder : barre de 100 de long sur X local (= 1 case). Tu peux changer sa taille : c'est la taille "pour 1 case".
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, 2.f));
	Mesh->SetRelativeScale3D(FVector(1.0f, 0.1f, 0.04f));
}

void AGridPath_Base::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyStretch(); // au cas ou le scale aurait ete remis a zero (reconstruction, rechargement du niveau...)
}

void AGridPath_Base::ApplyStretch()
{
	if (!Mesh)
	{
		return;
	}

	// Taille "pour 1 case" = scale du Mesh dans la classe (le Blueprint si tu en utilises un)
	FVector BaseScale = FVector::OneVector;
	const AGridPath_Base* ClassDefault = GetClass()->GetDefaultObject<AGridPath_Base>();
	if (ClassDefault && ClassDefault->Mesh)
	{
		BaseScale = ClassDefault->Mesh->GetRelativeScale3D();
	}

	// 1 case vide couverte = x1, 3 cases vides = x3 (x1 aussi quand les cellules sont voisines ou si le chemin n'est pas relie)
	float StretchFactor = 1.f;
	if (bIsResolved)
	{
		StretchFactor = static_cast<float>(FMath::Max(1, EmptySlots));
	}

	// Seul l'axe choisi est etire ; l'autre garde sa taille de base (utile quand on change StretchAxis)
	FVector MeshScale = Mesh->GetRelativeScale3D();
	MeshScale.X = BaseScale.X;
	MeshScale.Y = BaseScale.Y;
	if (StretchAxis == EGridPathStretchAxis_Base::MeshX)
	{
		MeshScale.X = BaseScale.X * StretchFactor;
	}
	else
	{
		MeshScale.Y = BaseScale.Y * StretchFactor;
	}
	Mesh->SetRelativeScale3D(MeshScale);
}

bool AGridPath_Base::IsPraticable_Implementation(AActor* MovingActor, FIntPoint FromCell) const
{
	return bIsPassable;
}

void AGridPath_Base::ExecutePathLogic_Implementation(AGridEntity_Base* Pawn, FIntPoint FromCell, FIntPoint ToCell)
{
}

EGridDirection_Base AGridPath_Base::GetDirectionFromAToB() const
{
	if (IsAlongX())
	{
		return EGridDirection_Base::North;
	}
	return EGridDirection_Base::East;
}

FIntPoint AGridPath_Base::GetOtherCell(const FIntPoint FromCellCoordinates) const
{
	if (FromCellCoordinates == CellACoordinates)
	{
		return CellBCoordinates;
	}
	return CellACoordinates;
}

void AGridPath_Base::SetSpan(const AGrid_Base& Grid, FIntPoint NewCellACoordinates, FIntPoint NewCellBCoordinates)
{
	const bool bSameCell = (NewCellACoordinates == NewCellBCoordinates);
	const bool bAligned = (NewCellACoordinates.X == NewCellBCoordinates.X) || (NewCellACoordinates.Y == NewCellBCoordinates.Y);
	if (bSameCell || !bAligned)
	{
		ClearSpan(); // pas alignees : pas un chemin
		return;
	}
	if (NewCellACoordinates.X > NewCellBCoordinates.X || NewCellACoordinates.Y > NewCellBCoordinates.Y)
	{
		Swap(NewCellACoordinates, NewCellBCoordinates);
	}

#if WITH_EDITOR
	Modify(); // Records the change for the editor's Undo.
#endif

	CellACoordinates = NewCellACoordinates;
	CellBCoordinates = NewCellBCoordinates;
	bIsResolved = true;

	const int32 StepsBetweenCells = FMath::Abs(CellBCoordinates.X - CellACoordinates.X) + FMath::Abs(CellBCoordinates.Y - CellACoordinates.Y);
	EmptySlots = StepsBetweenCells - 1;

	// Au milieu des deux cellules, en gardant la hauteur du chemin
	const FVector HeightOffset(0.f, 0.f, Grid.GetHeightAboveGrid(GetActorLocation()));
	const FVector MidpointLocation = (Grid.CellToWorld(CellACoordinates, HeightOffset) + Grid.CellToWorld(CellBCoordinates, HeightOffset)) * 0.5f;

	// Le mesh est allonge sur X local : yaw 0 pour l'axe X, 90 pour l'axe Y (par rapport a la rotation de la grille)
	float YawDegrees = 90.f;
	if (IsAlongX())
	{
		YawDegrees = 0.f;
	}
	const FRotator WorldRotation = (Grid.GetActorQuat() * FQuat(FRotator(0.f, YawDegrees, 0.f))).Rotator();
	SetActorLocationAndRotation(MidpointLocation, WorldRotation);

	ApplyStretch();
	OnSpanApplied();
}

void AGridPath_Base::OnSpanApplied()
{
}

void AGridPath_Base::ClearSpan()
{
#if WITH_EDITOR
	Modify();
#endif
	bIsResolved = false;
	EmptySlots = 0;
	ApplyStretch();
	OnSpanApplied();
}

void AGridPath_Base::CopySettingsFrom(const AGridPath_Base& OtherPath)
{
	bIsPassable = OtherPath.bIsPassable;
	StretchAxis = OtherPath.StretchAxis;
	if (Mesh && OtherPath.Mesh)
	{
		Mesh->SetStaticMesh(OtherPath.Mesh->GetStaticMesh());
	}
}

#if WITH_EDITOR
void AGridPath_Base::PostEditMove(const bool bFinished)
{
	Super::PostEditMove(bFinished);
	if (!bFinished)
	{
		return;
	}

	UWorld* World = GetWorld();
	const AGrid_Base* Grid = AGrid_Base::FindInWorld(World);
	if (!Grid)
	{
		return;
	}

	// Si l'utilisateur l'a deplace a la main, on oublie son ancienne liaison : il se relie a nouveau depuis sa nouvelle position
	if (bIsResolved)
	{
		// On compare la position sur le sol de la grille : la hauteur du chemin se regle librement
		const FVector ExpectedLocalLocation = Grid->WorldToLocal((Grid->CellToWorld(CellACoordinates) + Grid->CellToWorld(CellBCoordinates)) * 0.5f);
		const FVector CurrentLocalLocation = Grid->WorldToLocal(GetActorLocation());
		const bool bSameX = FMath::IsNearlyEqual(ExpectedLocalLocation.X, CurrentLocalLocation.X, 1.0);
		const bool bSameY = FMath::IsNearlyEqual(ExpectedLocalLocation.Y, CurrentLocalLocation.Y, 1.0);
		if (!bSameX || !bSameY)
		{
			ClearSpan();
		}
	}

	AGrid_Base::AttachActorToGrid(*this);
	AGrid_Base::RefreshAllPaths(World);
}

void AGridPath_Base::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	ApplyStretch(); // StretchAxis a pu changer
}
#endif
