// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/DriftAbilitySet.h"
#include "AbilitySystem/DriftAttributeSet.h"
#include "AbilitySystem/DriftGameplayAbility.h"
#include "AbilitySystemComponent.h"

void FDriftAbilitySetHandles::TakeFromAbilitySystem(UAbilitySystemComponent* ASC)
{
	if (!ASC)
	{
		return;
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilityHandles)
	{
		ASC->ClearAbility(Handle);
	}
	for (const FActiveGameplayEffectHandle& Handle : EffectHandles)
	{
		ASC->RemoveActiveGameplayEffect(Handle);
	}
	ASC->RemoveLooseGameplayTags(LooseTags);

	AbilityHandles.Reset();
	EffectHandles.Reset();
	LooseTags.Reset();
}

void UDriftAbilitySet::GiveToAbilitySystem(UAbilitySystemComponent* ASC, FDriftAbilitySetHandles* OutHandles, UObject* SourceObject) const
{
	if (!ASC)
	{
		return;
	}

	ASC->SetNumericAttributeBase(UDriftAttributeSet::GetMaxHealthAttribute(), MaxHealth);
	ASC->SetNumericAttributeBase(UDriftAttributeSet::GetHealthAttribute(), MaxHealth);
	ASC->SetNumericAttributeBase(UDriftAttributeSet::GetMaxShieldAttribute(), MaxShield);
	ASC->SetNumericAttributeBase(UDriftAttributeSet::GetShieldAttribute(), MaxShield);

	for (const FDriftAbilitySet_Ability& Entry : Abilities)
	{
		if (!Entry.Ability)
		{
			continue;
		}

		FGameplayAbilitySpec Spec(Entry.Ability, 1, INDEX_NONE, SourceObject);
		const FGameplayTag InputTag = Entry.InputTag.IsValid() ? Entry.InputTag : Entry.Ability.GetDefaultObject()->GetDefaultInputTag();
		if (InputTag.IsValid())
		{
			Spec.GetDynamicSpecSourceTags().AddTag(InputTag);
		}

		const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(Spec);
		if (OutHandles)
		{
			OutHandles->AbilityHandles.Add(Handle);
		}
	}

	for (const TSubclassOf<UGameplayEffect>& EffectClass : Effects)
	{
		if (!EffectClass)
		{
			continue;
		}

		const FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectToSelf(EffectClass.GetDefaultObject(), 1.f, Context);
		if (OutHandles)
		{
			OutHandles->EffectHandles.Add(Handle);
		}
	}

	ASC->AddLooseGameplayTags(GrantedTags);
	if (OutHandles)
	{
		OutHandles->LooseTags.AppendTags(GrantedTags);
	}
}
