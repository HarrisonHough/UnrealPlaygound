// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/DriftWidgets.h"
#include "Character/DriftHeroCharacter.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Core/DriftGameMode.h"
#include "Core/DriftPlayerController.h"
#include "Progression/DriftPlanetData.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "Weapons/DriftWeaponComponent.h"

// --- Base -------------------------------------------------------------------------------------------------------

ADriftHeroCharacter* UDriftUserWidget::GetHero() const
{
	return Cast<ADriftHeroCharacter>(GetOwningPlayerPawn());
}

UDriftInventoryComponent* UDriftUserWidget::GetInventory() const
{
	const ADriftHeroCharacter* Hero = GetHero();
	return Hero ? Hero->GetInventory() : nullptr;
}

UDriftProgressionSubsystem* UDriftUserWidget::GetProgression() const
{
	return UDriftProgressionSubsystem::Get(this);
}

void UDriftUserWidget::CloseMenu()
{
	if (ADriftPlayerController* PC = Cast<ADriftPlayerController>(GetOwningPlayer()))
	{
		PC->CloseMenu();
	}
}

// --- Landing pad ------------------------------------------------------------------------------------------------

TArray<UDriftHeroData*> UDriftLandingPadWidget::GetAvailableHeroes() const
{
	const UDriftProgressionSubsystem* Progression = GetProgression();
	return Progression ? Progression->GetUnlockedHeroes() : TArray<UDriftHeroData*>();
}

void UDriftLandingPadWidget::SelectHero(UDriftHeroData* Hero)
{
	if (ADriftGameMode* GameMode = GetWorld()->GetAuthGameMode<ADriftGameMode>())
	{
		GameMode->SwapHero(GetOwningPlayer(), Hero);
	}
	CloseMenu();
}

void UDriftLandingPadWidget::ReturnToShip()
{
	CloseMenu();
	if (UDriftProgressionSubsystem* Progression = GetProgression())
	{
		Progression->ReturnToShip();
	}
}

// --- Galaxy map -------------------------------------------------------------------------------------------------

TArray<UDriftPlanetData*> UDriftGalaxyMapWidget::GetPlanets() const
{
	const UDriftProgressionSubsystem* Progression = GetProgression();
	const UDriftGalaxyData* Galaxy = Progression ? Progression->GetGalaxy() : nullptr;
	return Galaxy ? ObjectPtrDecay(Galaxy->Planets) : TArray<UDriftPlanetData*>();
}

bool UDriftGalaxyMapWidget::IsPlanetUnlocked(const UDriftPlanetData* Planet) const
{
	const UDriftProgressionSubsystem* Progression = GetProgression();
	return Progression && Progression->IsPlanetUnlocked(Planet);
}

float UDriftGalaxyMapWidget::GetPlanetCompletion(const UDriftPlanetData* Planet) const
{
	const UDriftProgressionSubsystem* Progression = GetProgression();
	return Progression ? Progression->GetPlanetCompletion(Planet) : 0.f;
}

bool UDriftGalaxyMapWidget::TravelTo(UDriftPlanetData* Planet, UDriftHeroData* Hero)
{
	UDriftProgressionSubsystem* Progression = GetProgression();
	if (!Progression || !Progression->IsPlanetUnlocked(Planet))
	{
		return false;
	}

	if (Hero)
	{
		Progression->SetSelectedHero(Hero);
	}
	CloseMenu();
	return Progression->TravelToPlanet(Planet);
}

// --- Weapon wheel -----------------------------------------------------------------------------------------------

void UDriftWeaponWheelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const ADriftHeroCharacter* Hero = GetHero();
	HighlightedIndex = Hero ? Hero->GetWeaponComponent()->GetCurrentWeaponIndex() : INDEX_NONE;
}

void UDriftWeaponWheelWidget::NativeDestruct()
{
	if (ADriftHeroCharacter* Hero = GetHero(); Hero && HighlightedIndex != INDEX_NONE)
	{
		Hero->GetWeaponComponent()->EquipWeapon(HighlightedIndex);
	}
	Super::NativeDestruct();
}

TArray<UDriftWeaponData*> UDriftWeaponWheelWidget::GetWeapons() const
{
	const ADriftHeroCharacter* Hero = GetHero();
	return Hero ? Hero->GetWeaponComponent()->GetWeapons() : TArray<UDriftWeaponData*>();
}

int32 UDriftWeaponWheelWidget::HighlightFromDirection(FVector2D Direction)
{
	const int32 Count = GetWeapons().Num();
	if (Count == 0 || Direction.SizeSquared() < 0.25f)
	{
		return HighlightedIndex;
	}

	// Slot 0 at the top, increasing clockwise.
	float Angle = FMath::RadiansToDegrees(FMath::Atan2(Direction.X, Direction.Y));
	if (Angle < 0.f)
	{
		Angle += 360.f;
	}
	const float SlotSize = 360.f / Count;
	HighlightedIndex = FMath::FloorToInt((Angle + SlotSize * 0.5f) / SlotSize) % Count;
	return HighlightedIndex;
}

// --- Pause ------------------------------------------------------------------------------------------------------

UDriftPlanetData* UDriftPauseWidget::GetCurrentPlanet() const
{
	const UDriftProgressionSubsystem* Progression = GetProgression();
	return Progression ? Progression->GetCurrentPlanet() : nullptr;
}

void UDriftPauseWidget::ResetAllProgress()
{
	if (UDriftProgressionSubsystem* Progression = GetProgression())
	{
		Progression->ResetProgress();
	}
}

// --- Menu button ------------------------------------------------------------------------------------------------

void UDriftMenuButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (Button)
	{
		Button->OnClicked.AddDynamic(this, &UDriftMenuButton::HandleButtonClicked);
	}
}

void UDriftMenuButton::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (Label)
	{
		Label->SetText(ButtonText);
		Label->SetFontSize(FontSize);
	}
}

void UDriftMenuButton::HandleButtonClicked()
{
	OnClicked.Broadcast(this);
}
