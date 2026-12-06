// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameplayTagContainer.h"
#include "DriftSaveGame.generated.h"

USTRUCT(BlueprintType)
struct FDriftPlanetSaveData
{
	GENERATED_BODY()

	/** Unique pickups (drive parts, hidden shard caches, weapon pickups...) already taken on this planet. */
	UPROPERTY(SaveGame, BlueprintReadOnly)
	TSet<FName> CollectedIds;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	TSet<FName> RescuedSurvivors;
};

UCLASS()
class DRIFTLINE_API UDriftSaveGame : public USaveGame
{
	GENERATED_BODY()

public:

	UPROPERTY(SaveGame, BlueprintReadOnly)
	TMap<FName, FDriftPlanetSaveData> Planets;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	TSet<FName> DriveParts;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	TSet<FName> UnlockedHeroes;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	FName SelectedHero;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	FName CurrentPlanet;

	/** Landing pad to spawn at when the next level loads. */
	UPROPERTY(SaveGame, BlueprintReadOnly)
	FName PendingLandingPad;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	bool bInventoryInitialised = false;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	TMap<FGameplayTag, int32> Ammo;

	UPROPERTY(SaveGame, BlueprintReadOnly)
	int32 Shards = 0;
};
