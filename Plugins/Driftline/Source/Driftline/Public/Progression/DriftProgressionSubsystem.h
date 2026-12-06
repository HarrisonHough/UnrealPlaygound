// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "DriftProgressionSubsystem.generated.h"

class UDriftGalaxyData;
class UDriftHeroData;
class UDriftPlanetData;
class UDriftSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDriftProgressChanged);

/**
 * Owns the save game and answers every "have I done this yet?" question: collected pickups, rescued survivors,
 * drive parts, unlocked heroes/planets. Also handles travel between the ship and planets.
 */
UCLASS()
class DRIFTLINE_API UDriftProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	static UDriftProgressionSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UDriftSaveGame* GetSaveGame() const { return SaveGame; }

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	UDriftGalaxyData* GetGalaxy() const;

	/** Works out which planet a freshly loaded world belongs to (also covers starting PIE directly in a planet map). */
	void NotifyWorldStarted(UWorld* World);

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	UDriftPlanetData* GetCurrentPlanet() const;

	// --- Collectibles ---

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	bool IsCollected(FName CollectibleId) const;

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void MarkCollected(FName CollectibleId, bool bIsDrivePart);

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	bool IsSurvivorRescued(FName SurvivorId) const;

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void RescueSurvivor(FName SurvivorId);

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	int32 GetTotalSurvivorsRescued() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	int32 GetDrivePartCount() const;

	/** 0..1 */
	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	float GetPlanetCompletion(const UDriftPlanetData* Planet) const;

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	bool IsPlanetUnlocked(const UDriftPlanetData* Planet) const;

	// --- Heroes ---

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	TArray<UDriftHeroData*> GetUnlockedHeroes() const;

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void UnlockHero(const UDriftHeroData* Hero);

	/** The hero the next spawn uses. Falls back to the first unlocked hero. */
	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	UDriftHeroData* GetSelectedHero() const;

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void SetSelectedHero(const UDriftHeroData* Hero);

	// --- Inventory persistence ---

	void StoreInventory(const TMap<FGameplayTag, int32>& Ammo, int32 Shards);

	// --- Travel & saving ---

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	bool TravelToPlanet(const UDriftPlanetData* Planet, FName LandingPad = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void ReturnToShip();

	UFUNCTION(BlueprintPure, Category = "Drift|Progression")
	FName GetPendingLandingPad() const;

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void SaveToDisk();

	UFUNCTION(BlueprintCallable, Category = "Drift|Progression")
	void ResetProgress();

	UPROPERTY(BlueprintAssignable, Category = "Drift|Progression")
	FDriftProgressChanged OnProgressChanged;

private:

	FName GetCurrentPlanetKey() const;
	UDriftHeroData* FindHero(FName HeroId) const;

	UPROPERTY()
	TObjectPtr<UDriftSaveGame> SaveGame;

	UPROPERTY()
	mutable TObjectPtr<UDriftGalaxyData> CachedGalaxy;
};
