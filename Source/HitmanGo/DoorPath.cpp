// Fill out your copyright notice in the Description page of Project Settings.


#include "DoorPath.h"

bool ADoorPath::IsPraticable_Implementation(AActor* MovingActor, FIntVector2 FromCell) const {
	return bIsOpen;
}

void ADoorPath::SetDoorOpen(bool bOpen) {
	if (bIsOpen != bOpen) {
		bIsOpen = bOpen;
		OnDoorStateChanged(bIsOpen);
	}
}