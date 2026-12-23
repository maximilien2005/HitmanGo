#pragma once

#include "CoreMinimal.h"
#include "MainCellComponent.h"
#include "TeleportCellComponent.generated.h"

UCLASS()
class HITMANGO_API ATeleportCell : public AMainCell {
	GENERATED_BODY()

public:
	ATeleportCell();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell")
	UStaticMeshComponent* EntrySymbolMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell")
	UStaticMeshComponent* ArrivalSymbolMesh;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell|Symbols")
	bool bUseCustomColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell|Symbols", meta = (EditCondition = "bUseCustomColor"))
	FLinearColor CustomColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell|Symbols")
	float SymbolZOffset = 2.0f;

	// Nom du paramètre vectoriel de couleur dans le matériau des symboles
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell|Symbols")
	FName SymbolColorParameter = TEXT("Color");

private:
	FLinearColor GetPairColor() const;
	void UpdateSymbols();
	void ApplySymbolColor(UStaticMeshComponent* SymbolMesh, const FLinearColor& Color) const;

};