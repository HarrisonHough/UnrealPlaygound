// Fill out your copyright notice in the Description page of Project Settings.

#include "Weapons/DriftWeaponComponent.h"
#include "Camera/DriftTargetingComponent.h"
#include "Character/DriftCharacterBase.h"
#include "DriftCombatLibrary.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/PlayerState.h"
#include "Inventory/DriftInventoryComponent.h"
#include "TimerManager.h"
#include "Weapons/DriftProjectile.h"
#include "Weapons/DriftWeaponData.h"

UDriftWeaponComponent::UDriftWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UDriftWeaponComponent::AddWeapon(UDriftWeaponData* Weapon, bool bEquip)
{
	if (!Weapon)
	{
		return false;
	}

	int32 Index = Weapons.IndexOfByKey(Weapon);
	const bool bIsNew = Index == INDEX_NONE;
	if (bIsNew)
	{
		Index = Weapons.Add(Weapon);
	}

	if (bEquip || CurrentIndex == INDEX_NONE)
	{
		EquipWeapon(Index);
	}
	return bIsNew;
}

void UDriftWeaponComponent::EquipWeapon(int32 Index)
{
	if (!Weapons.IsValidIndex(Index) || Index == CurrentIndex)
	{
		return;
	}

	const bool bWasFiring = GetWorld()->GetTimerManager().IsTimerActive(AutoFireTimer);
	StopFiring();
	CurrentIndex = Index;
	OnWeaponChanged.Broadcast(Weapons[CurrentIndex]);

	if (bWasFiring)
	{
		StartFiring();
	}
}

void UDriftWeaponComponent::CycleWeapon(int32 Direction)
{
	if (Weapons.Num() > 1)
	{
		EquipWeapon((CurrentIndex + (Direction >= 0 ? 1 : -1) + Weapons.Num()) % Weapons.Num());
	}
}

UDriftWeaponData* UDriftWeaponComponent::GetCurrentWeapon() const
{
	return Weapons.IsValidIndex(CurrentIndex) ? Weapons[CurrentIndex] : nullptr;
}

UDriftInventoryComponent* UDriftWeaponComponent::GetInventory() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerState* PS = Pawn ? Pawn->GetPlayerState() : nullptr;
	return PS ? PS->FindComponentByClass<UDriftInventoryComponent>() : nullptr;
}

int32 UDriftWeaponComponent::GetCurrentAmmo() const
{
	const UDriftWeaponData* Weapon = GetCurrentWeapon();
	const UDriftInventoryComponent* Inventory = GetInventory();
	if (!Weapon || !Weapon->AmmoType.IsValid() || !Inventory)
	{
		return -1;
	}
	return Inventory->GetAmmo(Weapon->AmmoType);
}

void UDriftWeaponComponent::StartFiring()
{
	const UDriftWeaponData* Weapon = GetCurrentWeapon();
	if (!Weapon)
	{
		return;
	}

	const float Interval = 1.f / Weapon->FireRate;
	const double Now = GetWorld()->GetTimeSeconds();
	const float Wait = FMath::Max(0.f, static_cast<float>(LastFireTime + Interval - Now));

	if (Weapon->FireMode == EDriftFireMode::SemiAuto)
	{
		if (Wait <= 0.f)
		{
			FireOnce();
		}
		return;
	}

	// Full auto: respect the cooldown from the previous burst, then keep firing until StopFiring.
	GetWorld()->GetTimerManager().SetTimer(AutoFireTimer, this, &UDriftWeaponComponent::FireOnce, Interval, true, Wait > 0.f ? Wait : Interval);
	if (Wait <= 0.f)
	{
		FireOnce();
	}
}

void UDriftWeaponComponent::StopFiring()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoFireTimer);
	}
}

