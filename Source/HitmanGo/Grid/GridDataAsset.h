#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GridDataAsset.generated.h"

class AMainCell;
class AMainPath;
class AMasterPawn;
class APlayerPawn;
class AEnemyPawn;
class AHugoPawn;

UENUM(BlueprintType)
enum class EGridDirection : uint8 {
	North UMETA(DisplayName = "Haut (Nord / +X)"),
	East  UMETA(DisplayName = "Droite (Est / +Y)"),
	South UMETA(DisplayName = "Bas (Sud / -X)"),
	West  UMETA(DisplayName = "Gauche (Ouest / -Y)")
};

USTRUCT(BlueprintType)
struct FChemainStruct {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntVector2 GridCellPositionA = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntVector2 GridCellPositionB = FIntVector2(0, 0);

	// Classe du chemin (nullptr = utilise DefaultPathClass)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AMainPath> SpecialPathClass = nullptr;
};

USTRUCT(BlueprintType)
struct FPawnSpawnData {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AMasterPawn> EnemyPawnClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EGridDirection StartDirection = EGridDirection::North;
};

USTRUCT(BlueprintType)
struct FSpecialCellConfig {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AMainCell> CellClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FIntVector2 TargetPosition = FIntVector2(0, 0);
};

UCLASS(BlueprintType)
class HITMANGO_API UGridDataAsset : public UPrimaryDataAsset {
	GENERATED_BODY()

public:
	// Première catégorie visible : Blueprint héritant de AMainCell généré automatiquement aux extrémités des chemins
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "01 - Base Setup")
	TSubclassOf<AMainCell> DefaultCellClass;

	// Utilisé uniquement pour l'affichage debug des coordonnées (bLookCoords)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	FIntVector2 MapSize = FIntVector2(5, 5);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Player")
	TSubclassOf<AMasterPawn> PlayerClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Player")
	FIntVector2 PlayerStart = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Player")
	EGridDirection PlayerStartDirection = EGridDirection::North;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Data")
	TMap<FVector2D, FChemainStruct> listChemainData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Data")
	TMap<FIntVector2, FPawnSpawnData> listEnemiesStart;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Data")
	TMap<FIntVector2, FPawnSpawnData> listAlliersStart;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapParameters | Data")
	TMap<FIntVector2, FSpecialCellConfig> listSpecialCells;

	UFUNCTION(BlueprintCallable, Category = "Grid")
	FVector2D GetPathCoordsKey(FIntVector2 GridCellPositionA, FIntVector2 GridCellPositionB) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool IsEmpty() const;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category = "Path Tool")
	FIntVector2 PathStartCell = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, Category = "Path Tool")
	FIntVector2 PathEndCell = FIntVector2(0, 0);

	// Permet de choisir le type de chemin généré par le Path Tool (nullptr = AMainPath)
	UPROPERTY(EditAnywhere, Category = "Path Tool")
	TSubclassOf<AMainPath> PathToolClass = nullptr;
#endif

#if WITH_EDITOR
	UFUNCTION(CallInEditor, Category = "Path Tool")
	void GenerateEditorPath();

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	void RefreshConnectedGridManagers();
#endif
};