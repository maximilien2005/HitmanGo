#pragma once

#include "CoreMinimal.h"
#include "MainCellComponent.h"
#include "Pawns/MasterPawn.h"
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

	// Pions précis du niveau que la case peut téléporter
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Teleport Cell")
	TArray<TObjectPtr<AMasterPawn>> AcceptedPawns;

	// Équipes que la case peut téléporter
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teleport Cell")
	TArray<EPawnTeam> AcceptedTeams;

	virtual bool CanBeActivatedBy_Implementation(AMasterPawn* Pawn) override;
	virtual void ExecuteCellLogic_Implementation(AMasterPawn* Pawn) override;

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

	// Pions de la case qui sont acceptés (par pion ou par équipe)
	TArray<AMasterPawn*> GetTeleportablePawns(FIntVector2 Cell) const;
};