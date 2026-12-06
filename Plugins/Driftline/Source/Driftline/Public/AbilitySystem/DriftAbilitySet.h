// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayAbilitySpecHandle.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayTagContainer.h"
#include "DriftAbilitySet.generated.h"

class UAbilitySystemComponent;
class UDriftGameplayAbility;
class UGameplayEffect;

USTRUCT(BlueprintType)
struct FDriftAbilitySet_Ability
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TSubclassOf<UDriftGameplayAbility> Ability;

	/** Input that triggers it; leave empty for passives or abilities triggered by events. */
	UPROPERTY(EditAnywhere, meta = (Categories = "InputTag"))
	FGameplayTag InputTag;
};

/** Handles returned when granting a set so it can be removed again (e.g. when a hero is swapped out). */
USTRUCT(BlueprintType)
struct FDriftAbilitySetHandles
{
	GENERATED_BODY()

	TArray<FGameplayAbilitySpecHandle> AbilityHandles;
	TArray<FActiveGameplayEffectHandle> EffectHandles;
	FGameplayTagContainer LooseTags;

	void TakeFromAbilitySystem(UAbilitySystemComponent* ASC);
};

/** A bundle of abilities, effects, starting attributes and permanent tags granted together. */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftAbilitySet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, Category = "Abilities", meta = (TitleProperty = "Ability"))
	TArray<FDriftAbilitySet_Ability> Abilities;

	UPROPERTY(EditDefaultsOnly, Category = "Effects")
	TArray<TSubclassOf<UGameplayEffect>> Effects;

	/** Base values written straight to attributes when granted (e.g. MaxHealth = 150). */
	UPROPERTY(EditDefaultsOnly, Category = "Attributes")
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Attributes")
	float MaxShield = 0.f;

	/** Permanent capability tags, e.g. Traversal.Vent for small heroes. */
	UPROPERTY(EditDefaultsOnly, Category = "Tags")
	FGameplayTagContainer GrantedTags;

	void GiveToAbilitySystem(UAbilitySystemComponent* ASC, FDriftAbilitySetHandles* OutHandles, UObject* SourceObject = nullptr) const;
};
