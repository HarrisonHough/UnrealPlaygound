// Fill out your copyright notice in the Description page of Project Settings.

#include "World/DriftSurvivorPod.h"
#include "GameFramework/PlayerController.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "UI/DriftDebugHUD.h"
#include "World/DriftGreybox.h"

#define LOCTEXT_NAMESPACE "Driftline"

ADriftSurvivorPod::ADriftSurvivorPod()
{
	Pod = DriftGreybox::CreateShape(this, TEXT("Pod"), DriftGreybox::Cylinder);
	Pod->SetRelativeScale3D(FVector(1.2f, 1.2f, 0.3f));
	RootComponent = Pod;

	Survivor = DriftGreybox::CreateShape(this, TEXT("Survivor"), DriftGreybox::Cylinder);
	Survivor->SetupAttachment(Pod);
	Survivor->SetAbsolute(false, false, true);
	Survivor->SetRelativeLocation(FVector(0.f, 0.f, 250.f));
	Survivor->SetWorldScale3D(FVector(0.4f, 0.4f, 0.9f));
	Survivor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADriftSurvivorPod::BeginPlay()
{
	Super::BeginPlay();

	DriftGreybox::Tint(Pod, FLinearColor(0.6f, 0.9f, 1.f));
	DriftGreybox::Tint(Survivor, FLinearColor(1.f, 0.85f, 0.6f));

	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	if (Progression && Progression->IsSurvivorRescued(SurvivorId))
	{
		SetRescuedVisuals();
	}
}

void ADriftSurvivorPod::SetRescuedVisuals()
{
	bRescued = true;
	Survivor->SetVisibility(false);
}

bool ADriftSurvivorPod::CanInteract_Implementation(APawn* Interactor) const
{
	return !bRescued;
}

void ADriftSurvivorPod::Interact_Implementation(APawn* Interactor)
{
	if (bRescued)
	{
		return;
	}

	if (UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this))
	{
		Progression->RescueSurvivor(SurvivorId);
	}
	SetRescuedVisuals();

	if (const APlayerController* PC = Interactor ? Cast<APlayerController>(Interactor->GetController()) : nullptr)
	{
		if (ADriftDebugHUD* HUD = PC->GetHUD<ADriftDebugHUD>())
		{
			HUD->PushToast(SurvivorName.IsEmpty() ? LOCTEXT("Rescued", "Survivor rescued!") : FText::Format(LOCTEXT("RescuedNamed", "{0} rescued!"), SurvivorName));
		}
	}

	K2_OnRescued(Interactor);
}

FText ADriftSurvivorPod::GetInteractPrompt_Implementation() const
{
	return LOCTEXT("PodPrompt", "Rescue survivor");
}

#undef LOCTEXT_NAMESPACE
