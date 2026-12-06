// Fill out your copyright notice in the Description page of Project Settings.

#include "World/DriftGate.h"
#include "Components/BoxComponent.h"
#include "DriftCombatLibrary.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Inventory/DriftInventoryComponent.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "World/DriftGreybox.h"

#define LOCTEXT_NAMESPACE "Driftline"

ADriftGate::ADriftGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	Blocker = DriftGreybox::CreateShape(this, TEXT("Blocker"), DriftGreybox::Cube);
	Blocker->SetRelativeScale3D(FVector(0.4f, 3.f, 3.f));
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));
	RootComponent = Blocker;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Blocker);
	Trigger->SetAbsolute(false, false, true);
	Trigger->SetBoxExtent(FVector(250.f, 170.f, 160.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void ADriftGate::BeginPlay()
{
	Super::BeginPlay();
	DriftGreybox::Tint(Blocker, Color);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &ADriftGate::OnTriggerEndOverlap);
}

bool ADriftGate::MeetsRequirements(APawn* Pawn) const
{
	if (!Pawn || !UDriftCombatLibrary::ActorHasAllTags(Pawn, RequiredTags))
	{
		return false;
	}

	if (RequiredKey.IsValid())
	{
		const APlayerState* PS = Pawn->GetPlayerState();
		const UDriftInventoryComponent* Inventory = PS ? PS->FindComponentByClass<UDriftInventoryComponent>() : nullptr;
		if (!Inventory || !Inventory->HasKey(RequiredKey))
		{
			return false;
		}
	}

	if (RequiredDriveParts > 0 || RequiredSurvivors > 0)
	{
		const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
		if (!Progression || Progression->GetDrivePartCount() < RequiredDriveParts || Progression->GetTotalSurvivorsRescued() < RequiredSurvivors)
		{
			return false;
		}
	}

	return true;
}

FText ADriftGate::GetLockedReason() const
{
	if (!LockedMessage.IsEmpty())
	{
		return LockedMessage;
	}
	if (RequiredKey.IsValid())
	{
		return FText::Format(LOCTEXT("GateKey", "Requires {0}"), FText::FromName(RequiredKey.GetTagName()));
	}
	if (RequiredDriveParts > 0)
	{
		return FText::Format(LOCTEXT("GateParts", "Requires {0} drive parts"), RequiredDriveParts);
	}
	if (RequiredSurvivors > 0)
	{
		return FText::Format(LOCTEXT("GateSurvivors", "Requires {0} rescued survivors"), RequiredSurvivors);
	}
	if (!RequiredTags.IsEmpty())
	{
		return FText::Format(LOCTEXT("GateTags", "Requires {0}"), FText::FromString(RequiredTags.ToStringSimple()));
	}
	return FText::GetEmpty();
}

void ADriftGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bOpen)
	{
		return;
	}

	TArray<AActor*> Overlapping;
	Trigger->GetOverlappingActors(Overlapping, APawn::StaticClass());

	for (AActor* Actor : Overlapping)
	{
		APawn* Pawn = CastChecked<APawn>(Actor);
		const bool bMeets = MeetsRequirements(Pawn);

		if (Mode == EDriftGateMode::OpenPermanently)
		{
			if (bMeets)
			{
				Open();
				return;
			}
		}
		else
		{
			SetPawnPassage(Pawn, bMeets);
		}
	}
}

void ADriftGate::Open()
{
	bOpen = true;
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blocker->SetVisibility(false);
	SetActorTickEnabled(false);
	K2_OnOpened();
}

void ADriftGate::SetPawnPassage(APawn* Pawn, bool bAllowed)
{
	const bool bWasAllowed = PassingPawns.Contains(Pawn);
	if (bAllowed == bWasAllowed)
	{
		return;
	}

	if (bAllowed)
	{
		PassingPawns.Add(Pawn);
		Pawn->MoveIgnoreActorAdd(this);
	}
	else
	{
		PassingPawns.Remove(Pawn);
		Pawn->MoveIgnoreActorRemove(this);
	}
}

void ADriftGate::OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		SetPawnPassage(Pawn, false);
	}
}

#undef LOCTEXT_NAMESPACE
