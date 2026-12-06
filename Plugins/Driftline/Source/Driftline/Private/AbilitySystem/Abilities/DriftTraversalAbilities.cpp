// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/Abilities/DriftTraversalAbilities.h"
#include "Character/DriftHeroCharacter.h"
#include "DrawDebugHelpers.h"
#include "DriftCombatLibrary.h"
#include "DriftGameplayTags.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "World/DriftTraversalActors.h"

// --- Grapple ----------------------------------------------------------------------------------------------------

UDriftGA_Grapple::UDriftGA_Grapple()
{
	DefaultInputTag = DriftTags::InputTag_Ability_Primary;
	ActivationRequiredTags.AddTag(DriftTags::Traversal_Grapple);
}

void UDriftGA_Grapple::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ADriftHeroCharacter* Hero = GetDriftHero();
	AController* Controller = Hero ? Hero->GetController() : nullptr;
	if (!Controller)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const float CosCone = FMath::Cos(FMath::DegreesToRadians(AimConeDegrees));

	ADriftGrapplePoint* Best = nullptr;
	float BestDot = CosCone;
	for (TActorIterator<ADriftGrapplePoint> It(GetWorld()); It; ++It)
	{
		const FVector PointLocation = It->GetActorLocation();
		if (FVector::Dist(PointLocation, Hero->GetActorLocation()) > Range)
		{
			continue;
		}

		const float Dot = FVector::DotProduct(ViewRotation.Vector(), (PointLocation - ViewLocation).GetSafeNormal());
		if (Dot <= BestDot)
		{
			continue;
		}

		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftGrapple), false, Hero);
		Params.AddIgnoredActor(*It);
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Hero->GetActorLocation(), PointLocation, ECC_Visibility, Params))
		{
			Best = *It;
			BestDot = Dot;
		}
	}

	if (Best)
	{
		const FVector ToPoint = Best->GetLandingLocation() - Hero->GetActorLocation();
		Hero->LaunchCharacter(ToPoint.GetSafeNormal() * PullSpeed + FVector(0.f, 0.f, 350.f), true, true);
		DrawDebugLine(GetWorld(), Hero->GetActorLocation(), Best->GetActorLocation(), FColor::Yellow, false, 0.35f, 0, 3.f);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, Best == nullptr);
}

// --- Air dash ---------------------------------------------------------------------------------------------------

UDriftGA_AirDash::UDriftGA_AirDash()
{
	DefaultInputTag = DriftTags::InputTag_Ability_Secondary;
}

bool UDriftGA_AirDash::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const ACharacter* Character = ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return Character && Character->GetCharacterMovement()->IsFalling() && !bUsedThisJump
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UDriftGA_AirDash::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (ADriftCharacterBase* Character = GetDriftCharacter())
	{
		FVector Direction = Character->GetLastMovementInputVector().GetSafeNormal2D();
		if (Direction.IsNearlyZero())
		{
			Direction = Character->GetActorForwardVector();
		}
		Character->LaunchCharacter(Direction * DashSpeed + FVector(0.f, 0.f, 200.f), true, true);

		bUsedThisJump = true;
		Character->LandedDelegate.AddUniqueDynamic(this, &UDriftGA_AirDash::OnLanded);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UDriftGA_AirDash::OnLanded(const FHitResult& Hit)
{
	bUsedThisJump = false;
}

// --- Ground slam ------------------------------------------------------------------------------------------------

UDriftGA_GroundSlam::UDriftGA_GroundSlam()
{
	DefaultInputTag = DriftTags::InputTag_Ability_Primary;
}

void UDriftGA_GroundSlam::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ADriftCharacterBase* Character = GetDriftCharacter();
	if (!Character)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	Character->LandedDelegate.AddUniqueDynamic(this, &UDriftGA_GroundSlam::OnLanded);

	if (Character->GetCharacterMovement()->IsFalling())
	{
		Slam();
	}
	else
	{
		// From the ground: short hop, then slam.
		Character->LaunchCharacter(FVector(0.f, 0.f, HopVelocity), false, true);
		GetWorld()->GetTimerManager().SetTimer(SlamTimer, FTimerDelegate::CreateUObject(this, &UDriftGA_GroundSlam::Slam), 0.3f, false);
	}

	// Safety net in case we never land (e.g. slamming into a pit).
	EndAfterDelay(4.f);
}

void UDriftGA_GroundSlam::Slam()
{
	if (ADriftCharacterBase* Character = GetDriftCharacter())
	{
		Character->LaunchCharacter(FVector(0.f, 0.f, -SlamVelocity), true, true);
	}
}

void UDriftGA_GroundSlam::OnLanded(const FHitResult& Hit)
{
	if (!IsActive() || GetWorld()->GetTimerManager().IsTimerActive(SlamTimer))
	{
		return;
	}

	ADriftCharacterBase* Character = GetDriftCharacter();
	const FVector Origin = Character->GetActorLocation();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftSlam), false, Character);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeSphere(Radius), Params);

	TSet<AActor*> Hit_Actors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || Hit_Actors.Contains(Actor))
		{
			continue;
		}
		Hit_Actors.Add(Actor);

		if (ADriftBreakable* Breakable = Cast<ADriftBreakable>(Actor))
		{
			Breakable->Break();
		}
		else if (const ADriftCharacterBase* Other = Cast<ADriftCharacterBase>(Actor); Other && !Other->IsPlayerTeam())
		{
			UDriftCombatLibrary::ApplyDamage(Character, Actor, Damage);
		}
	}

	DrawDebugSphere(GetWorld(), Origin, Radius, 16, FColor::Orange, false, 0.4f);
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UDriftGA_GroundSlam::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	GetWorld()->GetTimerManager().ClearTimer(SlamTimer);
	if (ADriftCharacterBase* Character = GetDriftCharacter())
	{
		Character->LandedDelegate.RemoveDynamic(this, &UDriftGA_GroundSlam::OnLanded);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Hover ------------------------------------------------------------------------------------------------------

UDriftGA_Hover::UDriftGA_Hover()
{
	ActivationPolicy = EDriftAbilityActivationPolicy::WhileInputHeld;
	DefaultInputTag = DriftTags::InputTag_Ability_Primary;

	FGameplayTagContainer Tags;
	Tags.AddTag(DriftTags::State_Hovering);
	ActivationOwnedTags = Tags;
}

void UDriftGA_Hover::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ADriftCharacterBase* Character = GetDriftCharacter();
	if (!Character)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	SavedGravityScale = Movement->GravityScale;
	Movement->GravityScale = HoverGravityScale;
	if (Movement->Velocity.Z < -MaxFallSpeed)
	{
		Movement->Velocity.Z = -MaxFallSpeed;
	}

	EndAfterDelay(MaxDuration);
}

void UDriftGA_Hover::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ADriftCharacterBase* Character = GetDriftCharacter())
	{
		Character->GetCharacterMovement()->GravityScale = SavedGravityScale;
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Phase ------------------------------------------------------------------------------------------------------

UDriftGA_Phase::UDriftGA_Phase()
{
	DefaultInputTag = DriftTags::InputTag_Ability_Secondary;
	ActivationRequiredTags.AddTag(DriftTags::Traversal_Phase);

	FGameplayTagContainer Tags;
	Tags.AddTag(DriftTags::State_Phasing);
	ActivationOwnedTags = Tags;
}

void UDriftGA_Phase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	EndAfterDelay(Duration);
}
