// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/DriftGameMode.h"
#include "Character/DriftHeroCharacter.h"
#include "Character/DriftHeroData.h"
#include "Core/DriftPlayerController.h"
#include "Core/DriftPlayerState.h"
#include "EngineUtils.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "TimerManager.h"
#include "UI/DriftDebugHUD.h"
#include "World/DriftLandingPad.h"

ADriftGameMode::ADriftGameMode()
{
	PlayerControllerClass = ADriftPlayerController::StaticClass();
	PlayerStateClass = ADriftPlayerState::StaticClass();
	HUDClass = ADriftDebugHUD::StaticClass();
	DefaultPawnClass = ADriftHeroCharacter::StaticClass();
	FallbackHeroClass = ADriftHeroCharacter::StaticClass();
}

void ADriftGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this))
	{
		Progression->NotifyWorldStarted(GetWorld());
	}
}

UClass* ADriftGameMode::ResolveHeroClass(const UDriftHeroData* HeroData) const
{
	if (HeroData && !HeroData->HeroClass.IsNull())
	{
		if (UClass* HeroClass = HeroData->HeroClass.LoadSynchronous())
		{
			return HeroClass;
		}
	}
	return FallbackHeroClass ? FallbackHeroClass.Get() : DefaultPawnClass.Get();
}

UClass* ADriftGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	return ResolveHeroClass(Progression ? Progression->GetSelectedHero() : nullptr);
}

APawn* ADriftGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	APawn* Pawn = Super::SpawnDefaultPawnAtTransform_Implementation(NewPlayer, SpawnTransform);

	// Hero data must be set before possession, which is when abilities are granted.
	if (ADriftHeroCharacter* Hero = Cast<ADriftHeroCharacter>(Pawn))
	{
		const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
		if (UDriftHeroData* Selected = Progression ? Progression->GetSelectedHero() : nullptr)
		{
			Hero->SetHeroData(Selected);
		}
	}
	return Pawn;
}

AActor* ADriftGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	const FName PendingPad = Progression ? Progression->GetPendingLandingPad() : NAME_None;

	ADriftLandingPad* FirstPad = nullptr;
	for (TActorIterator<ADriftLandingPad> It(GetWorld()); It; ++It)
	{
		if (!PendingPad.IsNone() && It->PadId == PendingPad)
		{
			return *It;
		}
		if (!FirstPad)
		{
			FirstPad = *It;
		}
	}
	return FirstPad ? FirstPad : Super::ChoosePlayerStart_Implementation(Player);
}

void ADriftGameMode::SetCheckpoint(AController* Controller, const FTransform& Transform)
{
	if (Controller)
	{
		Checkpoints.Add(Controller, Transform);
	}
}

void ADriftGameMode::RequestRespawn(AController* Controller, float Delay)
{
	if (!Controller)
	{
		return;
	}

	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &ADriftGameMode::Respawn, TWeakObjectPtr<AController>(Controller)), FMath::Max(Delay, 0.01f), false);
}

void ADriftGameMode::Respawn(TWeakObjectPtr<AController> Controller)
{
	if (!Controller.IsValid())
	{
		return;
	}

	// The corpse keeps its own life span; just release it.
	Controller->UnPossess();

	if (const FTransform* Checkpoint = Checkpoints.Find(Controller))
	{
		RestartPlayerAtTransform(Controller.Get(), *Checkpoint);
	}
	else
	{
		RestartPlayer(Controller.Get());
	}
}

bool ADriftGameMode::SwapHero(AController* Controller, const UDriftHeroData* HeroData)
{
	ADriftHeroCharacter* OldHero = Controller ? Cast<ADriftHeroCharacter>(Controller->GetPawn()) : nullptr;
	if (!OldHero || !HeroData || OldHero->GetHeroData() == HeroData || OldHero->IsDead())
	{
		return false;
	}

	UClass* HeroClass = ResolveHeroClass(HeroData);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	Params.bDeferConstruction = true;

	ADriftHeroCharacter* NewHero = GetWorld()->SpawnActor<ADriftHeroCharacter>(HeroClass, OldHero->GetActorTransform(), Params);
	if (!NewHero)
	{
		return false;
	}
	NewHero->SetHeroData(HeroData);
	NewHero->FinishSpawning(OldHero->GetActorTransform());

	const FRotator ControlRotation = Controller->GetControlRotation();
	Controller->UnPossess();
	OldHero->Destroy();
	Controller->Possess(NewHero);
	Controller->SetControlRotation(ControlRotation);

	if (UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this))
	{
		Progression->SetSelectedHero(HeroData);
	}
	return true;
}

bool ADriftGameMode::SwapToNextHero(AController* Controller)
{
	const ADriftHeroCharacter* Hero = Controller ? Cast<ADriftHeroCharacter>(Controller->GetPawn()) : nullptr;
	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);
	if (!Hero || !Progression)
	{
		return false;
	}

	const TArray<UDriftHeroData*> Heroes = Progression->GetUnlockedHeroes();
	if (Heroes.Num() < 2)
	{
		return false;
	}

	const int32 CurrentIndex = Heroes.IndexOfByKey(Hero->GetHeroData());
	return SwapHero(Controller, Heroes[(CurrentIndex + 1) % Heroes.Num()]);
}
