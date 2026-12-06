// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DriftGameMode.generated.h"

class UDriftHeroData;

/**
 * Game mode for planet levels. Spawns the selected hero at the pending landing pad, respawns at the last checkpoint,
 * and swaps heroes in place.
 */
UCLASS()
class DRIFTLINE_API ADriftGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	ADriftGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	UFUNCTION(BlueprintCallable, Category = "Drift|GameMode")
	void SetCheckpoint(AController* Controller, const FTransform& Transform);

	UFUNCTION(BlueprintCallable, Category = "Drift|GameMode")
	void RequestRespawn(AController* Controller, float Delay);

	/** Replaces the controller's hero with HeroData's hero at the same spot. */
	UFUNCTION(BlueprintCallable, Category = "Drift|GameMode")
	bool SwapHero(AController* Controller, const UDriftHeroData* HeroData);

	/** Swaps to the next unlocked hero in the roster. */
	UFUNCTION(BlueprintCallable, Category = "Drift|GameMode")
	bool SwapToNextHero(AController* Controller);

protected:

	/** Used if the selected hero data doesn't name a class. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|GameMode")
	TSubclassOf<APawn> FallbackHeroClass;

private:

	void Respawn(TWeakObjectPtr<AController> Controller);
	UClass* ResolveHeroClass(const UDriftHeroData* HeroData) const;

	TMap<TWeakObjectPtr<AController>, FTransform> Checkpoints;
};

/** Game mode for the ship hub. Same spawning rules; no planet is active. */
UCLASS()
class DRIFTLINE_API ADriftHubGameMode : public ADriftGameMode
{
	GENERATED_BODY()
};
