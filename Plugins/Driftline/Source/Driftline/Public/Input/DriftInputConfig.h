// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "DriftInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/** An input action that triggers whichever granted ability carries the matching input tag. */
USTRUCT(BlueprintType)
struct FDriftAbilityInputAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<const UInputAction> InputAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Categories = "InputTag"))
	FGameplayTag InputTag;
};

/**
 * All input for a local player. Native actions are handled by the player controller (so they survive hero swaps);
 * ability actions are routed by tag to the possessed hero's ability system component.
 *
 * If no asset is assigned on the controller, CreateDefault() builds a keyboard/mouse + gamepad layout at runtime so the
 * skeleton is playable before any input assets exist.
 */
UCLASS(BlueprintType, Const)
class DRIFTLINE_API UDriftInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditDefaultsOnly, Category = "Mapping")
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> Move;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> LookMouse;

	/** Separate from mouse look so gamepad-only aim assist slowdown can be applied. */
	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> LookStick;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> Jump;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> LockOn;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> CycleTarget;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> WeaponNext;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> WeaponPrev;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> WeaponWheel;

	UPROPERTY(EditDefaultsOnly, Category = "Native")
	TObjectPtr<UInputAction> Pause;

	UPROPERTY(EditDefaultsOnly, Category = "Abilities", meta = (TitleProperty = "InputTag"))
	TArray<FDriftAbilityInputAction> AbilityInputActions;

	/** Builds a transient config with default bindings for keyboard/mouse and gamepad. */
	static UDriftInputConfig* CreateDefault(UObject* Outer);
};
