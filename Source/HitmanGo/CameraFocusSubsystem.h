#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CameraFocusSubsystem.generated.h"

class ACameraActor;

USTRUCT(BlueprintType)
struct FGridCameraFocusSettings {
	GENERATED_BODY()

	// 1 = distance actuelle, 0.5 = deux fois plus près
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float DistanceRatio = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "0.0"))
	float BlendTime = 0.35f;

	// En secondes réelles, même au ralenti
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "0.0"))
	float HoldTime = 1.0f;

	// 1 = vitesse normale, 0.3 = ralenti
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float TimeDilation = 1.0f;
};

// Zoome sur un acteur, le suit, puis revient à la caméra d'origine
UCLASS()
class HITMANGO_API UCameraFocusSubsystem : public UTickableWorldSubsystem {
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void FocusOn(AActor* Target, const FGridCameraFocusSettings& Settings);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	void StopFocus();
	FVector ComputeCameraLocation() const;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> FocusCamera;

	TWeakObjectPtr<AActor> FocusTarget;
	TWeakObjectPtr<AActor> PreviousViewTarget;
	FGridCameraFocusSettings CurrentSettings;
	FVector OriginalLocation = FVector::ZeroVector;
	FVector FocusPoint = FVector::ZeroVector;
	float Elapsed = 0.0f;
	bool bIsFocusing = false;
};
