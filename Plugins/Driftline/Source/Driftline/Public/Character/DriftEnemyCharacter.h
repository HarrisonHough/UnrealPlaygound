// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/DriftCharacterBase.h"
#include "Engine/DataAsset.h"
#include "World/DriftPickup.h"
#include "DriftEnemyCharacter.generated.h"

class UDriftWeaponData;

USTRUCT(BlueprintType)
struct FDriftLootEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EDriftPickupType Type = EDriftPickupType::Shards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Categories = "Ammo"))
	FGameplayTag AmmoType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0", ClampMax = "1"))
	float Chance = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Amount = 1;
};

/** Stats, weapon, AI tuning and loot for one enemy archetype. */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftEnemyData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	float MaxHealth = 60.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	float MoveSpeed = 400.f;

	/** Leave empty for a default hitscan blaster. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UDriftWeaponData> Weapon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	float SightRange = 2200.f;

	/** Distance the enemy tries to keep from its target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	float PreferredRange = 900.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	float BurstDuration = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	float BurstCooldown = 1.5f;

	/** Inaccuracy added on top of the weapon's spread. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	float AimError = 4.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	TArray<FDriftLootEntry> Loot;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FLinearColor BodyColor = FLinearColor(0.7f, 0.1f, 0.6f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	float BodyScale = 1.f;
};

/** A Hollow drone. Driven by ADriftAIController. */
UCLASS()
class DRIFTLINE_API ADriftEnemyCharacter : public ADriftCharacterBase
{
	GENERATED_BODY()

public:

	ADriftEnemyCharacter(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Drift|Enemy")
	const UDriftEnemyData* GetEnemyData() const { return EnemyData; }

	/** Defaults used when no EnemyData is assigned. */
	const UDriftEnemyData* GetEnemyDataOrDefault() const;

protected:

	virtual void BeginPlay() override;
	virtual void HandleDeath(AActor* Killer) override;

	void SpawnLoot();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Enemy")
	TObjectPtr<const UDriftEnemyData> EnemyData;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|Enemy")
	TSubclassOf<ADriftPickup> PickupClass;
};
