#pragma once

#include "CoreMinimal.h"
#include "MainCellComponent.h"
#include "TeleportCellComponent.generated.h"

class UStaticMeshComponent;

UCLASS()
class HITMANGO_API ATeleportCell : public AMainCell {
	GENERATED_BODY()

public:
	ATeleportCell();

	virtual bool CanBeActivatedBy_Implementation(AMasterPawn* Pawn) override;
	virtual void ExecuteCellLogic_Implementation(AMasterPawn* Pawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> EntrySymbolMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ArrivalSymbolMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport | Visual")
	float SymbolZOffset = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport | Visual")
	FName SymbolColorParameter = TEXT("Color");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport | Visual")
	bool bUseCustomColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teleport | Visual", meta = (EditCondition = "bUseCustomColor"))
	FLinearColor CustomColor = FLinearColor::White;

	UFUNCTION(BlueprintPure, Category = "Teleport | Visual")
	FLinearColor GetPairColor() const;

	UFUNCTION(BlueprintCallable, Category = "Teleport | Visual")
	void UpdateSymbols();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	void ApplySymbolColor(UStaticMeshComponent* SymbolMesh, const FLinearColor& Color) const;
};
