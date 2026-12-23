#pragma once

#include "CoreMinimal.h"
#include "Pawns/MasterPawn.h"
#include "GridPawnFilter.generated.h"

// Filtre de pions partagé par les comportements : pion précis OU équipe
USTRUCT(BlueprintType)
struct FGridPawnFilter {
	GENERATED_BODY()

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Filter")
	TArray<TObjectPtr<AMasterPawn>> AcceptedPawns;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Filter")
	TArray<EPawnTeam> AcceptedTeams;

	bool Accepts(AMasterPawn* Pawn) const {
		if (!IsValid(Pawn)) {
			return false;
		}
		return AcceptedPawns.Contains(Pawn) || AcceptedTeams.Contains(Pawn->PawnTeam);
	}
};
