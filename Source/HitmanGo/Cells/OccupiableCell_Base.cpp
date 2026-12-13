#include "OccupiableCell_Base.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

#include "Grid/Grid_Base.h"
#include "Pawns/GridEntity_Base.h"

#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AOccupiableCell_Base::AOccupiableCell_Base()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	// Collision de visibilite : permet de cliquer sur la cellule en jeu
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	Mesh->SetRelativeLocation(FVector(0.f, 0.f, -5.f));
	Mesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.1f));
}

bool AOccupiableCell_Base::CanBeActivatedBy_Implementation(AGridEntity_Base* Pawn)
{
	return IsValid(Pawn);
}

void AOccupiableCell_Base::ExecuteCellLogic_Implementation(AGridEntity_Base* Pawn)
{
}

#if WITH_EDITOR
void AOccupiableCell_Base::PostEditMove(const bool bFinished)
{
	Super::PostEditMove(bFinished);
	if (bFinished)
	{
		AGrid_Base::SnapCellToGrid(*this);
		AGrid_Base::AttachActorToGrid(*this);
		// Les chemins se recalent : un chemin qui passait ici se coupe en deux, un orphelin peut se relier
		AGrid_Base::RefreshAllPaths(GetWorld());
	}
}

void AOccupiableCell_Base::Destroyed()
{
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && !World->bIsTearingDown)
	{
		// Cellule supprimee : les chemins voisins s'etirent vers la cellule suivante
		AGrid_Base::RefreshAllPaths(World, this);
	}
	Super::Destroyed();
}
#endif
