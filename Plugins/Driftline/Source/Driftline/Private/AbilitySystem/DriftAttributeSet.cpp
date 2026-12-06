// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/DriftAttributeSet.h"
#include "DriftGameplayTags.h"
#include "GameplayEffectExtension.h"

UDriftAttributeSet::UDriftAttributeSet()
{
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitShield(0.f);
	InitMaxShield(0.f);
	InitMoveSpeedMultiplier(1.f);
	InitIncomingDamage(0.f);
}

void UDriftAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield());
	}
	else if (Attribute == GetMoveSpeedMultiplierAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
}

void UDriftAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute != GetIncomingDamageAttribute())
	{
		return;
	}

	const float Damage = GetIncomingDamage();
	SetIncomingDamage(0.f);

	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (Damage <= 0.f || ASC->HasMatchingGameplayTag(DriftTags::State_Invulnerable) || ASC->HasMatchingGameplayTag(DriftTags::State_Dead))
	{
		return;
	}

	const float ShieldAbsorbed = FMath::Min(GetShield(), Damage);
	SetShield(GetShield() - ShieldAbsorbed);
	SetHealth(FMath::Clamp(GetHealth() - (Damage - ShieldAbsorbed), 0.f, GetMaxHealth()));

	AActor* DamageInstigator = Data.EffectSpec.GetContext().GetOriginalInstigator();
	OnDamaged.Broadcast(DamageInstigator, Damage, GetHealth());
}
