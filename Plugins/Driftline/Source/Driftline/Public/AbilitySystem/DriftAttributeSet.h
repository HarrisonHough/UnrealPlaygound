// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "DriftAttributeSet.generated.h"

DECLARE_MULTICAST_DELEGATE_ThreeParams(FDriftDamagedSignature, AActor* /*DamageInstigator*/, float /*Damage*/, float /*NewHealth*/);

/**
 * Core combat attributes shared by heroes and enemies. Damage arrives through the IncomingDamage meta attribute,
 * drains Shield first, then Health.
 */
UCLASS()
class DRIFTLINE_API UDriftAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:

	UDriftAttributeSet();

	ATTRIBUTE_ACCESSORS_BASIC(UDriftAttributeSet, Health);
	ATTRIBUTE_ACCESSORS_BASIC(UDriftAttributeSet, MaxHealth);
	ATTRIBUTE_ACCESSORS_BASIC(UDriftAttributeSet, Shield);
	ATTRIBUTE_ACCESSORS_BASIC(UDriftAttributeSet, MaxShield);
	ATTRIBUTE_ACCESSORS_BASIC(UDriftAttributeSet, MoveSpeedMultiplier);
	ATTRIBUTE_ACCESSORS_BASIC(UDriftAttributeSet, IncomingDamage);

	/** Fired after damage has been applied (also on lethal damage). */
	FDriftDamagedSignature OnDamaged;

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxHealth;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData Shield;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MaxShield;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData MoveSpeedMultiplier;

	/** Meta attribute: not persistent, converted into Shield/Health loss. */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes")
	FGameplayAttributeData IncomingDamage;
};
