#pragma once

#include "CoreMinimal.h"
#include "Pawns/GridEntity_Base.h"
#include "HugoPawn_Base.generated.h"

// Pion special (Hugo) :
// - Reste totalement immobile et ne tourne pas s'il est separe de sa cible.
// - S'attache automatiquement des qu'ils partagent la meme case, et suit ses deplacements et rotations.
UCLASS()
class HITMANGO_API AHugoPawn_Base : public AGridEntity_Base
{
	GENERATED_BODY()

public:
	AHugoPawn_Base();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hugo")
	TObjectPtr<AGridEntity_Base> LinkedTargetPawn = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hugo")
	bool bIsAttachedToTarget = false;

	UFUNCTION(BlueprintCallable, Category = "Hugo")
	void SetLinkedTarget(AGridEntity_Base* NewTarget);

	virtual void InitializePawnOnGrid(FIntPoint StartPosition, EGridDirection_Base StartDirection) override;
	virtual void ExecutePawnTurn() override;
	virtual void SetFacingDirection(EGridDirection_Base NewDirection) override;
	virtual bool MoveToCell(FIntPoint TargetCellCoordinates) override;
	virtual void TeleportToCell(FIntPoint TargetCellCoordinates, bool bTriggerDestinationCell = false) override;

protected:
	void RefreshAttachmentState(bool bSnapOffset);

	UFUNCTION()
	void HandleTargetMoved(AGridEntity_Base* MovedTarget, FIntPoint NewTargetCoordinates);

	UFUNCTION()
	void HandleTargetRotated(AGridEntity_Base* RotatedTarget, EGridDirection_Base NewTargetDirection);
};
