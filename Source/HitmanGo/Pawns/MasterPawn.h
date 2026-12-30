#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Grid/GridTypes.h"
#include "MasterPawn.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class AGridManager;
class AMasterPawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPawnMovementFinished, AMasterPawn*, FinishedPawn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPawnMovedToCell, AMasterPawn*, MovedPawn, FIntVector2, NewCellCoords);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPawnTeleported, AMasterPawn*, TeleportedPawn, FIntVector2, NewCellCoords);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPawnRotated, AMasterPawn*, RotatedPawn, EGridDirection, NewDirection);

UENUM(BlueprintType)
enum class EPawnTeam : uint8 {
	Player UMETA(DisplayName = "Player"),
	Ally   UMETA(DisplayName = "Ally"),
	Enemy  UMETA(DisplayName = "Enemy")
};

UCLASS(Abstract)
class HITMANGO_API AMasterPawn : public APawn {
	GENERATED_BODY()

public:
	AMasterPawn();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostActorCreated() override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PawnStaticMesh;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* CharacterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* BaseMesh;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FVector TargetWorldLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FRotator TargetWorldRotation = FRotator::ZeroRotator;

	void UpdateVisualTarget(const FVector& CellOffset, bool bSnapImmediately);
	void StartSmoothMovement();
	void TickTeleport(float DeltaSeconds);

	FVector TeleportStart = FVector::ZeroVector;
	float TeleportTime = 0.0f;
	bool bIsTeleporting = false;
	bool bPendingFromTeleport = false;
	void FinishSmoothMovement();
	void TriggerPendingCell();

	// La case d'arrivée ne s'active qu'à la fin de la marche
	bool bPendingCellTrigger = false;

	// Durée de la descente, puis de la montée
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid | Teleport", meta = (ClampMin = "0.01"))
	float TeleportHalfDuration = 0.4f;

	// Doit dépasser la hauteur du pion
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid | Teleport", meta = (ClampMin = "0.0"))
	float TeleportDepth = 150.0f;

public:
	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnPawnMovementFinished OnMovementFinished;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnPawnMovedToCell OnPawnMovedToCell;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnPawnTeleported OnPawnTeleported;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnPawnRotated OnPawnRotated;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Team")
	EPawnTeam PawnTeam = EPawnTeam::Enemy;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid | Movement")
	bool bIsMovingSmoothly = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Layout", meta = (ClampMin = "1.0"))
	float PawnRadius = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Movement", meta = (ClampMin = "10.0"))
	float MoveSpeed = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Movement", meta = (ClampMin = "10.0"))
	float RotationSpeed = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid")
	FIntVector2 CurrentGridPosition = FIntVector2(0, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Direction")
	EGridDirection CurrentDirection = EGridDirection::North;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	AGridManager* GridManager = nullptr;



#if WITH_EDITOR
	void SnapToNearestGridCellInEditor();
#endif

	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual void InitializePawnOnGrid(FIntVector2 StartPosition, EGridDirection StartDirection, AGridManager* Manager);

	UFUNCTION(BlueprintCallable, Category = "Grid | Turn")
	virtual void ExecutePawnTurn();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool CanMoveToCell(FIntVector2 TargetCellCoords) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	bool CanMoveInDirection(EGridDirection Direction, FIntVector2& OutTargetCell) const;

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	virtual void SetFacingDirection(EGridDirection NewDirection);

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	void TurnAround();

	// Regard purement visuel vers une direction (alliés seulement), même si Hugo n'est pas lié
	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	void LookTowards(EGridDirection Direction);

	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual bool MoveToCell(FIntVector2 TargetCellCoords);

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	virtual bool MoveInDirection(EGridDirection Direction, bool bTurnAroundAtDeadEnd = true);

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	virtual bool StepForwardPatrol();

	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual void TeleportToCell(FIntVector2 TargetCellCoords, bool bTriggerDestinationCell = false);

	UFUNCTION(BlueprintCallable, Category = "Grid | Layout")
	void ApplyCellSlotOffset(const FVector& LocalSlotOffset, bool bSnapImmediately = false);

	// Vrai pendant que la case d'arrivée d'une téléportation s'active
	bool bArrivingByTeleport = false;

	// Le Blueprint joue ici l'animation de mort
	UFUNCTION(BlueprintImplementableEvent, Category = "Grid | Visuals")
	void OnKilled();

	UFUNCTION(BlueprintImplementableEvent, Category = "Grid | Visuals")
	void OnDuoModeChanged(bool bHasHugoPartner);
};