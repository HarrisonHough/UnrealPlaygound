// Fill out your copyright notice in the Description page of Project Settings.

#include "World/DriftTraversalActors.h"
#include "Components/BoxComponent.h"
#include "DriftCombatLibrary.h"
#include "DriftGameplayTags.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "TimerManager.h"
#include "World/DriftGreybox.h"

#define LOCTEXT_NAMESPACE "Driftline"

// --- Grapple point ----------------------------------------------------------------------------------------------

ADriftGrapplePoint::ADriftGrapplePoint()
{
	Mesh = DriftGreybox::CreateShape(this, TEXT("Mesh"), DriftGreybox::Sphere);
	Mesh->SetRelativeScale3D(FVector(0.5f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Mesh;
}

// --- Breakable --------------------------------------------------------------------------------------------------

ADriftBreakable::ADriftBreakable()
{
	Mesh = DriftGreybox::CreateShape(this, TEXT("Mesh"), DriftGreybox::Cube);
	Mesh->SetRelativeScale3D(FVector(3.f, 3.f, 0.3f));
	RootComponent = Mesh;
}

void ADriftBreakable::Break()
{
	K2_OnBroken();
	Destroy();
}

// --- Hazard volume ----------------------------------------------------------------------------------------------

ADriftHazardVolume::ADriftHazardVolume()
{
	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	Volume->SetBoxExtent(FVector(300.f, 300.f, 150.f));
	Volume->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = Volume;

	Visual = DriftGreybox::CreateShape(this, TEXT("Visual"), DriftGreybox::Cube);
	Visual->SetupAttachment(Volume);
	Visual->SetRelativeLocation(FVector(0.f, 0.f, -145.f));
	Visual->SetRelativeScale3D(FVector(6.f, 6.f, 0.05f));
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ImmunityTags.AddTag(DriftTags::Traversal_RadiationImmune);
}

void ADriftHazardVolume::BeginPlay()
{
	Super::BeginPlay();
	DriftGreybox::Tint(Visual, FLinearColor(0.4f, 1.f, 0.1f));
	GetWorldTimerManager().SetTimer(HazardTimer, this, &ADriftHazardVolume::ApplyHazard, TickInterval, true);
}

void ADriftHazardVolume::ApplyHazard()
{
	TArray<AActor*> Overlapping;
	Volume->GetOverlappingActors(Overlapping);

	for (AActor* Actor : Overlapping)
	{
		const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Actor);
		if (ASC && !ASC->HasAnyMatchingGameplayTags(ImmunityTags))
		{
			UDriftCombatLibrary::ApplyDamage(this, Actor, DamagePerSecond * TickInterval);
		}
	}
}

// --- Mag rail ---------------------------------------------------------------------------------------------------

ADriftMagRail::ADriftMagRail()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Mesh = DriftGreybox::CreateShape(this, TEXT("Mesh"), DriftGreybox::Cylinder);
	Mesh->SetRelativeScale3D(FVector(1.2f, 1.2f, 0.1f));
	RootComponent = Mesh;

	RequiredTags.AddTag(DriftTags::Traversal_MagBoots);
}

bool ADriftMagRail::CanInteract_Implementation(APawn* Interactor) const
{
	return !Rider.IsValid() && UDriftCombatLibrary::ActorHasAllTags(Interactor, RequiredTags);
}

void ADriftMagRail::Interact_Implementation(APawn* Interactor)
{
	ACharacter* Character = Cast<ACharacter>(Interactor);
	if (!Character || !CanInteract_Implementation(Interactor))
	{
		return;
	}

	Rider = Character;
	RideStart = Character->GetActorLocation();
	RideAlpha = 0.f;
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	Character->GetCharacterMovement()->StopMovementImmediately();
	SetActorTickEnabled(true);
}

void ADriftMagRail::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ACharacter* Character = Rider.Get();
	if (!Character)
	{
		SetActorTickEnabled(false);
		return;
	}

	RideAlpha = FMath::Min(RideAlpha + DeltaSeconds / FMath::Max(TravelTime, 0.01f), 1.f);
	const FVector End = GetActorTransform().TransformPosition(EndPoint);
	Character->SetActorLocation(FMath::Lerp(RideStart, End, FMath::InterpEaseInOut(0.f, 1.f, RideAlpha, 2.f)), false);

	if (RideAlpha >= 1.f)
	{
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		Rider.Reset();
		SetActorTickEnabled(false);
	}
}

FText ADriftMagRail::GetInteractPrompt_Implementation() const
{
	return LOCTEXT("MagRailPrompt", "Engage mag-boots");
}

#undef LOCTEXT_NAMESPACE
