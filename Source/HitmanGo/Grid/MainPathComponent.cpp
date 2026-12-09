#include "MainPathComponent.h"
#include "GridManager.h"
#include "Pawns/MasterPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Containers/Ticker.h"

AMainPath::AMainPath() {
	PrimaryActorTick.bCanEverTick = false;

	PathMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PathMesh"));
	SetRootComponent(PathMesh);
	PathMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PathMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	PathMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	PathMesh->SetVisibility(false, false);
}

bool AMainPath::IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const {
	return true;
}

void AMainPath::ExecutePathLogic_Implementation(AMasterPawn* Pawn, FVector2D TraversedPathCoords) {}

void AMainPath::ApplyEndpoints(FIntVector2 NewCellA, FIntVector2 NewCellB) {
	GridCellPositionA = NewCellA;
	GridCellPositionB = NewCellB;
	PathCoordinates = FVector2D((NewCellA.X + NewCellB.X) * 0.5f, (NewCellA.Y + NewCellB.Y) * 0.5f);

	// L'acteur est placé au milieu du chemin, avec la rotation de la grille : les tuiles portent l'orientation
	if (IsValid(GridManager) && GridManager->EspaceCells > 0.0f) {
		const float Spacing = GridManager->EspaceCells;
		const FTransform& GridTransform = GridManager->GetActorTransform();
		SetActorLocationAndRotation(
			GridTransform.TransformPosition(FVector(PathCoordinates.X * Spacing, PathCoordinates.Y * Spacing, 0.0f)),
			GridTransform.GetRotation()
		);
	}

	RebuildSegments();
}

void AMainPath::RebuildSegments() {
	for (UStaticMeshComponent* OldComponent : SegmentComponents) {
		if (IsValid(OldComponent)) {
			OldComponent->DestroyComponent();
		}
	}
	SegmentComponents.Reset();

	if (IsValid(PathMesh) && PathMesh->IsVisible()) {
		PathMesh->SetVisibility(false, false);
	}

	const int32 DeltaX = GridCellPositionB.X - GridCellPositionA.X;
	const int32 DeltaY = GridCellPositionB.Y - GridCellPositionA.Y;

	bInvalidSegment = ((DeltaX != 0) == (DeltaY != 0));
	// Le chemin occupe les cases vides entre ses deux cellules A et B
	const int32 CellDistance = FMath::Abs(DeltaX) + FMath::Abs(DeltaY);
	PathLength = FMath::Max(1, CellDistance - 1);

	if (bInvalidSegment || !IsValid(GridManager) || GridManager->EspaceCells <= 0.0f || !IsValid(GetRootComponent())) {
		return;
	}

	const float Spacing = GridManager->EspaceCells;
	const int32 StepX = FMath::Sign(DeltaX);
	const int32 StepY = FMath::Sign(DeltaY);

	// Tuiles modélisées le long de Y local : Est = 0, Sud = 90, Ouest = 180, Nord = 270
	float Yaw = 270.0f;
	if (StepY > 0) {
		Yaw = 0.0f;
	}
	else if (StepX < 0) {
		Yaw = 90.0f;
	}
	else if (StepY < 0) {
		Yaw = 180.0f;
	}

	// Repli : si aucune tuile n'est définie dans le Blueprint, on réutilise le mesh de la racine
	UStaticMesh* RootMeshFallback = nullptr;
	if (IsValid(PathMesh)) {
		RootMeshFallback = PathMesh->GetStaticMesh();
	}

	if (bStretchSingleMesh) {
		UStaticMesh* StretchedMesh = SingleMesh.Get();
		if (!StretchedMesh) {
			StretchedMesh = MiddleMesh.Get();
		}
		if (!StretchedMesh) {
			StretchedMesh = RootMeshFallback;
		}

		UStaticMeshComponent* StretchedTile = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		StretchedTile->SetupAttachment(GetRootComponent());
		StretchedTile->SetStaticMesh(StretchedMesh);
		StretchedTile->SetRelativeRotation(FRotator(0.0f, Yaw, 0.0f));
		StretchedTile->SetRelativeScale3D(FVector(1.0f, static_cast<float>(PathLength), 1.0f));
		StretchedTile->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		StretchedTile->SetCollisionResponseToAllChannels(ECR_Ignore);
		StretchedTile->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		StretchedTile->RegisterComponent();

		SegmentComponents.Add(StretchedTile);
		return;
	}

	for (int32 Index = 0; Index < PathLength; ++Index) {
		UStaticMesh* Preferred = nullptr;
		if (PathLength == 1) {
			Preferred = SingleMesh.Get();
		}
		else if (Index == 0) {
			Preferred = StartMesh.Get();
		}
		else if (Index == PathLength - 1) {
			Preferred = EndMesh.Get();
		}
		else {
			Preferred = MiddleMesh.Get();
		}

		UStaticMesh* TileMesh = Preferred;
		if (!TileMesh) {
			TileMesh = MiddleMesh.Get();
		}
		if (!TileMesh) {
			TileMesh = SingleMesh.Get();
		}
		if (!TileMesh) {
			TileMesh = RootMeshFallback;
		}

		UStaticMeshComponent* Tile = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Tile->SetupAttachment(GetRootComponent());

		// Tout est réglé AVANT RegisterComponent : un composant statique enregistré ne peut plus changer au runtime
		Tile->SetStaticMesh(TileMesh);
		const float Offset = (Index - (PathLength - 1) * 0.5f) * Spacing;
		Tile->SetRelativeLocation(FVector(StepX * Offset, StepY * Offset, 0.0f));
		Tile->SetRelativeRotation(FRotator(0.0f, Yaw, 0.0f));
		Tile->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Tile->SetCollisionResponseToAllChannels(ECR_Ignore);
		Tile->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Tile->RegisterComponent();

		SegmentComponents.Add(Tile);
	}
}

