#include "TeleportCellComponent.h"
#include "GridManager.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Pawns/HugoPawn.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

ATeleportCell::ATeleportCell() {
	EntrySymbolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EntrySymbolMesh"));
	EntrySymbolMesh->SetupAttachment(GetRootComponent());
	EntrySymbolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntrySymbolMesh->SetUsingAbsoluteRotation(true);

	ArrivalSymbolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrivalSymbolMesh"));
	ArrivalSymbolMesh->SetupAttachment(GetRootComponent());
	ArrivalSymbolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ArrivalSymbolMesh->SetUsingAbsoluteLocation(true);
	ArrivalSymbolMesh->SetUsingAbsoluteRotation(true);
}

bool ATeleportCell::CanBeActivatedBy_Implementation(AMasterPawn* Pawn) {
	return (IsValid(Pawn) && IsValid(GridManager) && Pawn->IsA<APlayerPawn>());
}

void ATeleportCell::ExecuteCellLogic_Implementation(AMasterPawn* Pawn) {
	if (!IsValid(Pawn) || !IsValid(GridManager) || !IsValid(GridManager->ActiveHugoPawn)) {
		return;
	}

	AHugoPawn* Hugo = GridManager->ActiveHugoPawn;
	if (Hugo->bIsAttachedToTarget && TargetPosition != CellCoordinates) {
		Hugo->QueueTeleport(TargetPosition, true);
	}
	else if (!Hugo->bIsAttachedToTarget && Hugo->CurrentGridPosition == TargetPosition) {
		Hugo->QueueTeleport(CellCoordinates, false);
	}
}

void ATeleportCell::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);
	UpdateSymbols();
}

void ATeleportCell::BeginPlay() {
	Super::BeginPlay();
	UpdateSymbols();
}

FLinearColor ATeleportCell::GetPairColor() const {
	if (bUseCustomColor) {
		return CustomColor;
	}

	const uint32 Hash = HashCombine(GetTypeHash(TargetPosition.X * 73856093), GetTypeHash(TargetPosition.Y * 19349663));
	const uint8 Hue = static_cast<uint8>(Hash % 256);
	return FLinearColor::MakeFromHSV8(Hue, 200, 255);
}

void ATeleportCell::UpdateSymbols() {
	if (!IsValid(GridManager)) {
		GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
	}
	if (!IsValid(GridManager)) {
		return;
	}

	const FRotator GridRotation = GridManager->GetActorRotation();
	const FVector UpOffset = GridManager->GetActorUpVector() * SymbolZOffset + FVector(0, 0, 1);
	const FLinearColor PairColor = GetPairColor();

	if (IsValid(EntrySymbolMesh)) {
		EntrySymbolMesh->SetWorldLocationAndRotation(GridManager->GridToWorldLocation(CellCoordinates) + UpOffset, GridRotation);
		ApplySymbolColor(EntrySymbolMesh, PairColor);
	}

	if (IsValid(ArrivalSymbolMesh)) {
		const bool bHasArrival = (TargetPosition != CellCoordinates);
		ArrivalSymbolMesh->SetVisibility(bHasArrival);
		if (bHasArrival) {
			ArrivalSymbolMesh->SetWorldLocationAndRotation(GridManager->GridToWorldLocation(TargetPosition) + UpOffset, GridRotation);
			ApplySymbolColor(ArrivalSymbolMesh, PairColor);
		}
	}
}

void ATeleportCell::ApplySymbolColor(UStaticMeshComponent* SymbolMesh, const FLinearColor& Color) const {
	if (!IsValid(SymbolMesh) || !SymbolMesh->GetStaticMesh() || SymbolMesh->GetNumMaterials() == 0) {
		return;
	}

	if (UMaterialInstanceDynamic* Material = SymbolMesh->CreateDynamicMaterialInstance(0)) {
		Material->SetVectorParameterValue(SymbolColorParameter, Color);
	}
}
