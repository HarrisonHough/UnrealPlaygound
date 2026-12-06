// Fill out your copyright notice in the Description page of Project Settings.

#include "Inventory/DriftInventoryComponent.h"
#include "DriftGameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "Progression/DriftSaveGame.h"

UDriftInventoryComponent::UDriftInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	MaxAmmo.Add(DriftTags::Ammo_Pulse, 300);
	MaxAmmo.Add(DriftTags::Ammo_Rivet, 60);
	MaxAmmo.Add(DriftTags::Ammo_Arc, 150);

	StartingAmmo.Add(DriftTags::Ammo_Pulse, 150);
	StartingAmmo.Add(DriftTags::Ammo_Rivet, 20);
	StartingAmmo.Add(DriftTags::Ammo_Arc, 75);
}

void UDriftInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	const UDriftSaveGame* Save = Progression ? Progression->GetSaveGame() : nullptr;
	if (Save && Save->bInventoryInitialised)
	{
		Ammo = Save->Ammo;
		Shards = Save->Shards;
	}
	else
	{
		Ammo = StartingAmmo;
	}
	Changed();
}

int32 UDriftInventoryComponent::GetAmmo(FGameplayTag AmmoType) const
{
	return Ammo.FindRef(AmmoType);
}

int32 UDriftInventoryComponent::GetMaxAmmo(FGameplayTag AmmoType) const
{
	return MaxAmmo.Contains(AmmoType) ? MaxAmmo[AmmoType] : 999;
}

bool UDriftInventoryComponent::ConsumeAmmo(FGameplayTag AmmoType, int32 Amount)
{
	int32& Current = Ammo.FindOrAdd(AmmoType);
	if (Current < Amount)
	{
		return false;
	}
	Current -= Amount;
	Changed();
	return true;
}

int32 UDriftInventoryComponent::AddAmmo(FGameplayTag AmmoType, int32 Amount)
{
	int32& Current = Ammo.FindOrAdd(AmmoType);
	const int32 Added = FMath::Clamp(GetMaxAmmo(AmmoType) - Current, 0, Amount);
	if (Added > 0)
	{
		Current += Added;
		Changed();
	}
	return Added;
}

void UDriftInventoryComponent::AddShards(int32 Amount)
{
	Shards += Amount;
	Changed();
}

bool UDriftInventoryComponent::SpendShards(int32 Amount)
{
	if (Shards < Amount)
	{
		return false;
	}
	Shards -= Amount;
	Changed();
	return true;
}

void UDriftInventoryComponent::AddKey(FGameplayTag Key)
{
	Keys.AddTag(Key);
	Changed();
}

void UDriftInventoryComponent::Changed()
{
	// Co-op note: with several local players this should write to that player's own save profile.
	if (UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this))
	{
		Progression->StoreInventory(Ammo, Shards);
	}
	OnInventoryChanged.Broadcast();
}
