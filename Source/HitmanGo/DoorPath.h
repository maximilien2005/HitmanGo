// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Grid/MainPathComponent.h"
#include "DoorPath.generated.h"

/**
 * 
 */
UCLASS()
class HITMANGO_API ADoorPath : public AMainPath
{
	GENERATED_BODY()

protected:
	virtual bool IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door") 
	bool bIsOpen = false;

	UFUNCTION(BlueprintCallable)
	void SetDoorOpen(bool bOpen);

	UFUNCTION(BlueprintImplementableEvent)
	void OnDoorStateChanged(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsDoorOpen() const { return bIsOpen; }
};
