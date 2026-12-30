#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ActionSubsystem.generated.h"

// Liste des actions en cours (marche, animation...). Le tour avance quand elle est vide
UCLASS()
class HITMANGO_API UActionSubsystem : public UWorldSubsystem {
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Actions")
	void BeginAction(UObject* Owner);

	UFUNCTION(BlueprintCallable, Category = "Actions")
	void EndAction(UObject* Owner);

	// Vrai tant qu'une action tourne ou que le tour suivant n'est pas lancé
	UFUNCTION(BlueprintPure, Category = "Actions")
	bool IsBusy() const;

	// Exécute OnIdle une seule fois, au plus tôt à la frame suivante, quand tout est fini
	void WaitForIdle(FSimpleDelegate OnIdle);

	void Reset();

private:
	void ScheduleCheck();
	void CheckIdle();
	void LogStuckActions();

	TArray<TWeakObjectPtr<UObject>> Actions;
	FSimpleDelegate PendingIdle;
	FTimerHandle StuckTimer;
	bool bCheckScheduled = false;
};
