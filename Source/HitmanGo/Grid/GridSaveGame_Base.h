#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Cells/OccupiableCell_Base.h"
#include "Path/GridPath_Base.h"
#include "Pawns/GridEntity_Base.h"
#include "GridSaveGame_Base.generated.h"

USTRUCT()
struct HITMANGO_API FGridCellSave_Base
{
	GENERATED_BODY()

	UPROPERTY()
	TSoftClassPtr<AOccupiableCell_Base> ActorClass;

	UPROPERTY()
	FIntPoint Cell = FIntPoint(0, 0);

	// Hauteur au-dessus de la grille
	UPROPERTY()
	float HeightAboveGrid = 0.f;
};

USTRUCT()
struct HITMANGO_API FGridPathSave_Base
{
	GENERATED_BODY()

	UPROPERTY()
	TSoftClassPtr<AGridPath_Base> ActorClass;

	// Les deux cellules reliees (A = coordonnee la plus petite)
	UPROPERTY()
	FIntPoint CellA = FIntPoint(0, 0);

	UPROPERTY()
	FIntPoint CellB = FIntPoint(0, 0);

	UPROPERTY()
	bool bIsPassable = true;

	UPROPERTY()
	EGridPathStretchAxis_Base StretchAxis = EGridPathStretchAxis_Base::MeshX;

	// Hauteur au-dessus de la grille
	UPROPERTY()
	float HeightAboveGrid = 0.f;
};

USTRUCT()
struct HITMANGO_API FGridEntitySave_Base
{
	GENERATED_BODY()

	UPROPERTY()
	TSoftClassPtr<AGridEntity_Base> ActorClass;

	UPROPERTY()
	FIntPoint Cell = FIntPoint(0, 0);

	// Hauteur au-dessus de la grille
	UPROPERTY()
	float HeightAboveGrid = 0.f;

	// Direction vers laquelle l'entite regarde (utile pour les pawns)
	UPROPERTY()
	EGridDirection_Base Direction = EGridDirection_Base::North;

	UPROPERTY()
	bool bIsPushable = true;

	UPROPERTY()
	bool bIsPullable = false;

	UPROPERTY()
	bool bIsSwapable = false;
};

// Photo complete de la grille : cellules, chemins et entites (dans l'ordre de leurs slots)
UCLASS()
class HITMANGO_API UGridSaveGame_Base : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Version = 5;

	UPROPERTY()
	float CellSizeX = 100.f;

	UPROPERTY()
	float CellSizeY = 100.f;

	UPROPERTY()
	TArray<FGridCellSave_Base> Cells;

	UPROPERTY()
	TArray<FGridPathSave_Base> Paths;

	// Ordre du tableau = ordre des occupants dans leur cellule (donc des slots)
	UPROPERTY()
	TArray<FGridEntitySave_Base> Entities;
};