void AMainPath::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);

#if WITH_EDITOR
	// Les tuiles sont transitoires : on les régénère au chargement du niveau dans l'éditeur
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld() && SegmentComponents.Num() == 0 && FindGridManagerInEditor()) {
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
	// Chemin posé à la main depuis le Content Browser : longueur 1 à l'endroit du drop.
	// Les chemins créés par le GridManager (garde active) reçoivent leurs extrémités autrement.
	if (FindGridManagerInEditor() && !GridManager->bIsUpdatingLevel) {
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

// Chemin posé à la main : taille de base (une case) centré sur la case de grille la plus proche.
// Le yaw du chemin choisit l'axe : 0 = le long de Y, 90 = le long de X. Il s'étire ensuite jusqu'aux cellules.
void AMainPath::PlaceFromWorldLocation() {
	const float Spacing = GridManager->EspaceCells;
	const FVector LocalLocation = GridManager->GetActorTransform().InverseTransformPosition(GetActorLocation());
	const int32 SlotX = FMath::RoundToInt(LocalLocation.X / Spacing);
	const int32 SlotY = FMath::RoundToInt(LocalLocation.Y / Spacing);

	const FRotator LocalRotation = GridManager->GetActorTransform().InverseTransformRotation(GetActorQuat()).Rotator();
	const float NormalizedYaw = FMath::Abs(FRotator::NormalizeAxis(LocalRotation.Yaw));
	const bool bAlongX = (NormalizedYaw > 45.0f && NormalizedYaw < 135.0f);

	if (bAlongX) {
		ApplyEndpoints(FIntVector2(SlotX - 1, SlotY), FIntVector2(SlotX + 1, SlotY));
	}
	else {
		ApplyEndpoints(FIntVector2(SlotX, SlotY - 1), FIntVector2(SlotX, SlotY + 1));
	}
}

// Le gizmo déplace tout le chemin d'un nombre entier de cases ; une rotation de 90° change son axe
void AMainPath::PostEditMove(bool bFinished) {
	Super::PostEditMove(bFinished);

	if (!bFinished || !FindGridManagerInEditor() || GridManager->bIsUpdatingLevel) {
		return;
	}

	const float Spacing = GridManager->EspaceCells;
	const FVector LocalLocation = GridManager->GetActorTransform().InverseTransformPosition(GetActorLocation());
	const int32 ShiftX = FMath::RoundToInt(LocalLocation.X / Spacing - PathCoordinates.X);
	const int32 ShiftY = FMath::RoundToInt(LocalLocation.Y / Spacing - PathCoordinates.Y);

	FIntVector2 NewCellA(GridCellPositionA.X + ShiftX, GridCellPositionA.Y + ShiftY);
	FIntVector2 NewCellB(GridCellPositionB.X + ShiftX, GridCellPositionB.Y + ShiftY);

	const FRotator LocalRotation = GridManager->GetActorTransform().InverseTransformRotation(GetActorQuat()).Rotator();
	const float NormalizedYaw = FMath::Abs(FRotator::NormalizeAxis(LocalRotation.Yaw));
	const bool bRotatedQuarterTurn = (NormalizedYaw > 45.0f && NormalizedYaw < 135.0f);

	if (bRotatedQuarterTurn) {
		const float CenterX = (NewCellA.X + NewCellB.X) * 0.5f;
		const float CenterY = (NewCellA.Y + NewCellB.Y) * 0.5f;
		const float HalfDistance = (FMath::Abs(NewCellB.X - NewCellA.X) + FMath::Abs(NewCellB.Y - NewCellA.Y)) * 0.5f;

		if (NewCellA.X == NewCellB.X) {
			NewCellA = FIntVector2(FMath::RoundToInt(CenterX - HalfDistance), FMath::RoundToInt(CenterY));
			NewCellB = FIntVector2(FMath::RoundToInt(CenterX + HalfDistance), FMath::RoundToInt(CenterY));
		}
		else {
			NewCellA = FIntVector2(FMath::RoundToInt(CenterX), FMath::RoundToInt(CenterY - HalfDistance));
			NewCellB = FIntVector2(FMath::RoundToInt(CenterX), FMath::RoundToInt(CenterY + HalfDistance));
		}
	}

	ApplyEndpoints(NewCellA, NewCellB);
	RequestDeferredSync();
}

void AMainPath::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (!FindGridManagerInEditor() || GridManager->bIsUpdatingLevel) {
		return;
	}

	ApplyEndpoints(GridCellPositionA, GridCellPositionB);
	RequestDeferredSync();
}

void AMainPath::Destroyed() {
	UWorld* World = GetWorld();
	if (World && !World->IsGameWorld()) {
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
