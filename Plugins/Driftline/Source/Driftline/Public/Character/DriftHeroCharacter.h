// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/DriftCharacterBase.h"
#include "AbilitySystem/DriftAbilitySet.h"
#include "DriftHeroCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UDriftCameraModeComponent;
class UDriftTargetingComponent;
class UDriftHeroData;
class UDriftInventoryComponent;
class UDriftGameplayAbility;

/** A playable hero. Its identity (abilities, weapons, stats, look) comes from a UDriftHeroData. */
UCLASS()
class DRIFTLINE_API ADriftHeroCharacter : public ADriftCharacterBase
{
	GENERATED_BODY()

public:

	ADriftHeroCharacter(const FObjectInitializer& ObjectInitializer);

	virtual bool IsPlayerTeam() const override { return true; }

	/** Must be called before possession (the game mode does this when spawning). */
	void SetHeroData(const UDriftHeroData* InHeroData);

	UFUNCTION(BlueprintPure, Category = "Drift|Hero")
	const UDriftHeroData* GetHeroData() const { return HeroData; }

	UFUNCTION(BlueprintPure, Category = "Drift|Hero")
	UDriftInventoryComponent* GetInventory() const;

	/** Closest interactable in reach that currently accepts this hero, or null. */
	UFUNCTION(BlueprintPure, Category = "Drift|Hero")
	AActor* FindBestInteractable() const;

	USpringArmComponent* GetSpringArm() const { return SpringArm; }
	UCameraComponent* GetCamera() const { return Camera; }
	UDriftCameraModeComponent* GetCameraModeComponent() const { return CameraModeComponent; }
	UDriftTargetingComponent* GetTargetingComponent() const { return TargetingComponent; }

	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

protected:

	virtual void BeginPlay() override;
	virtual void HandleDeath(AActor* Killer) override;

	void ApplyHeroData();
	void GiveFallbackWeaponIfUnarmed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Camera")
	TObjectPtr<UDriftCameraModeComponent> CameraModeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Combat")
	TObjectPtr<UDriftTargetingComponent> TargetingComponent;

	/** Used when spawned without hero data (e.g. dropped straight into a level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Hero")
	TObjectPtr<const UDriftHeroData> HeroData;

	/** Granted to every hero: fire, aim, dodge, interact. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Hero")
	TArray<TSubclassOf<UDriftGameplayAbility>> CommonAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|Hero")
	float InteractRadius = 220.f;

	/** Seconds after death before the game mode respawns the player. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Hero")
	float RespawnDelay = 2.5f;

private:

	FDriftAbilitySetHandles GrantedHandles;
	bool bHeroDataApplied = false;
};
