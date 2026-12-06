// Fill out your copyright notice in the Description page of Project Settings.

#include "Progression/DriftProgressionSubsystem.h"
#include "Character/DriftHeroData.h"
#include "Driftline.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Progression/DriftDeveloperSettings.h"
#include "Progression/DriftPlanetData.h"
#include "Progression/DriftSaveGame.h"

UDriftProgressionSubsystem* UDriftProgressionSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UDriftProgressionSubsystem>() : nullptr;
}

void UDriftProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const FString& Slot = GetDefault<UDriftDeveloperSettings>()->SaveSlotName;
	SaveGame = Cast<UDriftSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (!SaveGame)
	{
		SaveGame = Cast<UDriftSaveGame>(UGameplayStatics::CreateSaveGameObject(UDriftSaveGame::StaticClass()));
	}
}

UDriftGalaxyData* UDriftProgressionSubsystem::GetGalaxy() const
{
	if (!CachedGalaxy)
	{
		CachedGalaxy = GetDefault<UDriftDeveloperSettings>()->Galaxy.LoadSynchronous();
	}
	return CachedGalaxy;
}

void UDriftProgressionSubsystem::NotifyWorldStarted(UWorld* World)
{
	const UDriftGalaxyData* Galaxy = GetGalaxy();
	if (!World || !Galaxy)
	{
		return;
	}

	const FString WorldPackage = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
	for (const UDriftPlanetData* Planet : Galaxy->Planets)
	{
		if (Planet && Planet->Map.ToSoftObjectPath().GetLongPackageName() == WorldPackage)
		{
			SaveGame->CurrentPlanet = Planet->PlanetId;
			return;
		}
	}
	SaveGame->CurrentPlanet = NAME_None;
}

UDriftPlanetData* UDriftProgressionSubsystem::GetCurrentPlanet() const
{
	if (const UDriftGalaxyData* Galaxy = GetGalaxy())
	{
		for (UDriftPlanetData* Planet : Galaxy->Planets)
		{
			if (Planet && Planet->PlanetId == SaveGame->CurrentPlanet)
			{
				return Planet;
			}
		}
	}
	return nullptr;
}

FName UDriftProgressionSubsystem::GetCurrentPlanetKey() const
{
	// Levels not registered in the galaxy (test maps) still track progress under their own bucket.
	return SaveGame->CurrentPlanet.IsNone() ? FName(TEXT("Unregistered")) : SaveGame->CurrentPlanet;
}

bool UDriftProgressionSubsystem::IsCollected(FName CollectibleId) const
{
	const FDriftPlanetSaveData* Data = SaveGame->Planets.Find(GetCurrentPlanetKey());
	return Data && Data->CollectedIds.Contains(CollectibleId);
}

void UDriftProgressionSubsystem::MarkCollected(FName CollectibleId, bool bIsDrivePart)
{
	if (CollectibleId.IsNone())
	{
		return;
	}

	SaveGame->Planets.FindOrAdd(GetCurrentPlanetKey()).CollectedIds.Add(CollectibleId);
	if (bIsDrivePart)
	{
		SaveGame->DriveParts.Add(CollectibleId);
	}
	OnProgressChanged.Broadcast();
}

bool UDriftProgressionSubsystem::IsSurvivorRescued(FName SurvivorId) const
{
	const FDriftPlanetSaveData* Data = SaveGame->Planets.Find(GetCurrentPlanetKey());
	return Data && Data->RescuedSurvivors.Contains(SurvivorId);
}

void UDriftProgressionSubsystem::RescueSurvivor(FName SurvivorId)
{
	SaveGame->Planets.FindOrAdd(GetCurrentPlanetKey()).RescuedSurvivors.Add(SurvivorId);
	OnProgressChanged.Broadcast();
}

int32 UDriftProgressionSubsystem::GetTotalSurvivorsRescued() const
{
	int32 Total = 0;
	for (const TPair<FName, FDriftPlanetSaveData>& Pair : SaveGame->Planets)
	{
		Total += Pair.Value.RescuedSurvivors.Num();
	}
	return Total;
}

int32 UDriftProgressionSubsystem::GetDrivePartCount() const
{
	return SaveGame->DriveParts.Num();
}

