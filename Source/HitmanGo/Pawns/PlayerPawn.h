// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pawns/MasterPawn.h"
#include "PlayerPawn.generated.h"

/**
 * 
 */
UCLASS()
class HITMANGO_API APlayerPawn : public AMasterPawn
{
	GENERATED_BODY()
	APlayerPawn();

	//le joueur tourne pas fonction reste vide
	virtual void SetFacingDirection(EGridDirection NewDirection) override;

	
};
