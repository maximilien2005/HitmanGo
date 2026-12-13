#pragma once

#include "CoreMinimal.h"
#include "Cells/OccupiableCell_Base.h"
#include "ExitCell.generated.h"

// Cellule de sortie : la victoire quand assez de pions amis (dont le joueur) sont dessus.
// Par defaut 2 : Amicia et Hugo doivent s'y trouver ensemble.
UCLASS(Blueprintable)
class HITMANGO_API AExitCell : public AOccupiableCell_Base
{
	GENERATED_BODY()

public:
	// Nombre de pions amis (joueur + allies) requis sur la case. Le joueur doit toujours en faire partie.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Victory", meta = (ClampMin = "1"))
	int32 RequiredPawnCount = 2;

protected:
	virtual bool IsVictoryConditionMet_Implementation() const override;
};
