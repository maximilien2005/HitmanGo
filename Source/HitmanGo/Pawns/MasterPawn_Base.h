#pragma once

#include "CoreMinimal.h"
#include "MasterPawn_Base.generated.h"

/*
class AGrid_Base;
class AMasterPawn_Base;
class UGridSubsystem_Base;
class USkeletalMeshComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGridPawnMovementFinished, AMasterPawn_Base*, FinishedPawn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGridPawnMovedToCell, AMasterPawn_Base*, MovedPawn, FIntPoint, NewCellCoordinates);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGridPawnRotated, AMasterPawn_Base*, RotatedPawn, EGridDirection_Base, NewDirection);


// Pion de base : se deplace de cellule en cellule en suivant les chemins.
// Son camp (PawnTeam) decide de son controleur : voir UGridSubsystem_Base::AssignControllers.
UCLASS(Abstract)
class HITMANGO_API AMasterPawn_Base : public AGridEntity_Base
{
	GENERATED_BODY()

public:
	AMasterPawn_Base();

	virtual void SetGridTargetLocation(const FVector& TargetLocation, bool bSnapImmediately) override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> CharacterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnGridPawnMovementFinished OnMovementFinished;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnGridPawnMovedToCell OnPawnMovedToCell;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnGridPawnRotated OnPawnRotated;

	// Player : controle par le joueur (un seul par niveau) / Ally et Enemy : controles par une IA
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Team")
	EGridPawnTeam_Base PawnTeam = EGridPawnTeam_Base::Enemy;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid | Movement")
	bool bIsMovingSmoothly = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Movement", meta = (ClampMin = "10.0"))
	float MoveSpeed = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Movement", meta = (ClampMin = "10.0"))
	float RotationSpeed = 540.0f;

	// Cellule actuelle (renseignee au lancement du jeu, puis a chaque deplacement)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Grid")
	FIntPoint CurrentGridPosition = FIntPoint(0, 0);

	// Direction de depart (en jeu : direction actuelle). Se regle aussi en tournant le pion dans le niveau.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Direction")
	EGridDirection_Base CurrentDirection = EGridDirection_Base::North;

	// Appelee par UGridSubsystem_Base au lancement : cellule et direction de depart
	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual void InitializePawnOnGrid(FIntPoint StartPosition, EGridDirection_Base StartDirection);

	// Le tour du pion (appele par son controleur) : ne fait rien par defaut
	UFUNCTION(BlueprintCallable, Category = "Grid | Turn")
	virtual void ExecutePawnTurn();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid")
	bool CanMoveToCell(FIntPoint TargetCellCoordinates) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Grid | Direction")
	bool CanMoveInDirection(EGridDirection_Base Direction, FIntPoint& OutTargetCellCoordinates) const;

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	virtual void SetFacingDirection(EGridDirection_Base NewDirection);

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	void TurnAround();

	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual bool MoveToCell(FIntPoint TargetCellCoordinates);

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	virtual bool MoveInDirection(EGridDirection_Base Direction, bool bTurnAroundAtDeadEnd = true);

	UFUNCTION(BlueprintCallable, Category = "Grid | Direction")
	virtual bool StepForwardPatrol();

	UFUNCTION(BlueprintCallable, Category = "Grid")
	virtual void TeleportToCell(FIntPoint TargetCellCoordinates, bool bTriggerDestinationCell = false);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grid | Visuals")
	void OnDuoModeChanged(bool bHasHugoPartner);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UGridSubsystem_Base* GetGridSubsystem() const;
	AGrid_Base* GetGrid() const;

	void FinishSmoothMovement();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FVector TargetWorldLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FRotator TargetWorldRotation = FRotator::ZeroRotator;

#if WITH_EDITOR
	// Un seul pion Player par niveau : les autres passent en Enemy
	void EnsureUniquePlayerTeam();
#endif
};
*/