// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/DriftHeroCharacter.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/DriftCommonAbilities.h"
#include "Camera/CameraComponent.h"
#include "Camera/DriftCameraModeComponent.h"
#include "Camera/DriftTargetingComponent.h"
#include "Character/DriftHeroData.h"
#include "Components/CapsuleComponent.h"
#include "Core/DriftGameMode.h"
#include "Core/DriftPlayerState.h"
#include "Driftline.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Inventory/DriftInventoryComponent.h"
#include "Weapons/DriftWeaponComponent.h"
#include "Weapons/DriftWeaponData.h"
#include "World/DriftInteractable.h"

ADriftHeroCharacter::ADriftHeroCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 420.f;
	SpringArm->SocketOffset = FVector(0.f, 0.f, 60.f);
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 12.f;
	SpringArm->ProbeSize = 14.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	CameraModeComponent = CreateDefaultSubobject<UDriftCameraModeComponent>(TEXT("CameraModeComponent"));
	TargetingComponent = CreateDefaultSubobject<UDriftTargetingComponent>(TEXT("TargetingComponent"));

	CommonAbilities = {
		UDriftGA_FireWeapon::StaticClass(),
		UDriftGA_Aim::StaticClass(),
		UDriftGA_Dodge::StaticClass(),
		UDriftGA_Interact::StaticClass()
	};
}

void ADriftHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HeroData)
	{
		SetBodyColor(HeroData->BodyColor);
	}
}

void ADriftHeroCharacter::SetHeroData(const UDriftHeroData* InHeroData)
{
	check(!bHeroDataApplied);
	HeroData = InHeroData;
	if (HeroData && HasActorBegunPlay())
	{
		SetBodyColor(HeroData->BodyColor);
	}
}

void ADriftHeroCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InitAbilityActorInfo();
	ApplyHeroData();
}

void ADriftHeroCharacter::UnPossessed()
{
	AbilitySystemComponent->ClearAbilityInput();
	WeaponComponent->StopFiring();
	Super::UnPossessed();
}

void ADriftHeroCharacter::ApplyHeroData()
{
	if (bHeroDataApplied)
	{
		return;
	}
	bHeroDataApplied = true;

	for (const TSubclassOf<UDriftGameplayAbility>& AbilityClass : CommonAbilities)
	{
		if (AbilityClass)
		{
			FGameplayAbilitySpec Spec(AbilityClass, 1, INDEX_NONE, this);
			Spec.GetDynamicSpecSourceTags().AddTag(AbilityClass.GetDefaultObject()->GetDefaultInputTag());
			GrantedHandles.AbilityHandles.Add(AbilitySystemComponent->GiveAbility(Spec));
		}
	}

	if (!HeroData)
	{
		GiveFallbackWeaponIfUnarmed();
		return;
	}

	for (const UDriftAbilitySet* Set : HeroData->AbilitySets)
	{
		if (Set)
		{
			Set->GiveToAbilitySystem(AbilitySystemComponent, &GrantedHandles, this);
		}
	}

	for (UDriftWeaponData* Weapon : HeroData->StartingWeapons)
	{
		WeaponComponent->AddWeapon(Weapon, false);
	}
	GiveFallbackWeaponIfUnarmed();

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = HeroData->MaxWalkSpeed;
	Movement->JumpZVelocity = HeroData->JumpZVelocity;

	if (!FMath::IsNearlyEqual(HeroData->BodyScale, 1.f))
	{
		UCapsuleComponent* Capsule = GetCapsuleComponent();
		Capsule->SetCapsuleSize(Capsule->GetUnscaledCapsuleRadius() * HeroData->BodyScale, Capsule->GetUnscaledCapsuleHalfHeight() * HeroData->BodyScale);
		BodyMesh->SetRelativeScale3D(BodyMesh->GetRelativeScale3D() * HeroData->BodyScale);
	}

	SetBodyColor(HeroData->BodyColor);

	UE_LOG(LogDriftline, Log, TEXT("Hero %s ready: %d abilities, %d weapons, tags [%s]"), *HeroData->HeroId.ToString(),
		AbilitySystemComponent->GetActivatableAbilities().Num(), WeaponComponent->GetWeapons().Num(),
		*AbilitySystemComponent->GetOwnedGameplayTags().ToStringSimple());
}

void ADriftHeroCharacter::GiveFallbackWeaponIfUnarmed()
{
	// Heroes without data (e.g. dropped straight into a test map) still get an infinite-ammo sidearm.
	if (WeaponComponent->GetWeapons().Num() == 0)
	{
		UDriftWeaponData* Sidearm = NewObject<UDriftWeaponData>(this, TEXT("DefaultSidearm"));
		Sidearm->DisplayName = NSLOCTEXT("Driftline", "DefaultSidearm", "Sidearm");
		WeaponComponent->AddWeapon(Sidearm, true);
	}
}

UDriftInventoryComponent* ADriftHeroCharacter::GetInventory() const
{
	const APlayerState* PS = GetPlayerState();
	return PS ? PS->FindComponentByClass<UDriftInventoryComponent>() : nullptr;
}

AActor* ADriftHeroCharacter::FindBestInteractable() const
{
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftInteract), false, this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeSphere(InteractRadius), Params);

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!Candidate || !Candidate->Implements<UDriftInteractable>())
		{
			continue;
		}
		if (!IDriftInteractable::Execute_CanInteract(Candidate, const_cast<ADriftHeroCharacter*>(this)))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}
	return Best;
}

void ADriftHeroCharacter::HandleDeath(AActor* Killer)
{
	AController* OwningController = GetController();
	Super::HandleDeath(Killer);

	if (ADriftGameMode* GameMode = GetWorld()->GetAuthGameMode<ADriftGameMode>())
	{
		GameMode->RequestRespawn(OwningController, RespawnDelay);
	}
}
