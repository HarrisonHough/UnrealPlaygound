// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "DriftPickup.generated.h"

class ADriftHeroCharacter;
class USphereComponent;
class UStaticMeshComponent;
class UDriftWeaponData;

UENUM(BlueprintType)
enum class EDriftPickupType : uint8
{
	Shards,
	Ammo,
	Health,
	Weapon,
	Key,
	DrivePart
};

/**
 * Walk-over pickup. Small resources (shards, ammo, health) drift toward nearby heroes. Give a pickup a CollectibleId
 * to make it unique: it is recorded in the save and won't respawn (drive parts always need one).
 */
UCLASS()
class DRIFTLINE_API ADriftPickup : public AActor
{
	GENERATED_BODY()

public:

	ADriftPickup();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup", meta = (ExposeOnSpawn = true))
	EDriftPickupType Type = EDriftPickupType::Shards;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup", meta = (ExposeOnSpawn = true))
	int32 Amount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup", meta = (Categories = "Ammo", EditCondition = "Type == EDriftPickupType::Ammo", EditConditionHides))
	FGameplayTag AmmoType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup", meta = (EditCondition = "Type == EDriftPickupType::Weapon", EditConditionHides))
	TObjectPtr<UDriftWeaponData> Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup", meta = (Categories = "Key", EditCondition = "Type == EDriftPickupType::Key", EditConditionHides))
	FGameplayTag Key;

	/** Set to make this pickup unique and saved. Must be unique within the level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup")
	FName CollectibleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|Pickup")
	float MagnetRadius = 350.f;

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Returns false if the hero can't use it right now (e.g. full health), leaving it in the world. */
	bool ApplyTo(ADriftHeroCharacter* Hero);

	FText GetToastText() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Drift|Pickup", meta = (DisplayName = "On Collected"))
	void K2_OnCollected(ADriftHeroCharacter* Hero);

	UPROPERTY(VisibleAnywhere, Category = "Drift|Pickup")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Drift|Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:

	bool UsesMagnet() const;

	FVector BaseMeshLocation;
	float Age = 0.f;
};
