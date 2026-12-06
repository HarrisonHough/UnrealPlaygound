// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DriftDeveloperSettings.generated.h"

class UDriftGalaxyData;

/** Project Settings > Game > Driftline. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Driftline"))
class DRIFTLINE_API UDriftDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	UPROPERTY(Config, EditAnywhere, Category = "Driftline")
	TSoftObjectPtr<UDriftGalaxyData> Galaxy;

	/** The ship hub level. */
	UPROPERTY(Config, EditAnywhere, Category = "Driftline")
	TSoftObjectPtr<UWorld> ShipMap;

	UPROPERTY(Config, EditAnywhere, Category = "Driftline")
	FString SaveSlotName = TEXT("Driftline");
};
