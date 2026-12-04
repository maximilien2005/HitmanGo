// Fill out your copyright notice in the Description page of Project Settings.


#include "Pawns/PlayerPawn.h"

APlayerPawn::APlayerPawn() {
	PawnTeam = EPawnTeam::Player;
}

void APlayerPawn::SetFacingDirection(EGridDirection NewDirection) {
	//le joueur tourne pas fonction reste vide
}
