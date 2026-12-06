// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DriftWeaponComponent.generated.h"

class ADriftCharacterBase;
class UDriftInventoryComponent;
class UDriftWeaponData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDriftWeaponChanged, UDriftWeaponData*, NewWeapon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDriftWeaponFired, UDriftWeaponData*, Weapon);

/**
 * Holds a character's weapons and fires the equipped one. Ammo comes from the owning player's inventory
 * (on the PlayerState, shared between heroes); characters without one (enemies) have infinite ammo.
 */
UCLASS(ClassGroup = (Drift), meta = (BlueprintSpawnableComponent))
class DRIFTLINE_API UDriftWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UDriftWeaponComponent();

	/** Adds a weapon (ignored if already owned). Returns true if it was new. */
	UFUNCTION(BlueprintCallable, Category = "Drift|Weapon")
	bool AddWeapon(UDriftWeaponData* Weapon, bool bEquip = true);

	UFUNCTION(BlueprintCallable, Category = "Drift|Weapon")
	void EquipWeapon(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Drift|Weapon")
	void CycleWeapon(int32 Direction);

	UFUNCTION(BlueprintCallable, Category = "Drift|Weapon")
	void StartFiring();

	UFUNCTION(BlueprintCallable, Category = "Drift|Weapon")
	void StopFiring();

	UFUNCTION(BlueprintPure, Category = "Drift|Weapon")
	UDriftWeaponData* GetCurrentWeapon() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Weapon")
	TArray<UDriftWeaponData*> GetWeapons() const { return ObjectPtrDecay(Weapons); }

	UFUNCTION(BlueprintPure, Category = "Drift|Weapon")
	int32 GetCurrentWeaponIndex() const { return CurrentIndex; }

	/** Ammo left for the current weapon, or -1 if infinite. */
	UFUNCTION(BlueprintPure, Category = "Drift|Weapon")
	int32 GetCurrentAmmo() const;

	/** Optional explicit target used for AI aiming. */
	void SetAimTarget(AActor* Target) { AimTarget = Target; }

	UPROPERTY(BlueprintAssignable, Category = "Drift|Weapon")
	FDriftWeaponChanged OnWeaponChanged;

	UPROPERTY(BlueprintAssignable, Category = "Drift|Weapon")
	FDriftWeaponFired OnWeaponFired;

	/** Extra spread (degrees) for AI so enemies don't laser the player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Weapon")
	float AdditionalSpread = 0.f;

private:

	void FireOnce();
	UDriftInventoryComponent* GetInventory() const;
	FVector ComputeAimPoint(const UDriftWeaponData* Weapon, const FVector& Muzzle) const;
	void FireHitscan(const UDriftWeaponData* Weapon, const FVector& Muzzle, const FVector& Direction);
	void FireProjectile(const UDriftWeaponData* Weapon, const FVector& Muzzle, const FVector& Direction);

	UPROPERTY()
	TArray<TObjectPtr<UDriftWeaponData>> Weapons;

	int32 CurrentIndex = INDEX_NONE;
	double LastFireTime = -1000.0;
	FTimerHandle AutoFireTimer;
	TWeakObjectPtr<AActor> AimTarget;
};
