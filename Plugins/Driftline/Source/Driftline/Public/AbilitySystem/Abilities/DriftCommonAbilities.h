// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/DriftGameplayAbility.h"
#include "DriftCommonAbilities.generated.h"

/** Fires the equipped weapon for as long as the input is held. */
UCLASS()
class DRIFTLINE_API UDriftGA_FireWeapon : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_FireWeapon();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

/** Hold to aim: adds State.Aiming, which switches the camera to over-the-shoulder and slows movement. */
UCLASS()
class DRIFTLINE_API UDriftGA_Aim : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_Aim();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};

/** Quick burst in the input direction with invulnerability frames. */
UCLASS()
class DRIFTLINE_API UDriftGA_Dodge : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_Dodge();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float DodgeSpeed = 1500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float Duration = 0.35f;

	/** I-frames last this long from the start of the dodge. */
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float InvulnerableTime = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	float Cooldown = 0.6f;

private:

	FTimerHandle InvulnerabilityTimer;
	double LastDodgeEndTime = -100.0;
	bool bInvulnerable = false;
};

/** Uses the nearest interactable (survivor pods, landing pads, beacons, mag-rails). */
UCLASS()
class DRIFTLINE_API UDriftGA_Interact : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_Interact();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
