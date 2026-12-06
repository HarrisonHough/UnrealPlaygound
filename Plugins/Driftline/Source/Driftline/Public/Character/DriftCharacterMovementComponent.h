// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DriftCharacterMovementComponent.generated.h"

/** Scales speed by the MoveSpeedMultiplier attribute and slows the character while aiming. */
UCLASS()
class DRIFTLINE_API UDriftCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:

	virtual float GetMaxSpeed() const override;

	/** Speed multiplier while State.Aiming is active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift")
	float AimingSpeedMultiplier = 0.6f;
};
