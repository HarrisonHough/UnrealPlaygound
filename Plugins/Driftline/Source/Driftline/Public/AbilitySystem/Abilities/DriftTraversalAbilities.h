// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/DriftGameplayAbility.h"
#include "DriftTraversalAbilities.generated.h"

/** Kestrel: zip to the best grapple point in view. */
UCLASS()
class DRIFTLINE_API UDriftGA_Grapple : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_Grapple();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	UPROPERTY(EditDefaultsOnly, Category = "Grapple")
	float Range = 2200.f;

	/** Max angle between the camera direction and a grapple point. */
	UPROPERTY(EditDefaultsOnly, Category = "Grapple")
	float AimConeDegrees = 35.f;

	UPROPERTY(EditDefaultsOnly, Category = "Grapple")
	float PullSpeed = 2200.f;
};

/** Kestrel: one horizontal dash per jump. */
UCLASS()
class DRIFTLINE_API UDriftGA_AirDash : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_AirDash();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	UFUNCTION()
	void OnLanded(const FHitResult& Hit);

	UPROPERTY(EditDefaultsOnly, Category = "Dash")
	float DashSpeed = 1600.f;

private:

	bool bUsedThisJump = false;
};

/** Bram: smash down, damaging enemies and breaking cracked floors (ADriftBreakable). */
UCLASS()
class DRIFTLINE_API UDriftGA_GroundSlam : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_GroundSlam();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UFUNCTION()
	void OnLanded(const FHitResult& Hit);

	void Slam();

	UPROPERTY(EditDefaultsOnly, Category = "Slam")
	float HopVelocity = 750.f;

	UPROPERTY(EditDefaultsOnly, Category = "Slam")
	float SlamVelocity = 3000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Slam")
	float Radius = 450.f;

	UPROPERTY(EditDefaultsOnly, Category = "Slam")
	float Damage = 40.f;

private:

	FTimerHandle SlamTimer;
};

/** Sol: hold to hover, slowly drifting down. */
UCLASS()
class DRIFTLINE_API UDriftGA_Hover : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_Hover();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UPROPERTY(EditDefaultsOnly, Category = "Hover")
	float MaxDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Hover")
	float HoverGravityScale = 0.08f;

	UPROPERTY(EditDefaultsOnly, Category = "Hover")
	float MaxFallSpeed = 80.f;

private:

	float SavedGravityScale = 1.f;
};

/** Sol: briefly phase out of sync, passing energy barriers (gates requiring State.Phasing). */
UCLASS()
class DRIFTLINE_API UDriftGA_Phase : public UDriftGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGA_Phase();

protected:

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	UPROPERTY(EditDefaultsOnly, Category = "Phase")
	float Duration = 2.5f;
};
