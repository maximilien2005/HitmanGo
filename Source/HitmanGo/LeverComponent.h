#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Pawns/MasterPawn.h"
#include "LeverComponent.generated.h"

class ADoorPath;
class AMainCell;
class AMasterPawn;

UCLASS(ClassGroup = (Grid), meta = (BlueprintSpawnableComponent))
class HITMANGO_API ULeverComponent : public UActorComponent {
	GENERATED_BODY()

public:
	ULeverComponent();

	// Pions précis du niveau qui peuvent activer le levier
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Lever")
	TArray<TObjectPtr<AMasterPawn>> AcceptedPawns;

	// Équipes qui peuvent activer le levier
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lever")
	TArray<EPawnTeam> AcceptedTeams;

	UFUNCTION(BlueprintPure, Category = "Lever")
	bool CanBeActivatedBy(AMasterPawn* Pawn) const;

	UFUNCTION(BlueprintCallable, Category = "Lever")
	void ActivateLever(AMasterPawn* Pawn);

private:
	AMainCell* GetOwningCell() const;
	void CollectLinkedDoors();
	ADoorPath* OpenLinkedDoors();

	UPROPERTY(VisibleAnywhere, Transient, Category = "Lever")
	TArray<TObjectPtr<ADoorPath>> LinkedDoors;

	bool bDoorsCollected = false;
};
