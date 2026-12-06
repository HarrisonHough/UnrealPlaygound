// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DriftHeroData.generated.h"

class ADriftHeroCharacter;
class UDriftAbilitySet;
class UDriftWeaponData;

/** Everything that makes one playable hero different from another. */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftHeroData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	/** Stable id used by saves. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	FName HeroId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	bool bUnlockedByDefault = true;

	/** Pawn class to spawn; a Blueprint subclass usually adds the skeletal mesh and anim BP. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	TSoftClassPtr<ADriftHeroCharacter> HeroClass;

	/** Abilities, attributes and traversal tags. Common abilities (fire, aim, dodge, interact) come from the hero class. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	TArray<TObjectPtr<UDriftAbilitySet>> AbilitySets;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hero")
	TArray<TObjectPtr<UDriftWeaponData>> StartingWeapons;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float MaxWalkSpeed = 550.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float JumpZVelocity = 650.f;

	/** Uniform scale applied to the capsule and body (small heroes fit through vents). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	float BodyScale = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FLinearColor BodyColor = FLinearColor(0.2f, 0.5f, 1.f);
};
