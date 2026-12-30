#include "GM_PlagueTaleGo.h"
#include "Pawns/MasterPawn.h"
#include "Pawns/PlayerPawn.h"
#include "Pawns/EnemyPawn.h"
#include "Pawns/HugoPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Grid/GridManager.h"
#include "GS_PlagueTaleGo.h"
#include "GameFramework/PlayerController.h"
#include "ActionSubsystem.h"

AGM_PlagueTaleGo::AGM_PlagueTaleGo() {
	DeathFocus.DistanceRatio = 0.5f;
	DeathFocus.HoldTime = 1.5f;
	DeathFocus.TimeDilation = 0.3f;
}

void AGM_PlagueTaleGo::PossessPlayerPawn(AMasterPawn* PlayerPawn) {
	if (!ensure(IsValid(PlayerPawn))) {
		return;
	}

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!ensure(IsValid(PlayerController))) {
		return;
	}

	PlayerController->Possess(PlayerPawn);
}

void AGM_PlagueTaleGo::StartPlayerMovement(AMasterPawn* MovingPawn) {
	if (!ensure(IsValid(PlagueGoGameState)) || !ensure(IsValid(MovingPawn))) {
		return;
	}

	if (PlagueGoGameState->CurrentGamePhase != EGamePhase::PlayerTurn) {
		return;
	}

	WaitForActions();
}

void AGM_PlagueTaleGo::OnPlayerMoveFinished() {
	if (!ensure(IsValid(PlagueGoGameState)) || !ensure(IsValid(GridManager))) {
		return;
	}

	if (PlagueGoGameState->CurrentGamePhase == EGamePhase::PlayerTurn) {
		if (IsPawnOnEnemyCell(GridManager->ActivePlayerPawn)) {
			HandleDefeat(GridManager->ActivePlayerPawn);
			return;
		}
		PlagueGoGameState->SetNewGamePhase(EGamePhase::HugoTurn);
		RunHugoTurn();
	}
}

void AGM_PlagueTaleGo::OnExitReached(AActor* Actor) {
	if (!IsValid(Actor) || !ensure(IsValid(GridManager)) || !ensure(IsValid(PlagueGoGameState))) {
		return;
	}

	AMasterPawn* AllyPawn = Cast<AMasterPawn>(Actor);
	if (IsValid(AllyPawn) && AllyPawn == GridManager->ActivePlayerPawn) {
		bExitReached = true;
	}
}

void AGM_PlagueTaleGo::HandleVictory() {
	UE_LOG(LogTemp, Warning, TEXT("Exit reached ! You win !"));
	OnLevelCompleted();

	const int32 CurrentIndex = FindCurrentLevelIndex();
	if (CurrentIndex == INDEX_NONE) {
		RestartCurrentLevel();
		return;
	}

	OpenSequenceLevel((CurrentIndex + 1) % LevelSequence.Num());
}

void AGM_PlagueTaleGo::RestartCurrentLevel() {
	StopGame();
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void AGM_PlagueTaleGo::RestartFromFirstLevel() {
	if (LevelSequence.Num() == 0) {
		RestartCurrentLevel();
		return;
	}
	OpenSequenceLevel(0);
}

void AGM_PlagueTaleGo::StopGame() {
	GetWorld()->GetSubsystem<UActionSubsystem>()->Reset();
	if (IsValid(PlagueGoGameState)) {
		PlagueGoGameState->SetNewGamePhase(EGamePhase::GameOver);
	}
}

int32 AGM_PlagueTaleGo::FindCurrentLevelIndex() const {
	const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	for (int32 Index = 0; Index < LevelSequence.Num(); ++Index) {
		if (!LevelSequence[Index].IsNull() && LevelSequence[Index].GetAssetName() == CurrentLevelName) {
			return Index;
		}
	}
	return INDEX_NONE;
}

void AGM_PlagueTaleGo::OpenSequenceLevel(int32 LevelIndex) {
	if (!LevelSequence.IsValidIndex(LevelIndex) || LevelSequence[LevelIndex].IsNull()) {
		RestartCurrentLevel();
		return;
	}

	StopGame();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, LevelSequence[LevelIndex]);
}

void AGM_PlagueTaleGo::BeginPlay() {
	Super::BeginPlay();

	GridManager = Cast<AGridManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AGridManager::StaticClass()));
	if (!ensure(IsValid(GridManager))) {
		return;
	}

	if (IsValid(PlagueGoGameState)) {
		PlagueGoGameState->SetNewGamePhase(EGamePhase::PlayerTurn);
		GridManager->ShowCellHighlights(GridManager->GetConnectedCells(GridManager->ActivePlayerPawn->CurrentGridPosition, GridManager->ActivePlayerPawn));
	}
}

void AGM_PlagueTaleGo::InitGameState() {
	Super::InitGameState();
	PlagueGoGameState = GetGameState<AGS_PlagueTaleGo>();
	if (ensure(IsValid(PlagueGoGameState))) {
		PlagueGoGameState->CurrentGamePhase = EGamePhase::PlayerTurn;
	}
}

