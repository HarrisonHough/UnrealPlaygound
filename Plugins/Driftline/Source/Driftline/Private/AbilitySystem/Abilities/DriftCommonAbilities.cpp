// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/Abilities/DriftCommonAbilities.h"
#include "AbilitySystemComponent.h"
#include "Character/DriftHeroCharacter.h"
#include "DriftGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Weapons/DriftWeaponComponent.h"
#include "World/DriftInteractable.h"

// --- Fire -------------------------------------------------------------------------------------------------------

UDriftGA_FireWeapon::UDriftGA_FireWeapon()
{
	ActivationPolicy = EDriftAbilityActivationPolicy::WhileInputHeld;
	DefaultInputTag = DriftTags::InputTag_Fire;
	ActivationBlockedTags.AddTag(DriftTags::State_Dodging);
}

void UDriftGA_FireWeapon::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ADriftCharacterBase* Character = GetDriftCharacter();
	if (!Character)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Character->GetWeaponComponent()->StartFiring();
}

void UDriftGA_FireWeapon::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ADriftCharacterBase* Character = GetDriftCharacter())
	{
		Character->GetWeaponComponent()->StopFiring();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Aim --------------------------------------------------------------------------------------------------------

UDriftGA_Aim::UDriftGA_Aim()
{
	ActivationPolicy = EDriftAbilityActivationPolicy::WhileInputHeld;
	DefaultInputTag = DriftTags::InputTag_Aim;

	// Owned tags are added while active and removed automatically on end.
	FGameplayTagContainer Tags;
	Tags.AddTag(DriftTags::State_Aiming);
	ActivationOwnedTags = Tags;
}

void UDriftGA_Aim::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	// Nothing else to do: the camera mode component and movement component react to State.Aiming.
}

// --- Dodge ------------------------------------------------------------------------------------------------------

UDriftGA_Dodge::UDriftGA_Dodge()
{
	DefaultInputTag = DriftTags::InputTag_Dodge;

	FGameplayTagContainer Tags;
	Tags.AddTag(DriftTags::State_Dodging);
	ActivationOwnedTags = Tags;
}

void UDriftGA_Dodge::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ADriftCharacterBase* Character = GetDriftCharacter();
	if (!Character || GetWorld()->GetTimeSeconds() - LastDodgeEndTime < Cooldown)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Dodge toward stick/WASD direction; fall back to backwards hop when standing still.
	FVector Direction = Character->GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = -Character->GetActorForwardVector();
	}

	Character->LaunchCharacter(Direction * DodgeSpeed + FVector(0.f, 0.f, 150.f), true, true);

	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	ASC->AddLooseGameplayTag(DriftTags::State_Invulnerable);
	bInvulnerable = true;
	GetWorld()->GetTimerManager().SetTimer(InvulnerabilityTimer, FTimerDelegate::CreateWeakLambda(this, [this, ASC]()
	{
		if (bInvulnerable)
		{
			bInvulnerable = false;
			ASC->RemoveLooseGameplayTag(DriftTags::State_Invulnerable);
		}
	}), InvulnerableTime, false);

	EndAfterDelay(Duration);
}

void UDriftGA_Dodge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (bInvulnerable && ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		bInvulnerable = false;
		ActorInfo->AbilitySystemComponent->RemoveLooseGameplayTag(DriftTags::State_Invulnerable);
	}
	if (!bWasCancelled)
	{
		LastDodgeEndTime = GetWorld()->GetTimeSeconds();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Interact ---------------------------------------------------------------------------------------------------

UDriftGA_Interact::UDriftGA_Interact()
{
	DefaultInputTag = DriftTags::InputTag_Interact;
}

void UDriftGA_Interact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ADriftHeroCharacter* Hero = GetDriftHero();
	if (AActor* Target = Hero ? Hero->FindBestInteractable() : nullptr)
	{
		IDriftInteractable::Execute_Interact(Target, Hero);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
