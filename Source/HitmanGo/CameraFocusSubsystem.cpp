#include "CameraFocusSubsystem.h"
#include "ActionSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

void UCameraFocusSubsystem::FocusOn(AActor* Target, const FGridCameraFocusSettings& Settings) {
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!ensure(IsValid(Target)) || !ensure(IsValid(Player)) || !ensure(IsValid(Player->PlayerCameraManager))) {
		return;
	}

	CurrentSettings = Settings;
	FocusTarget = Target;
	Elapsed = 0.0f;

	// Déjà en cours : on change seulement de cible
	if (!bIsFocusing) {
		const FMinimalViewInfo View = Player->PlayerCameraManager->GetCameraCacheView();
		OriginalLocation = View.Location;
		PreviousViewTarget = Player->GetViewTarget();
		FocusPoint = Target->GetActorLocation();

		FocusCamera = GetWorld()->SpawnActor<ACameraActor>(ComputeCameraLocation(), View.Rotation);
		if (!ensure(IsValid(FocusCamera))) {
			return;
		}
		UCameraComponent* Camera = FocusCamera->GetCameraComponent();
		Camera->bConstrainAspectRatio = false;
		Camera->ProjectionMode = View.ProjectionMode;
		Camera->FieldOfView = View.FOV;
		Camera->OrthoWidth = View.OrthoWidth * Settings.DistanceRatio;
		FocusCamera->SetActorRotation((FocusPoint - FocusCamera->GetActorLocation()).Rotation());

		bIsFocusing = true;
		// Le tour attend la fin de la mise en scène
		GetWorld()->GetSubsystem<UActionSubsystem>()->BeginAction(this);
	}

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), Settings.TimeDilation);
	Player->SetViewTargetWithBlend(FocusCamera, Settings.BlendTime * Settings.TimeDilation, VTBlend_EaseInOut, 2.0f);
}

void UCameraFocusSubsystem::Tick(float DeltaTime) {
	Super::Tick(DeltaTime);

	if (!bIsFocusing || !IsValid(FocusCamera)) {
		return;
	}

	if (FocusTarget.IsValid()) {
		// La hauteur reste fixe : la caméra ne plonge pas sous le sol avec le pion
		FVector Wanted = FocusTarget->GetActorLocation();
		Wanted.Z = FocusPoint.Z;
		FocusPoint = FMath::VInterpTo(FocusPoint, Wanted, GetWorld()->DeltaRealTimeSeconds, 6.0f);
	}
	const FVector Location = ComputeCameraLocation();
	FocusCamera->SetActorLocationAndRotation(Location, (FocusPoint - Location).Rotation());

	Elapsed += GetWorld()->DeltaRealTimeSeconds;
	if (Elapsed >= CurrentSettings.BlendTime + CurrentSettings.HoldTime) {
		StopFocus();
	}
}

TStatId UCameraFocusSubsystem::GetStatId() const {
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCameraFocusSubsystem, STATGROUP_Tickables);
}

void UCameraFocusSubsystem::StopFocus() {
	bIsFocusing = false;
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (IsValid(Player) && PreviousViewTarget.IsValid()) {
		Player->SetViewTargetWithBlend(PreviousViewTarget.Get(), CurrentSettings.BlendTime, VTBlend_EaseInOut, 2.0f);
	}
	if (IsValid(FocusCamera)) {
		FocusCamera->SetLifeSpan(CurrentSettings.BlendTime + 0.1f);
	}
	GetWorld()->GetSubsystem<UActionSubsystem>()->EndAction(this);
}

FVector UCameraFocusSubsystem::ComputeCameraLocation() const {
	return FocusPoint + (OriginalLocation - FocusPoint) * CurrentSettings.DistanceRatio;
}