void AGM_PlagueTaleGo::GameOver() {
	RestartCurrentLevel();
}

void AGM_PlagueTaleGo::ResolvePhaseAfterAllMovesFinished() {
	if (!ensure(IsValid(PlagueGoGameState)) || !ensure(IsValid(GridManager))) {
		return;
	}

	if (bExitReached) {
		HandleVictory();
		return;
	}

	if (PlagueGoGameState->CurrentGamePhase == EGamePhase::PlayerTurn) {
		OnPlayerMoveFinished();
	}
	else if (PlagueGoGameState->CurrentGamePhase == EGamePhase::HugoTurn) {
		OnHugoMoveFinished();
	}
	else if (PlagueGoGameState->CurrentGamePhase == EGamePhase::EnemiesTurn) {
		OnEnemiesMoveFinished();
	}
}

void AGM_PlagueTaleGo::WaitForActions() {
	GetWorld()->GetSubsystem<UActionSubsystem>()->WaitForIdle(
		FSimpleDelegate::CreateUObject(this, &AGM_PlagueTaleGo::ResolvePhaseAfterAllMovesFinished));
}

void AGM_PlagueTaleGo::RunEnemiesTurn() {
	if (!ensure(IsValid(GridManager))) {
		return;
	}

	for (AMasterPawn* Enemy : GridManager->ActiveEnemies) {
		if (IsValid(Enemy)) {
			Enemy->ExecutePawnTurn();
		}
	}

	WaitForActions();
}

void AGM_PlagueTaleGo::OnEnemiesMoveFinished() {
	if (!ensure(IsValid(PlagueGoGameState)) || !ensure(IsValid(GridManager))) {
		return;
	}

	if (PlagueGoGameState->CurrentGamePhase == EGamePhase::EnemiesTurn) {
		if (IsPawnOnEnemyCell(GridManager->ActivePlayerPawn)) {
			HandleDefeat(GridManager->ActivePlayerPawn);
			return;
		}
		if (IsPawnOnEnemyCell(GridManager->ActiveHugoPawn)) {
			HandleDefeat(GridManager->ActiveHugoPawn);
			return;
		}
		GridManager->ShowCellHighlights(GridManager->GetConnectedCells(GridManager->ActivePlayerPawn->CurrentGridPosition, GridManager->ActivePlayerPawn));
		PlagueGoGameState->SetNewGamePhase(EGamePhase::PlayerTurn);
	}
}

void AGM_PlagueTaleGo::RunHugoTurn() {
	if (!ensure(IsValid(GridManager))) {
		OnHugoMoveFinished();
		return;
	}

	if (IsValid(GridManager->ActiveHugoPawn)) {
		GridManager->ActiveHugoPawn->ExecutePawnTurn();
	}

	WaitForActions();
}

void AGM_PlagueTaleGo::OnHugoMoveFinished() {
	if (!ensure(IsValid(PlagueGoGameState)) || !ensure(IsValid(GridManager))) {
		return;
	}

	if (PlagueGoGameState->CurrentGamePhase == EGamePhase::HugoTurn) {
		if (IsPawnOnEnemyCell(GridManager->ActiveHugoPawn)) {
			HandleDefeat(GridManager->ActiveHugoPawn);
			return;
		}
		PlagueGoGameState->SetNewGamePhase(EGamePhase::EnemiesTurn);
		RunEnemiesTurn();
	}
}

void AGM_PlagueTaleGo::HandleDefeat(AMasterPawn* DefeatedPawn) {
	if (!ensure(IsValid(DefeatedPawn))) {
		return;
	}
	UE_LOG(LogTemp, Warning, TEXT("%s has been caught ! Game Over."), *DefeatedPawn->GetName());

	if (IsValid(PlagueGoGameState)) {
		PlagueGoGameState->SetNewGamePhase(EGamePhase::GameOver);
	}
	DefeatedPawn->OnKilled();
	GetWorld()->GetSubsystem<UCameraFocusSubsystem>()->FocusOn(DefeatedPawn, DeathFocus);

	// Le niveau redémarre quand la mise en scène est terminée
	GetWorld()->GetSubsystem<UActionSubsystem>()->WaitForIdle(FSimpleDelegate::CreateUObject(this, &AGM_PlagueTaleGo::GameOver));
}

bool AGM_PlagueTaleGo::IsPawnCaughtBy(const AMasterPawn* FriendlyPawn, const AMasterPawn* EnemyPawn) const {
	if (!IsValid(FriendlyPawn) || !IsValid(EnemyPawn)) {
		return false;
	}
	return (FriendlyPawn->CurrentGridPosition == EnemyPawn->CurrentGridPosition);
}

bool AGM_PlagueTaleGo::IsPawnOnEnemyCell(const AMasterPawn* PawnToCheck) const {
	if (!IsValid(PawnToCheck) || !IsValid(GridManager)) {
		return false;
	}
	for (AMasterPawn* Enemy : GridManager->ActiveEnemies) {
		if (IsPawnCaughtBy(PawnToCheck, Enemy)) {
			return true;
		}
	}
	return false;
}