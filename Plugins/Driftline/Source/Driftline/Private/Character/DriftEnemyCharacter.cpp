// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/DriftEnemyCharacter.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "AbilitySystem/DriftAttributeSet.h"
#include "AI/DriftAIController.h"
#include "Components/CapsuleComponent.h"
#include "DriftGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Weapons/DriftWeaponComponent.h"
#include "Weapons/DriftWeaponData.h"

ADriftEnemyCharacter::ADriftEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AIControllerClass = ADriftAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	PickupClass = ADriftPickup::StaticClass();

	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
}

const UDriftEnemyData* ADriftEnemyCharacter::GetEnemyDataOrDefault() const
{
	return EnemyData ? EnemyData.Get() : GetDefault<UDriftEnemyData>();
}

void ADriftEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	InitAbilityActorInfo();

	const UDriftEnemyData* Data = GetEnemyDataOrDefault();
	AbilitySystemComponent->SetNumericAttributeBase(UDriftAttributeSet::GetMaxHealthAttribute(), Data->MaxHealth);
	AbilitySystemComponent->SetNumericAttributeBase(UDriftAttributeSet::GetHealthAttribute(), Data->MaxHealth);
	GetCharacterMovement()->MaxWalkSpeed = Data->MoveSpeed;
	WeaponComponent->AdditionalSpread = Data->AimError;

	if (Data->Weapon)
	{
		WeaponComponent->AddWeapon(Data->Weapon, true);
	}
	else
	{
		UDriftWeaponData* Blaster = NewObject<UDriftWeaponData>(this, TEXT("DefaultEnemyBlaster"));
		Blaster->FireRate = 3.f;
		Blaster->Damage = 6.f;
		Blaster->TracerColor = FLinearColor(1.f, 0.2f, 0.6f);
		WeaponComponent->AddWeapon(Blaster, true);
	}

	if (!FMath::IsNearlyEqual(Data->BodyScale, 1.f))
	{
		SetActorScale3D(FVector(Data->BodyScale));
	}
	SetBodyColor(Data->BodyColor);
}

void ADriftEnemyCharacter::HandleDeath(AActor* Killer)
{
	Super::HandleDeath(Killer);

	if (AController* AIController = GetController())
	{
		AIController->UnPossess();
	}
	SpawnLoot();
}

void ADriftEnemyCharacter::SpawnLoot()
{
	if (!PickupClass)
	{
		return;
	}

	const UDriftEnemyData* Data = GetEnemyDataOrDefault();
	TArray<FDriftLootEntry> Loot = Data->Loot;
	if (!EnemyData)
	{
		// Without data, drop a few shards so the loop is visible in a bare test map.
		FDriftLootEntry Shards;
		Shards.Amount = 3;
		Loot.Add(Shards);
	}

	for (const FDriftLootEntry& Entry : Loot)
	{
		if (FMath::FRand() > Entry.Chance)
		{
			continue;
		}

		const FVector Offset(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), 0.f);
		FTransform SpawnTransform(GetActorLocation() + Offset);
		ADriftPickup* Pickup = GetWorld()->SpawnActorDeferred<ADriftPickup>(PickupClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Pickup)
		{
			Pickup->Type = Entry.Type;
			Pickup->Amount = Entry.Amount;
			Pickup->AmmoType = Entry.AmmoType;
			Pickup->FinishSpawning(SpawnTransform);
		}
	}
}
