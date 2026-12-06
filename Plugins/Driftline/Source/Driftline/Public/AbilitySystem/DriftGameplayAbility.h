// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "DriftGameplayAbility.generated.h"

class ADriftCharacterBase;
class ADriftHeroCharacter;

UENUM(BlueprintType)
enum class EDriftAbilityActivationPolicy : uint8
{
	/** Activates once when the input is pressed. */
	OnInputTriggered,
	/** Activates on press and is ended automatically on release. */
	WhileInputHeld,
	/** Activates as soon as it is granted and stays active. */
	Passive
};

/** Base for all Driftline abilities. */
UCLASS(Abstract)
class DRIFTLINE_API UDriftGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:

	UDriftGameplayAbility();

	EDriftAbilityActivationPolicy GetActivationPolicy() const { return ActivationPolicy; }
	const FGameplayTag& GetDefaultInputTag() const { return DefaultInputTag; }

	UFUNCTION(BlueprintPure, Category = "Drift|Ability")
	ADriftCharacterBase* GetDriftCharacter() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Ability")
	ADriftHeroCharacter* GetDriftHero() const;

protected:

	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

	/** Convenience for timed abilities: ends this ability after Seconds. */
	void EndAfterDelay(float Seconds);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drift|Ability")
	EDriftAbilityActivationPolicy ActivationPolicy = EDriftAbilityActivationPolicy::OnInputTriggered;

	/** Input used when an ability set entry doesn't specify one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drift|Ability", meta = (Categories = "InputTag"))
	FGameplayTag DefaultInputTag;

private:

	FTimerHandle EndTimerHandle;
};
