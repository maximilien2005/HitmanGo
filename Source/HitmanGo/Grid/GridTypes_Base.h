#pragma once

#include "CoreMinimal.h"
#include "GridTypes_Base.generated.h"

class AGridEntity_Base;
class AGridPath_Base;
class AOccupiableCell_Base;

// Nord = +X, Est = +Y, Sud = -X, Ouest = -Y (coordonnees de cellule)
UENUM(BlueprintType)
enum class EGridDirection_Base : uint8
{
	North,
	East,
	South,
	West
};

// Camp d'une entite : decide qui la controle (le joueur, ou une IA) et quand elle joue
UENUM(BlueprintType)
enum class EGridPawnTeam_Base : uint8
{
	Neutral UMETA(DisplayName = "Neutral (decor, aucun controleur)"),
	Player UMETA(DisplayName = "Player"),
	Ally   UMETA(DisplayName = "Ally"),
	Enemy  UMETA(DisplayName = "Enemy")
};

// Phase du tour, geree par UGridSubsystem_Base
UENUM(BlueprintType)
enum class EGridTurnPhase_Base : uint8
{
	WaitingForPlayer UMETA(DisplayName = "Waiting for player"),
	PlayerAndAlliesMoving UMETA(DisplayName = "Player and allies moving"),
	EnemiesMoving UMETA(DisplayName = "Enemies moving"),
	GameOver UMETA(DisplayName = "Game over")
};

// Axe du Mesh qui s'etire le long du chemin (depend de l'orientation du modele 3D)
UENUM(BlueprintType)
enum class EGridPathStretchAxis_Base : uint8
{
	MeshX UMETA(DisplayName = "X du mesh"),
	MeshY UMETA(DisplayName = "Y du mesh")
};

namespace GridDirectionHelpers
{
	inline FIntPoint ToOffset(const EGridDirection_Base Direction)
	{
		switch (Direction)
		{
		case EGridDirection_Base::North: return FIntPoint(1, 0);
		case EGridDirection_Base::East:  return FIntPoint(0, 1);
		case EGridDirection_Base::South: return FIntPoint(-1, 0);
		default:                         return FIntPoint(0, -1);
		}
	}

	inline EGridDirection_Base Opposite(const EGridDirection_Base Direction)
	{
		switch (Direction)
		{
		case EGridDirection_Base::North: return EGridDirection_Base::South;
		case EGridDirection_Base::East:  return EGridDirection_Base::West;
		case EGridDirection_Base::South: return EGridDirection_Base::North;
		default:                         return EGridDirection_Base::East;
		}
	}

	// Renvoie false si l'offset n'est pas un pas unitaire sur un axe
	inline bool FromOffset(const FIntPoint& Offset, EGridDirection_Base& OutDirection)
	{
		if (Offset == FIntPoint(1, 0))  { OutDirection = EGridDirection_Base::North; return true; }
		if (Offset == FIntPoint(0, 1))  { OutDirection = EGridDirection_Base::East;  return true; }
		if (Offset == FIntPoint(-1, 0)) { OutDirection = EGridDirection_Base::South; return true; }
		if (Offset == FIntPoint(0, -1)) { OutDirection = EGridDirection_Base::West;  return true; }
		return false;
	}
}

USTRUCT()
struct HITMANGO_API FGridCell_Base
{
	GENERATED_BODY()

	// L'acteur cellule pose dans le niveau
	UPROPERTY()
	TObjectPtr<AOccupiableCell_Base> CellActor = nullptr;

	// Plusieurs entites peuvent partager la meme cellule (l'ordre = ordre d'arrivee = ordre des slots)
	UPROPERTY()
	TArray<TObjectPtr<AGridEntity_Base>> Occupants;

	// Le chemin qui part de cette cellule dans chaque direction (rempli au BeginPlay)
	UPROPERTY()
	TMap<EGridDirection_Base, TObjectPtr<AGridPath_Base>> Links;
};
