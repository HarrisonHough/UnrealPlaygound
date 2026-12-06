// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DriftTargetingComponent.generated.h"

class ADriftCharacterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDriftLockedTargetChanged, AActor*, NewTarget);

/**
 * Finds hostile targets relative to the camera: soft lock-on with cycling, plus gamepad aim assist
 * (magnetism used by weapons, slowdown used by the player controller's stick look).
 */
UCLASS(ClassGroup = (Drift), meta = (BlueprintSpawnableComponent))
class DRIFTLINE_API UDriftTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDriftTargetingComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Drift|Targeting")
	void ToggleLockOn();

	/** Direction > 0 cycles to the next target on the right, < 0 to the left. */
	UFUNCTION(BlueprintCallable, Category = "Drift|Targeting")
	void CycleTarget(float Direction);

	UFUNCTION(BlueprintCallable, Category = "Drift|Targeting")
	void ClearLockOn();

	UFUNCTION(BlueprintPure, Category = "Drift|Targeting")
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	/** Best target within ConeDegrees of the view direction, for weapon magnetism. */
	AActor* FindAimAssistTarget(float ConeDegrees, float Range) const;

	/** Multiplier for stick look speed: < 1 while the crosshair is over a target. */
	float GetAimAssistLookScale() const;

	UPROPERTY(BlueprintAssignable, Category = "Drift|Targeting")
	FDriftLockedTargetChanged OnLockedTargetChanged;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Targeting")
	float LockOnRange = 2500.f;

	/** Max angle from screen centre for acquiring a lock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Targeting")
	float LockOnAcquireAngle = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Targeting")
	float AimAssistSlowdownAngle = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Targeting")
	float AimAssistSlowdownScale = 0.45f;

private:

	struct FCandidate
	{
		ADriftCharacterBase* Actor;
		float Angle;		// unsigned angle from view direction
		float SignedYaw;	// yaw offset, negative = left
		float Distance;
	};

	bool GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const;
	void GatherCandidates(float MaxAngle, float Range, TArray<FCandidate>& OutCandidates) const;
	bool HasLineOfSight(const FVector& From, const AActor* Target) const;
	void SetLockedTarget(AActor* NewTarget);

	TWeakObjectPtr<AActor> LockedTarget;
};
