// Fill out your copyright notice in the Description page of Project Settings.

#include "World/DriftPickup.h"
#include "AbilitySystem/DriftAttributeSet.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "Character/DriftHeroCharacter.h"
#include "Components/SphereComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/DriftInventoryComponent.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "UI/DriftDebugHUD.h"
#include "Weapons/DriftWeaponComponent.h"
#include "Weapons/DriftWeaponData.h"
#include "World/DriftGreybox.h"

#define LOCTEXT_NAMESPACE "Driftline"

ADriftPickup::ADriftPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(70.f);
	Collision->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = Collision;

	Mesh = DriftGreybox::CreateShape(this, TEXT("Mesh"), DriftGreybox::Cone);
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.4f));
}

void ADriftPickup::BeginPlay()
{
	Super::BeginPlay();

	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	if (!CollectibleId.IsNone() && Progression && Progression->IsCollected(CollectibleId))
	{
		Destroy();
		return;
	}

	FLinearColor Color;
	switch (Type)
	{
	case EDriftPickupType::Shards:		Color = FLinearColor(0.6f, 0.2f, 1.f); break;
	case EDriftPickupType::Ammo:		Color = FLinearColor(1.f, 0.8f, 0.1f); break;
	case EDriftPickupType::Health:		Color = FLinearColor(0.1f, 1.f, 0.3f); break;
	case EDriftPickupType::Weapon:		Color = FLinearColor(0.2f, 0.7f, 1.f); break;
	case EDriftPickupType::Key:			Color = FLinearColor(1.f, 0.2f, 0.2f); break;
	default:							Color = FLinearColor(1.f, 0.5f, 0.f); break;
	}
	DriftGreybox::Tint(Mesh, Color);
	if (Type == EDriftPickupType::DrivePart)
	{
		Mesh->SetRelativeScale3D(FVector(0.9f));
	}

	BaseMeshLocation = Mesh->GetRelativeLocation();
	Collision->OnComponentBeginOverlap.AddDynamic(this, &ADriftPickup::OnOverlap);
}

bool ADriftPickup::UsesMagnet() const
{
	return MagnetRadius > 0.f && (Type == EDriftPickupType::Shards || Type == EDriftPickupType::Ammo || Type == EDriftPickupType::Health);
}

void ADriftPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	Mesh->SetRelativeLocation(BaseMeshLocation + FVector(0.f, 0.f, FMath::Sin(Age * 3.f) * 10.f));
	Mesh->AddRelativeRotation(FRotator(0.f, 120.f * DeltaSeconds, 0.f));

	if (!UsesMagnet())
	{
		return;
	}

	// Drift toward the closest living hero within range (co-op safe: any hero, not just player 0).
	const ADriftHeroCharacter* Closest = nullptr;
	float ClosestDist = MagnetRadius;
	for (TActorIterator<ADriftHeroCharacter> It(GetWorld()); It; ++It)
	{
		const float Dist = FVector::Dist(It->GetActorLocation(), GetActorLocation());
		if (Dist < ClosestDist && !It->IsDead())
		{
			ClosestDist = Dist;
			Closest = *It;
		}
	}

	if (Closest)
	{
		const float Speed = FMath::GetMappedRangeValueClamped(FVector2D(MagnetRadius, 0.f), FVector2D(300.f, 1200.f), ClosestDist);
		SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(), Closest->GetActorLocation(), DeltaSeconds, Speed));
	}
}

void ADriftPickup::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ADriftHeroCharacter* Hero = Cast<ADriftHeroCharacter>(OtherActor);
	if (!Hero || Hero->IsDead() || !ApplyTo(Hero))
	{
		return;
	}

	if (!CollectibleId.IsNone())
	{
		if (UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this))
		{
			Progression->MarkCollected(CollectibleId, Type == EDriftPickupType::DrivePart);
		}
	}

	if (const APlayerController* PC = Cast<APlayerController>(Hero->GetController()))
	{
		if (ADriftDebugHUD* HUD = PC->GetHUD<ADriftDebugHUD>())
		{
			HUD->PushToast(GetToastText());
		}
	}

	K2_OnCollected(Hero);
	Destroy();
}

bool ADriftPickup::ApplyTo(ADriftHeroCharacter* Hero)
{
	UDriftInventoryComponent* Inventory = Hero->GetInventory();

	switch (Type)
	{
	case EDriftPickupType::Shards:
		if (!Inventory) return false;
		Inventory->AddShards(Amount);
		return true;

	case EDriftPickupType::Ammo:
		return Inventory && Inventory->AddAmmo(AmmoType, Amount) > 0;

	case EDriftPickupType::Health:
	{
		if (Hero->GetHealth() >= Hero->GetMaxHealth())
		{
			return false;
		}
		UAbilitySystemComponent* ASC = Hero->GetAbilitySystemComponent();
		ASC->SetNumericAttributeBase(UDriftAttributeSet::GetHealthAttribute(), FMath::Min(Hero->GetHealth() + Amount, Hero->GetMaxHealth()));
		return true;
	}

	case EDriftPickupType::Weapon:
		// Weapons belong to the hero who grabs them; already owned → convert to ammo.
		if (!Weapon) return false;
		if (!Hero->GetWeaponComponent()->AddWeapon(Weapon, true) && Inventory && Weapon->AmmoType.IsValid())
		{
			Inventory->AddAmmo(Weapon->AmmoType, 20);
		}
		return true;

	case EDriftPickupType::Key:
		if (!Inventory) return false;
		Inventory->AddKey(Key);
		return true;

	case EDriftPickupType::DrivePart:
		return true;
	}
	return false;
}

FText ADriftPickup::GetToastText() const
{
	switch (Type)
	{
	case EDriftPickupType::Shards:		return FText::Format(LOCTEXT("ToastShards", "+{0} shards"), Amount);
	case EDriftPickupType::Ammo:		return FText::Format(LOCTEXT("ToastAmmo", "+{0} {1}"), Amount, FText::FromName(AmmoType.GetTagName()));
	case EDriftPickupType::Health:		return FText::Format(LOCTEXT("ToastHealth", "+{0} health"), Amount);
	case EDriftPickupType::Weapon:		return FText::Format(LOCTEXT("ToastWeapon", "Weapon: {0}"), Weapon ? Weapon->DisplayName : FText::GetEmpty());
	case EDriftPickupType::Key:			return FText::Format(LOCTEXT("ToastKey", "Key: {0}"), FText::FromName(Key.GetTagName()));
	case EDriftPickupType::DrivePart:	return LOCTEXT("ToastDrivePart", "Drive part recovered!");
	}
	return FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
