#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GM_PlagueTaleGo.generated.h"

class AMasterPawn;
class AGridManager;
class AGS_PlagueTaleGo;

UCLASS()
class HITMANGO_API AGM_PlagueTaleGo : public AGameModeBase
{
	GENERATED_BODY()

public:
	void PossessPlayerPawn(AMasterPawn* PlayerPawn);

	UFUNCTION(BlueprintCallable, Category = "Turn Management")
	void StartPlayerMovement(AMasterPawn* MovingPawn);

	UFUNCTION(BlueprintCallable, Category = "Turn Management")
	void OnPlayerMoveFinished();

	UFUNCTION(BlueprintCallable, Category = "Turn Management")
	void OnExitReached(AActor* Actor);

	// Événement déclenché en Blueprint lorsque le niveau est réussi (écran de victoire / niveau suivant)
	UFUNCTION(BlueprintImplementableEvent, Category = "Turn Management")
	void OnLevelCompleted();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Levels")
	TArray<TSoftObjectPtr<UWorld>> LevelSequence;

	UFUNCTION(BlueprintCallable, Category = "Levels")
	void RestartCurrentLevel();

	UFUNCTION(BlueprintCallable, Category = "Levels")
	void RestartFromFirstLevel();

protected:
	virtual void BeginPlay() override;

private:
	virtual void InitGameState() override;
	void GameOver();
	void HandleVictory();
	void StopGame();
	int32 FindCurrentLevelIndex() const;
	void OpenSequenceLevel(int32 LevelIndex);

	void RegisterMovingPawns(const TArray<AMasterPawn*>& PawnsToTrack);
	void ClearMovingPawnsTracking();

	UFUNCTION()
	void HandleTrackedPawnMovementFinished(AMasterPawn* FinishedPawn);

	void ResolvePhaseAfterAllMovesFinished();

	void RunEnemiesTurn();
	void OnEnemiesMoveFinished();

	void RunHugoTurn();
	void OnHugoMoveFinished();

	void HandleDefeat(AMasterPawn* DefeatedPawn);
	bool IsPawnCaughtBy(const AMasterPawn* FriendlyPawn, const AMasterPawn* EnemyPawn) const;
	bool IsPawnOnEnemyCell(const AMasterPawn* FriendlyPawn) const;

	UPROPERTY(Transient)
	AGridManager* GridManager = nullptr;

	UPROPERTY(Transient)
	AGS_PlagueTaleGo* PlagueGoGameState = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AMasterPawn>> TrackedMovingPawns;

	bool bExitReached = false;
};