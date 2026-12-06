// Fill out your copyright notice in the Description page of Project Settings.

#include "World/DriftLandingPad.h"
#include "Components/BoxComponent.h"
#include "Core/DriftGameMode.h"
#include "Core/DriftPlayerController.h"
#include "GameFramework/Pawn.h"
#include "Progression/DriftPlanetData.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "UI/DriftDebugHUD.h"
#include "World/DriftGreybox.h"

#define LOCTEXT_NAMESPACE "Driftline"

// --- Landing pad ------------------------------------------------------------------------------------------------

ADriftLandingPad::ADriftLandingPad()
{
	SpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SpawnPoint"));
	RootComponent = SpawnPoint;

	// The actor origin is where a hero's capsule centre spawns, so the platform sits just below it.
	Platform = DriftGreybox::CreateShape(this, TEXT("Platform"), DriftGreybox::Cylinder);
	Platform->SetupAttachment(SpawnPoint);
	Platform->SetRelativeLocation(FVector(0.f, 0.f, -100.f));
	Platform->SetRelativeScale3D(FVector(4.f, 4.f, 0.2f));
}

void ADriftLandingPad::Interact_Implementation(APawn* Interactor)
{
	if (ADriftPlayerController* PC = Interactor ? Cast<ADriftPlayerController>(Interactor->GetController()) : nullptr)
	{
		PC->OpenLandingPadMenu(this);
	}
}

FText ADriftLandingPad::GetInteractPrompt_Implementation() const
{
	return LOCTEXT("PadPrompt", "Swap hero");
}

// --- Travel beacon ----------------------------------------------------------------------------------------------

ADriftTravelBeacon::ADriftTravelBeacon()
{
	Mesh = DriftGreybox::CreateShape(this, TEXT("Mesh"), DriftGreybox::Cone);
	Mesh->SetRelativeScale3D(FVector(1.f, 1.f, 2.f));
	RootComponent = Mesh;
}

void ADriftTravelBeacon::BeginPlay()
{
	Super::BeginPlay();
	DriftGreybox::Tint(Mesh, Destination ? Destination->MapColor : FLinearColor(0.2f, 1.f, 0.9f));
}

bool ADriftTravelBeacon::CanInteract_Implementation(APawn* Interactor) const
{
	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	return !Destination || (Progression && Progression->IsPlanetUnlocked(Destination));
}

void ADriftTravelBeacon::Interact_Implementation(APawn* Interactor)
{
	UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	ADriftPlayerController* PC = Interactor ? Cast<ADriftPlayerController>(Interactor->GetController()) : nullptr;
	if (!Progression)
	{
		return;
	}

	const bool bOnShip = GetWorld()->GetAuthGameMode<ADriftHubGameMode>() != nullptr;
	if (bOnShip && bOpenGalaxyMap && PC && PC->OpenGalaxyMap())
	{
		return;
	}

	if (Destination)
	{
		Progression->TravelToPlanet(Destination);
	}
	else if (!bOnShip)
	{
		Progression->ReturnToShip();
	}
	else if (PC)
	{
		if (ADriftDebugHUD* HUD = PC->GetHUD<ADriftDebugHUD>())
		{
			HUD->PushToast(LOCTEXT("NoGalaxyMap", "No destination set and no galaxy map widget assigned"));
		}
	}
}

FText ADriftTravelBeacon::GetInteractPrompt_Implementation() const
{
	if (Destination)
	{
		return FText::Format(LOCTEXT("BeaconTravel", "Travel to {0}"), Destination->DisplayName);
	}
	return GetWorld()->GetAuthGameMode<ADriftHubGameMode>() ? LOCTEXT("BeaconGalaxy", "Galaxy map") : LOCTEXT("BeaconShip", "Return to ship");
}

// --- Checkpoint -------------------------------------------------------------------------------------------------

ADriftCheckpoint::ADriftCheckpoint()
{
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(150.f, 150.f, 120.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = Trigger;

	Marker = DriftGreybox::CreateShape(this, TEXT("Marker"), DriftGreybox::Cylinder);
	Marker->SetupAttachment(Trigger);
	Marker->SetRelativeLocation(FVector(0.f, 0.f, -115.f));
	Marker->SetRelativeScale3D(FVector(2.f, 2.f, 0.05f));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADriftCheckpoint::BeginPlay()
{
	Super::BeginPlay();
	DriftGreybox::Tint(Marker, FLinearColor(0.3f, 0.3f, 0.3f));
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ADriftCheckpoint::OnOverlap);
}

void ADriftCheckpoint::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller || !Controller->IsPlayerController() || ActivatedBy.Contains(Controller))
	{
		return;
	}

	ActivatedBy.Add(Controller);
	if (ADriftGameMode* GameMode = GetWorld()->GetAuthGameMode<ADriftGameMode>())
	{
		GameMode->SetCheckpoint(Controller, GetActorTransform());
	}
	if (UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this))
	{
		Progression->SaveToDisk();
	}

	DriftGreybox::Tint(Marker, FLinearColor(0.2f, 1.f, 0.4f));
	if (ADriftDebugHUD* HUD = Cast<APlayerController>(Controller)->GetHUD<ADriftDebugHUD>())
	{
		HUD->PushToast(LOCTEXT("Checkpoint", "Checkpoint"));
	}
}

#undef LOCTEXT_NAMESPACE
