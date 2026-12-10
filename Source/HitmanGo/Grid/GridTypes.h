#pragma once

#include "CoreMinimal.h"
#include "GridTypes.generated.h"

class AMainPath;

UENUM(BlueprintType)
enum class EGridDirection : uint8 {
	North UMETA(DisplayName = "Haut (Nord / +X)"),
	East  UMETA(DisplayName = "Droite (Est / +Y)"),
	South UMETA(DisplayName = "Bas (Sud / -X)"),
	West  UMETA(DisplayName = "Gauche (Ouest / -Y)")
};

// Segment droit entre deux cellules alignées (simple structure de calcul, rien n'est sauvegardé)
struct FPathSegment {
	FIntVector2 GridCellPositionA = FIntVector2(0, 0);
	FIntVector2 GridCellPositionB = FIntVector2(0, 1);
	TSubclassOf<AMainPath> SpecialPathClass = nullptr;

	// Exactement un axe change entre A et B
	bool IsValidSegment() const {
		return (GridCellPositionA.X == GridCellPositionB.X) != (GridCellPositionA.Y == GridCellPositionB.Y);
	}

	// Deux segments alignés qui partagent de la longueur (se toucher par une extrémité ou se croiser est autorisé)
	bool OverlapsWith(const FPathSegment& Other) const {
		auto RangesOverlap = [](int32 FirstStart, int32 FirstEnd, int32 SecondStart, int32 SecondEnd) {
			const int32 LowestEnd = FMath::Min(FMath::Max(FirstStart, FirstEnd), FMath::Max(SecondStart, SecondEnd));
			const int32 HighestStart = FMath::Max(FMath::Min(FirstStart, FirstEnd), FMath::Min(SecondStart, SecondEnd));
			return HighestStart < LowestEnd;
		};

		if (GridCellPositionA.X == GridCellPositionB.X && Other.GridCellPositionA.X == Other.GridCellPositionB.X && GridCellPositionA.X == Other.GridCellPositionA.X) {
			return RangesOverlap(GridCellPositionA.Y, GridCellPositionB.Y, Other.GridCellPositionA.Y, Other.GridCellPositionB.Y);
		}
		if (GridCellPositionA.Y == GridCellPositionB.Y && Other.GridCellPositionA.Y == Other.GridCellPositionB.Y && GridCellPositionA.Y == Other.GridCellPositionA.Y) {
			return RangesOverlap(GridCellPositionA.X, GridCellPositionB.X, Other.GridCellPositionA.X, Other.GridCellPositionB.X);
		}
		return false;
	}

	// Clé indépendante du sens A->B / B->A
	FString MakeKey() const {
		FIntVector2 LowerCell = GridCellPositionA;
		FIntVector2 UpperCell = GridCellPositionB;
		if (UpperCell.X < LowerCell.X || (UpperCell.X == LowerCell.X && UpperCell.Y < LowerCell.Y)) {
			Swap(LowerCell, UpperCell);
		}
		return FString::Printf(TEXT("%d,%d>%d,%d"), LowerCell.X, LowerCell.Y, UpperCell.X, UpperCell.Y);
	}
};
