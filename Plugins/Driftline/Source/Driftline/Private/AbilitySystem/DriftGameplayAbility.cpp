// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/DriftGameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Character/DriftHeroCharacter.h"
#include "DriftGameplayTags.h"
#include "TimerManager.h"

UDriftGameplayAbility::UDriftGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	ActivationBlockedTags.AddTag(DriftTags::State_Dead);
}

ADriftCharacterBase* UDriftGameplayAbility::GetDriftCharacter() const
{
	return Cast<ADriftCharacterBase>(GetAvatarActorFromActorInfo());
}

ADriftHeroCharacter* UDriftGameplayAbility::GetDriftHero() const
{
	return Cast<ADriftHeroCharacter>(GetAvatarActorFromActorInfo());
}

void UDriftGameplayAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	if (ActivationPolicy == EDriftAbilityActivationPolicy::Passive && ActorInfo && !Spec.IsActive())
	{
		ActorInfo->AbilitySystemComponent->TryActivateAbility(Spec.Handle);
	}
}

void UDriftGameplayAbility::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputReleased(Handle, ActorInfo, ActivationInfo);

	if (ActivationPolicy == EDriftAbilityActivationPolicy::WhileInputHeld && IsActive())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	}
}

void UDriftGameplayAbility::EndAfterDelay(float Seconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	World->GetTimerManager().SetTimer(EndTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (IsActive())
		{
			EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
		}
	}), Seconds, false);
}
