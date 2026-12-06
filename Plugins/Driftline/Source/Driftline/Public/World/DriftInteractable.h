// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DriftInteractable.generated.h"

UINTERFACE(BlueprintType, MinimalAPI)
class UDriftInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Anything the Interact ability can use: survivor pods, landing pads, travel beacons, mag-rails... */
class DRIFTLINE_API IDriftInteractable
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Drift|Interact")
	bool CanInteract(APawn* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Drift|Interact")
	void Interact(APawn* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Drift|Interact")
	FText GetInteractPrompt() const;
};