float UDriftProgressionSubsystem::GetPlanetCompletion(const UDriftPlanetData* Planet) const
{
	if (!Planet || Planet->TotalCollectibles <= 0)
	{
		return 0.f;
	}

	const FDriftPlanetSaveData* Data = SaveGame->Planets.Find(Planet->PlanetId);
	const int32 Done = Data ? Data->CollectedIds.Num() + Data->RescuedSurvivors.Num() : 0;
	return FMath::Clamp(static_cast<float>(Done) / Planet->TotalCollectibles, 0.f, 1.f);
}

bool UDriftProgressionSubsystem::IsPlanetUnlocked(const UDriftPlanetData* Planet) const
{
	return Planet && GetDrivePartCount() >= Planet->RequiredDriveParts;
}

UDriftHeroData* UDriftProgressionSubsystem::FindHero(FName HeroId) const
{
	if (const UDriftGalaxyData* Galaxy = GetGalaxy())
	{
		for (UDriftHeroData* Hero : Galaxy->Heroes)
		{
			if (Hero && Hero->HeroId == HeroId)
			{
				return Hero;
			}
		}
	}
	return nullptr;
}

TArray<UDriftHeroData*> UDriftProgressionSubsystem::GetUnlockedHeroes() const
{
	TArray<UDriftHeroData*> Result;
	if (const UDriftGalaxyData* Galaxy = GetGalaxy())
	{
		for (UDriftHeroData* Hero : Galaxy->Heroes)
		{
			if (Hero && (Hero->bUnlockedByDefault || SaveGame->UnlockedHeroes.Contains(Hero->HeroId)))
			{
				Result.Add(Hero);
			}
		}
	}
	return Result;
}

void UDriftProgressionSubsystem::UnlockHero(const UDriftHeroData* Hero)
{
	if (Hero)
	{
		SaveGame->UnlockedHeroes.Add(Hero->HeroId);
		OnProgressChanged.Broadcast();
	}
}

UDriftHeroData* UDriftProgressionSubsystem::GetSelectedHero() const
{
	if (UDriftHeroData* Selected = FindHero(SaveGame->SelectedHero))
	{
		return Selected;
	}
	const TArray<UDriftHeroData*> Unlocked = GetUnlockedHeroes();
	return Unlocked.Num() > 0 ? Unlocked[0] : nullptr;
}

void UDriftProgressionSubsystem::SetSelectedHero(const UDriftHeroData* Hero)
{
	if (Hero)
	{
		SaveGame->SelectedHero = Hero->HeroId;
		OnProgressChanged.Broadcast();
	}
}

void UDriftProgressionSubsystem::StoreInventory(const TMap<FGameplayTag, int32>& Ammo, int32 Shards)
{
	SaveGame->bInventoryInitialised = true;
	SaveGame->Ammo = Ammo;
	SaveGame->Shards = Shards;
}

bool UDriftProgressionSubsystem::TravelToPlanet(const UDriftPlanetData* Planet, FName LandingPad)
{
	if (!Planet || Planet->Map.IsNull() || !IsPlanetUnlocked(Planet))
	{
		return false;
	}

	SaveGame->CurrentPlanet = Planet->PlanetId;
	SaveGame->PendingLandingPad = LandingPad.IsNone() ? Planet->DefaultLandingPad : LandingPad;
	SaveToDisk();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Planet->Map);
	return true;
}

void UDriftProgressionSubsystem::ReturnToShip()
{
	const TSoftObjectPtr<UWorld>& ShipMap = GetDefault<UDriftDeveloperSettings>()->ShipMap;
	if (ShipMap.IsNull())
	{
		UE_LOG(LogDriftline, Warning, TEXT("No ship map set in Project Settings > Game > Driftline."));
		return;
	}

	SaveGame->CurrentPlanet = NAME_None;
	SaveGame->PendingLandingPad = NAME_None;
	SaveToDisk();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, ShipMap);
}

FName UDriftProgressionSubsystem::GetPendingLandingPad() const
{
	return SaveGame->PendingLandingPad;
}

void UDriftProgressionSubsystem::SaveToDisk()
{
	UGameplayStatics::SaveGameToSlot(SaveGame, GetDefault<UDriftDeveloperSettings>()->SaveSlotName, 0);
}

void UDriftProgressionSubsystem::ResetProgress()
{
	SaveGame = Cast<UDriftSaveGame>(UGameplayStatics::CreateSaveGameObject(UDriftSaveGame::StaticClass()));
	SaveToDisk();
	OnProgressChanged.Broadcast();
}
