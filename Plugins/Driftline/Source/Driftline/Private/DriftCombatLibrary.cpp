// Fill out your copyright notice in the Description page of Project Settings.

#include "DriftCombatLibrary.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/DriftDamageEffect.h"
#include "DriftGameplayTags.h"

bool UDriftCombatLibrary::ApplyDamage(AActor* DamageInstigator, AActor* Target, float Damage)
{
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!TargetASC || Damage <= 0.f || !IsAlive(Target))
	{
		return false;
	}

	FGameplayEffectContextHandle Context = TargetASC->MakeEffectContext();
	Context.AddInstigator(DamageInstigator, DamageInstigator);

	FGameplayEffectSpec Spec(GetDefault<UDriftDamageEffect>(), Context, 1.f);
	Spec.SetSetByCallerMagnitude(DriftTags::SetByCaller_Damage, Damage);
	TargetASC->ApplyGameplayEffectSpecToSelf(Spec);
	return true;
}

bool UDriftCombatLibrary::IsAlive(const AActor* Actor)
{
	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
	return ASC && !ASC->HasMatchingGameplayTag(DriftTags::State_Dead);
}

bool UDriftCombatLibrary::ActorHasAllTags(const AActor* Actor, const FGameplayTagContainer& Tags)
{
	if (Tags.IsEmpty())
	{
		return true;
	}

	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
	return ASC && ASC->HasAllMatchingGameplayTags(Tags);
}

FGameplayTag UDriftCombatLibrary::MakeTag(FName TagName)
{
	return FGameplayTag::RequestGameplayTag(TagName, false);
}

FGameplayTagContainer UDriftCombatLibrary::MakeTagContainer(const TArray<FName>& TagNames)
{
	FGameplayTagContainer Container;
	for (const FName& TagName : TagNames)
	{
		Container.AddTag(MakeTag(TagName));
	}
	return Container;
}
