// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/DriftCharacterBase.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "AbilitySystem/DriftAttributeSet.h"
#include "Character/DriftCharacterMovementComponent.h"
#include "Weapons/DriftWeaponComponent.h"
#include "DriftGameplayTags.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"

ADriftCharacterBase::ADriftCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UDriftCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystemComponent = CreateDefaultSubobject<UDriftAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UDriftAttributeSet>(TEXT("AttributeSet"));
	WeaponComponent = CreateDefaultSubobject<UDriftWeaponComponent>(TEXT("WeaponComponent"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.75f));
	if (CylinderMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderMesh.Object);
	}

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 720.f, 0.f);
	GetCharacterMovement()->JumpZVelocity = 650.f;
	GetCharacterMovement()->AirControl = 0.6f;
	GetCharacterMovement()->MaxWalkSpeed = 550.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->GravityScale = 1.6f;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}

UAbilitySystemComponent* ADriftCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ADriftCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (GetMesh() && GetMesh()->GetSkinnedAsset())
	{
		BodyMesh->SetVisibility(false);
	}

	AttributeSet->OnDamaged.AddUObject(this, &ADriftCharacterBase::HandleDamaged);
}

void ADriftCharacterBase::InitAbilityActorInfo()
{
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
}

bool ADriftCharacterBase::IsDead() const
{
	return AbilitySystemComponent->HasMatchingGameplayTag(DriftTags::State_Dead);
}

float ADriftCharacterBase::GetHealth() const { return AttributeSet->GetHealth(); }
float ADriftCharacterBase::GetMaxHealth() const { return AttributeSet->GetMaxHealth(); }
float ADriftCharacterBase::GetShield() const { return AttributeSet->GetShield(); }
float ADriftCharacterBase::GetMaxShield() const { return AttributeSet->GetMaxShield(); }

FVector ADriftCharacterBase::GetMuzzleLocation() const
{
	static const FName MuzzleSocket(TEXT("Muzzle"));
	if (BodyMesh->DoesSocketExist(MuzzleSocket))
	{
		return BodyMesh->GetSocketLocation(MuzzleSocket);
	}
	return GetActorLocation() + GetActorForwardVector() * (GetCapsuleComponent()->GetScaledCapsuleRadius() + 20.f) + FVector(0.f, 0.f, 30.f);
}

void ADriftCharacterBase::SetBodyColor(const FLinearColor& Color)
{
	if (UMaterialInstanceDynamic* MID = BodyMesh->CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void ADriftCharacterBase::HandleDamaged(AActor* DamageInstigator, float Damage, float NewHealth)
{
	OnDamaged.Broadcast(this, DamageInstigator, Damage);

	if (NewHealth <= 0.f && !IsDead())
	{
		HandleDeath(DamageInstigator);
	}
}

void ADriftCharacterBase::HandleDeath(AActor* Killer)
{
	AbilitySystemComponent->AddLooseGameplayTag(DriftTags::State_Dead);
	AbilitySystemComponent->CancelAllAbilities();
	WeaponComponent->StopFiring();

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));

	OnDeath.Broadcast(this, Killer);
	K2_OnDeath(Killer);

	SetLifeSpan(CorpseLifeSpan);
}

void ADriftCharacterBase::Jump()
{
	if (!CanJump() && GetCharacterMovement()->IsFalling())
	{
		BufferedJumpTime = GetWorld()->GetTimeSeconds();
	}
	Super::Jump();
}

void ADriftCharacterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	bCoyoteJumpAvailable = false;
	if (BufferedJumpTime >= 0.0 && GetWorld()->GetTimeSeconds() - BufferedJumpTime <= JumpBufferTime)
	{
		BufferedJumpTime = -1.0;
		// Movement mode is only switched to walking after Landed returns, so jump on the next tick.
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			StopJumping();
			Jump();
		}));
	}
}

void ADriftCharacterBase::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	bCoyoteJumpAvailable = false;
}

bool ADriftCharacterBase::CanJumpInternal_Implementation() const
{
	if (IsDead())
	{
		return false;
	}

	if (Super::CanJumpInternal_Implementation())
	{
		return true;
	}

	// Coyote time: still allow the first jump shortly after walking off a ledge.
	return bCoyoteJumpAvailable && GetCharacterMovement()->IsFalling() && GetWorld()->GetTimeSeconds() - LeftGroundTime <= CoyoteTime;
}

void ADriftCharacterBase::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	if (PrevMovementMode == MOVE_Walking && GetCharacterMovement()->IsFalling() && !bWasJumping)
	{
		LeftGroundTime = GetWorld()->GetTimeSeconds();
		bCoyoteJumpAvailable = true;
	}
}