void UDriftWeaponComponent::FireOnce()
{
	const UDriftWeaponData* Weapon = GetCurrentWeapon();
	ADriftCharacterBase* Character = Cast<ADriftCharacterBase>(GetOwner());
	if (!Weapon || !Character || Character->IsDead())
	{
		StopFiring();
		return;
	}

	if (UDriftInventoryComponent* Inventory = GetInventory(); Inventory && Weapon->AmmoType.IsValid())
	{
		if (!Inventory->ConsumeAmmo(Weapon->AmmoType, Weapon->AmmoPerShot))
		{
			StopFiring();
			return;
		}
	}

	LastFireTime = GetWorld()->GetTimeSeconds();

	const FVector Muzzle = Character->GetMuzzleLocation();
	const FVector BaseDirection = (ComputeAimPoint(Weapon, Muzzle) - Muzzle).GetSafeNormal();
	const float HalfConeRad = FMath::DegreesToRadians(Weapon->SpreadDegrees + AdditionalSpread);

	for (int32 Pellet = 0; Pellet < Weapon->PelletCount; ++Pellet)
	{
		const FVector Direction = HalfConeRad > 0.f ? FMath::VRandCone(BaseDirection, HalfConeRad) : BaseDirection;
		if (Weapon->bHitscan || !Weapon->ProjectileClass)
		{
			FireHitscan(Weapon, Muzzle, Direction);
		}
		else
		{
			FireProjectile(Weapon, Muzzle, Direction);
		}
	}

	OnWeaponFired.Broadcast(const_cast<UDriftWeaponData*>(Weapon));
}

FVector UDriftWeaponComponent::ComputeAimPoint(const UDriftWeaponData* Weapon, const FVector& Muzzle) const
{
	if (const ADriftCharacterBase* Target = Cast<ADriftCharacterBase>(AimTarget.Get()))
	{
		return Target->GetAimTargetLocation();
	}

	const APawn* Pawn = Cast<APawn>(GetOwner());
	AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller || !Controller->IsPlayerController())
	{
		return Muzzle + GetOwner()->GetActorForwardVector() * Weapon->Range;
	}

	// Lock-on and aim assist take priority over the raw crosshair.
	if (const UDriftTargetingComponent* Targeting = GetOwner()->FindComponentByClass<UDriftTargetingComponent>())
	{
		AActor* AssistTarget = Targeting->GetLockedTarget();
		if (!AssistTarget)
		{
			AssistTarget = Targeting->FindAimAssistTarget(Weapon->AimAssistConeDegrees, Weapon->Range);
		}
		if (const ADriftCharacterBase* AssistCharacter = Cast<ADriftCharacterBase>(AssistTarget))
		{
			return AssistCharacter->GetAimTargetLocation();
		}
	}

	// Trace from the camera through the crosshair to find what the player is pointing at.
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * Weapon->Range;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftAimTrace), false, GetOwner());
	FCollisionObjectQueryParams ObjectParams(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, ViewLocation, TraceEnd, ObjectParams, Params))
	{
		return Hit.ImpactPoint;
	}
	return TraceEnd;
}

void UDriftWeaponComponent::FireHitscan(const UDriftWeaponData* Weapon, const FVector& Muzzle, const FVector& Direction)
{
	const FVector End = Muzzle + Direction * Weapon->Range;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftHitscan), false, GetOwner());
	FCollisionObjectQueryParams ObjectParams(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	const bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, Muzzle, End, ObjectParams, Params);

	if (bHit && Hit.GetActor())
	{
		UDriftCombatLibrary::ApplyDamage(GetOwner(), Hit.GetActor(), Weapon->Damage);
	}

	// Greybox tracer; replace with a Niagara beam once there are VFX.
	DrawDebugLine(GetWorld(), Muzzle, bHit ? Hit.ImpactPoint : End, Weapon->TracerColor.ToFColor(true), false, 0.08f, 0, 1.5f);
}

void UDriftWeaponComponent::FireProjectile(const UDriftWeaponData* Weapon, const FVector& Muzzle, const FVector& Direction)
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Cast<APawn>(GetOwner());
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ADriftProjectile* Projectile = GetWorld()->SpawnActor<ADriftProjectile>(Weapon->ProjectileClass, Muzzle, Direction.Rotation(), SpawnParams))
	{
		Projectile->InitProjectile(Weapon->Damage, Weapon->ProjectileSpeed, Weapon->TracerColor);
	}
}
