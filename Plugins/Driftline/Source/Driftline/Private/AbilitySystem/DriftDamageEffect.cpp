// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/DriftDamageEffect.h"
#include "AbilitySystem/DriftAttributeSet.h"
#include "DriftGameplayTags.h"

UDriftDamageEffect::UDriftDamageEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = DriftTags::SetByCaller_Damage;

	FGameplayModifierInfo DamageModifier;
	DamageModifier.Attribute = UDriftAttributeSet::GetIncomingDamageAttribute();
	DamageModifier.ModifierOp = EGameplayModOp::Additive;
	DamageModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	Modifiers.Add(DamageModifier);
}
