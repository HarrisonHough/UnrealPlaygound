// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/DriftCharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystem/DriftAttributeSet.h"
#include "DriftGameplayTags.h"

float UDriftCharacterMovementComponent::GetMaxSpeed() const
{
	float Speed = Super::GetMaxSpeed();

	const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!ASC)
	{
		return Speed;
	}

	bool bFound = false;
	const float Multiplier = ASC->GetGameplayAttributeValue(UDriftAttributeSet::GetMoveSpeedMultiplierAttribute(), bFound);
	if (bFound)
	{
		Speed *= Multiplier;
	}

	if (ASC->HasMatchingGameplayTag(DriftTags::State_Aiming))
	{
		Speed *= AimingSpeedMultiplier;
	}

	return Speed;
}
