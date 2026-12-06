// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DriftCameraModeComponent.generated.h"

class ADriftHeroCharacter;

UENUM(BlueprintType)
enum class EDriftCameraMode : uint8
{
	Explore,
	Aim,
	LockOn
};

USTRUCT(BlueprintType)
struct FDriftCameraModeSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ArmLength = 420.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector SocketOffset = FVector(0.f, 0.f, 60.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FieldOfView = 90.f;

	/** Character faces the camera direction and strafes instead of turning toward movement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bStrafe = false;
};

/**
 * Blends the hero's spring arm and camera between Explore (free orbit with auto-recenter), Aim (over the shoulder,
 * strafing) and LockOn (framed on the locked target). The mode is derived each tick from State.Aiming and the
 * targeting component, so abilities never touch the camera directly.
 */
UCLASS(ClassGroup = (Drift), meta = (BlueprintSpawnableComponent))
class DRIFTLINE_API UDriftCameraModeComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDriftCameraModeComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The player controller calls this whenever the player moves the camera, which postpones auto-recentering. */
	void NotifyLookInput();

	UFUNCTION(BlueprintPure, Category = "Drift|Camera")
	EDriftCameraMode GetCurrentMode() const { return CurrentMode; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	FDriftCameraModeSettings Explore;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	FDriftCameraModeSettings Aim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	FDriftCameraModeSettings LockOn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	float BlendSpeed = 10.f;

	/** Seconds without look input before Explore mode swings the camera behind the direction of travel. 0 disables. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	float AutoRecenterDelay = 1.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	float AutoRecenterSpeed = 1.5f;

	/** How quickly the camera turns to keep a locked target in frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	float LockOnTurnSpeed = 8.f;

	/** Pitch (degrees) the camera looks down at a locked target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Camera")
	float LockOnPitch = -12.f;

protected:

	virtual void BeginPlay() override;

private:

	EDriftCameraMode EvaluateMode() const;
	void ApplyStrafe(bool bStrafe);

	UPROPERTY()
	TObjectPtr<ADriftHeroCharacter> Hero;

	EDriftCameraMode CurrentMode = EDriftCameraMode::Explore;
	double LastLookInputTime = 0.0;
};
