// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GameplayTagContainer.h"
#include "DriftCombatLibrary.generated.h"

class UAbilitySystemComponent;

UCLASS()
class DRIFTLINE_API UDriftCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/** Applies Damage to Target through its ability system. Returns false if the target can't take damage. */
	UFUNCTION(BlueprintCallable, Category = "Drift|Combat")
	static bool ApplyDamage(AActor* DamageInstigator, AActor* Target, float Damage);

	UFUNCTION(BlueprintPure, Category = "Drift|Combat")
	static bool IsAlive(const AActor* Actor);

	/** True if Actor's ability system has every tag in Tags (empty = always true). */
	UFUNCTION(BlueprintPure, Category = "Drift|Tags")
	static bool ActorHasAllTags(const AActor* Actor, const FGameplayTagContainer& Tags);

	/** Looks a tag up by name. Mainly for editor Python scripts, which can't construct tags directly. */
	UFUNCTION(BlueprintPure, Category = "Drift|Tags")
	static FGameplayTag MakeTag(FName TagName);

	UFUNCTION(BlueprintPure, Category = "Drift|Tags")
	static FGameplayTagContainer MakeTagContainer(const TArray<FName>& TagNames);
};
