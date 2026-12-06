// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "DriftAbilitySystemComponent.generated.h"

/** Adds input-tag routing on top of the stock ASC: the controller reports tag press/release, matching abilities react. */
UCLASS()
class DRIFTLINE_API UDriftAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:

	void AbilityInputTagPressed(const FGameplayTag& InputTag);
	void AbilityInputTagReleased(const FGameplayTag& InputTag);

	/** Releases every held input, e.g. when the pawn is unpossessed mid-press. */
	void ClearAbilityInput();
};
