// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "DriftWeaponData.generated.h"

class ADriftProjectile;

UENUM(BlueprintType)
enum class EDriftFireMode : uint8
{
	SemiAuto,
	FullAuto
};

/** Tunables for one weapon. Weapons are pure data; UDriftWeaponComponent does the firing. */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing")
	EDriftFireMode FireMode = EDriftFireMode::FullAuto;

	/** Shots per second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing", meta = (ClampMin = "0.1"))
	float FireRate = 6.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing")
	float Damage = 10.f;

	/** Pellets per shot (spread weapons). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing", meta = (ClampMin = "1"))
	int32 PelletCount = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing")
	float SpreadDegrees = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing")
	float Range = 5000.f;

	/** Instant line trace. If false, ProjectileClass is spawned. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing")
	bool bHitscan = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing", meta = (EditCondition = "!bHitscan"))
	TSubclassOf<ADriftProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firing", meta = (EditCondition = "!bHitscan"))
	float ProjectileSpeed = 4000.f;

	/** Ammo pool this weapon draws from. Empty tag = infinite ammo. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (Categories = "Ammo"))
	FGameplayTag AmmoType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	int32 AmmoPerShot = 1;

	/** Gamepad-friendly magnetism: shots bend toward an enemy within this cone (degrees). 0 disables. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist")
	float AimAssistConeDegrees = 6.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FLinearColor TracerColor = FLinearColor(0.3f, 0.8f, 1.f);
};
