// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DriftPlanetData.generated.h"

class UDriftHeroData;

/** One destination on the galaxy map. */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftPlanetData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet")
	FName PlanetId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet")
	TSoftObjectPtr<UWorld> Map;

	/** Landing pad used when travelling here without picking one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Planet")
	FName DefaultLandingPad = TEXT("Main");

	/** Drive parts needed before the ship can jump here. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Progression")
	int32 RequiredDriveParts = 0;

	/** Unique collectibles + survivors placed in the level, for the completion %. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Progression")
	int32 TotalCollectibles = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Visuals")
	FLinearColor MapColor = FLinearColor(0.8f, 0.5f, 0.2f);
};

/** The whole game's roster of planets and heroes. Referenced from Project Settings > Driftline. */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftGalaxyData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Galaxy")
	TArray<TObjectPtr<UDriftPlanetData>> Planets;

	/** Playable heroes in swap order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Galaxy")
	TArray<TObjectPtr<UDriftHeroData>> Heroes;
};
