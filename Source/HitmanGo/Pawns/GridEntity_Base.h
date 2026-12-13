#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Grid/GridTypes_Base.h"
#include "GridEntity_Base.generated.h"

class AGrid_Base;
class AGridEntity_Base;
class UGridSubsystem_Base;
class USkeletalMeshComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGridPawnMovementFinished, AGridEntity_Base*, FinishedPawn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGridPawnMovedToCell, AGridEntity_Base*, MovedPawn, FIntPoint, NewCellCoordinates);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGridPawnRotated, AGridEntity_Base*, RotatedPawn, EGridDirection_Base, NewDirection);

// Tout ce qui occupe une cellule : decor (caisse...) ou pion (joueur, allie, ennemi).
// Son camp (PawnTeam) decide de son controleur : voir UGridSubsystem_Base::AssignControllers.
// Neutral = decor sans controleur ; Player / Ally / Enemy = pions qui se deplacent de cellule en cellule.
UCLASS()
class HITMANGO_API AGridEntity_Base : public APawn
{
	GENERATED_BODY()

public:
	AGridEntity_Base();

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	bool IsPushable() const { return bIsPushable; }
	bool IsPullable() const { return bIsPullable; }
	bool IsSwapable() const { return bIsSwapable; }

	void SetGridFlags(const bool bPushable, const bool bPullable, const bool bSwapable)
	{
		bIsPushable = bPushable;
		bIsPullable = bPullable;
		bIsSwapable = bSwapable;
	}

	// Place l'entite a sa position cible dans la cellule (en glissant, ou directement si bSnapImmediately)
	virtual void SetGridTargetLocation(const FVector& TargetLocation, bool bSnapImmediately);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> CharacterMesh;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnGridPawnMovementFinished OnMovementFinished;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnGridPawnMovedToCell OnPawnMovedToCell;

	UPROPERTY(BlueprintAssignable, Category = "Grid | Movement")
	FOnGridPawnRotated OnPawnRotated;

	// Neutral : decor / Player : controle par le joueur (un seul par niveau) / Ally et Enemy : controles par une IA
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Team")
	EGridPawnTeam_Base PawnTeam = EGridPawnTeam_Base::Neutral;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid | Movement")
	bool bIsMovingSmoothly = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Movement", meta = (ClampMin = "10.0"))
	float MoveSpeed = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grid | Movement", meta = (ClampMin = "10.0"))
	float RotationSpeed = 540.0f;

	// Cellule actuelle (renseignee au lancement du jeu pour les pions, puis a chaque deplacement)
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

	// A appeler dans le constructeur des pions (Player, Ally, Enemy) : pas de cube placeholder, pas poussable
	void ConfigureAsPawn();

	UGridSubsystem_Base* GetGridSubsystem() const;
	AGrid_Base* GetGrid() const;

	void FinishSmoothMovement();

	UPROPERTY(VisibleAnywhere, Category = "Grid")
	TObjectPtr<USceneComponent> Root;

	// Visuel statique (cube placeholder pour un decor ; socle pour un pion)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grid")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Grid")
	bool bIsPushable = true;

	UPROPERTY(EditAnywhere, Category = "Grid")
	bool bIsPullable = false;

	UPROPERTY(EditAnywhere, Category = "Grid")
	bool bIsSwapable = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FVector TargetWorldLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	FRotator TargetWorldRotation = FRotator::ZeroRotator;

#if WITH_EDITOR
	// Un seul pion Player par niveau : les autres passent en Enemy
	void EnsureUniquePlayerTeam();
#endif
};
