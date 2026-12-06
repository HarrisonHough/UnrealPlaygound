// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "DriftInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDriftInventoryChanged);

/**
 * Per-player resources shared by every hero that player controls: ammo pools, shards and keys.
 * Lives on the PlayerState so it survives hero swaps and works per player in local co-op.
 * Ammo and shards persist via the progression subsystem; keys are per level visit.
 */
UCLASS(ClassGroup = (Drift), meta = (BlueprintSpawnableComponent))
class DRIFTLINE_API UDriftInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDriftInventoryComponent();

	UFUNCTION(BlueprintPure, Category = "Drift|Inventory")
	int32 GetAmmo(FGameplayTag AmmoType) const;

	UFUNCTION(BlueprintPure, Category = "Drift|Inventory")
	int32 GetMaxAmmo(FGameplayTag AmmoType) const;

	/** Returns false (and consumes nothing) if there isn't enough. */
	UFUNCTION(BlueprintCallable, Category = "Drift|Inventory")
	bool ConsumeAmmo(FGameplayTag AmmoType, int32 Amount);

	/** Returns the amount actually added (0 if full). */
	UFUNCTION(BlueprintCallable, Category = "Drift|Inventory")
	int32 AddAmmo(FGameplayTag AmmoType, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Drift|Inventory")
	int32 GetShards() const { return Shards; }

	UFUNCTION(BlueprintCallable, Category = "Drift|Inventory")
	void AddShards(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Drift|Inventory")
	bool SpendShards(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Drift|Inventory")
	void AddKey(FGameplayTag Key);

	UFUNCTION(BlueprintPure, Category = "Drift|Inventory")
	bool HasKey(FGameplayTag Key) const { return Keys.HasTagExact(Key); }

	UPROPERTY(BlueprintAssignable, Category = "Drift|Inventory")
	FDriftInventoryChanged OnInventoryChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Inventory", meta = (Categories = "Ammo"))
	TMap<FGameplayTag, int32> MaxAmmo;

	/** Ammo granted the first time a save is created. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Inventory", meta = (Categories = "Ammo"))
	TMap<FGameplayTag, int32> StartingAmmo;

protected:

	virtual void BeginPlay() override;

private:

	void Changed();

	TMap<FGameplayTag, int32> Ammo;
	int32 Shards = 0;
	FGameplayTagContainer Keys;
};
