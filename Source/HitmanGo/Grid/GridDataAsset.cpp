#include "GridDataAsset.h"
#include "GridManager.h"
#include "Pawns/MasterPawn.h"
#include "UObject/UObjectIterator.h"

FVector2D UGridDataAsset::GetPathCoordsKey(FIntVector2 GridCellPositionA, FIntVector2 GridCellPositionB) const {
	return FVector2D(
		(GridCellPositionA.X + GridCellPositionB.X) / 2.0f,
		(GridCellPositionA.Y + GridCellPositionB.Y) / 2.0f
	);
}

bool UGridDataAsset::IsEmpty() const {
	return PlayerClass == nullptr
		&& listChemainData.Num() == 0
		&& listEnemiesStart.Num() == 0
		&& listAlliersStart.Num() == 0
		&& listSpecialCells.Num() == 0;
}

#if WITH_EDITOR
void UGridDataAsset::GenerateEditorPath() {
	FIntVector2 CurrentCell = PathStartCell;
	while (CurrentCell != PathEndCell) {
		FIntVector2 NextCell = CurrentCell;
		if (CurrentCell.X < PathEndCell.X) NextCell.X++;
		else if (CurrentCell.X > PathEndCell.X) NextCell.X--;
		else if (CurrentCell.Y < PathEndCell.Y) NextCell.Y++;
		else if (CurrentCell.Y > PathEndCell.Y) NextCell.Y--;

		FChemainStruct NewPath;
		NewPath.GridCellPositionA = CurrentCell;
		NewPath.GridCellPositionB = NextCell;
		NewPath.SpecialPathClass = PathToolClass;

		FVector2D PathKey = GetPathCoordsKey(CurrentCell, NextCell);
		listChemainData.Add(PathKey, NewPath);

		CurrentCell = NextCell;
	}

	MarkPackageDirty();
	RefreshConnectedGridManagers();
}

void UGridDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) {
	Super::PostEditChangeProperty(PropertyChangedEvent);

	TMap<FVector2D, FChemainStruct> CorrectedPathMap;
	for (const TPair<FVector2D, FChemainStruct>& ChainDataPair : listChemainData) {
		FVector2D CorrectKey = GetPathCoordsKey(ChainDataPair.Value.GridCellPositionA, ChainDataPair.Value.GridCellPositionB);
		CorrectedPathMap.Add(CorrectKey, ChainDataPair.Value);
	}
	listChemainData = CorrectedPathMap;

	// Supprime automatiquement les cases spéciales non reliées à un chemin
	TSet<FIntVector2> ConnectedCells;
	for (const TPair<FVector2D, FChemainStruct>& ChainDataPair : listChemainData) {
		ConnectedCells.Add(ChainDataPair.Value.GridCellPositionA);
		ConnectedCells.Add(ChainDataPair.Value.GridCellPositionB);
	}

	TArray<FIntVector2> DisconnectedSpecialCells;
	for (const TPair<FIntVector2, FSpecialCellConfig>& CellPair : listSpecialCells) {
		if (!ConnectedCells.Contains(CellPair.Key)) {
			DisconnectedSpecialCells.Add(CellPair.Key);
		}
	}
	for (const FIntVector2& KeyToRemove : DisconnectedSpecialCells) {
		listSpecialCells.Remove(KeyToRemove);
	}

	RefreshConnectedGridManagers();
}

void UGridDataAsset::RefreshConnectedGridManagers() {
	for (TObjectIterator<AGridManager> It; It; ++It) {
		AGridManager* Grid = *It;
		if (IsValid(Grid) && !Grid->IsTemplate() && Grid->GridData == this) {
			Grid->ApplyGridDataToLevel();
		}
	}
}
#endif