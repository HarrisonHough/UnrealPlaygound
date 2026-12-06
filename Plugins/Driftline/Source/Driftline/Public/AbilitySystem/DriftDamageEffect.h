// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "DriftDamageEffect.generated.h"

/** Instant effect that adds SetByCaller.Damage to the IncomingDamage meta attribute. Used by every damage source. */
UCLASS()
class DRIFTLINE_API UDriftDamageEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:

	UDriftDamageEffect();
};
