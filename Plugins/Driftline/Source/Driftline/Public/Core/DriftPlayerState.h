// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "DriftPlayerState.generated.h"

class UDriftInventoryComponent;

/** Per-player state that outlives the current hero pawn. */
UCLASS()
class DRIFTLINE_API ADriftPlayerState : public APlayerState
{
	GENERATED_BODY()

public:

	ADriftPlayerState();

	UFUNCTION(BlueprintPure, Category = "Drift")
	UDriftInventoryComponent* GetInventory() const { return Inventory; }

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift")
	TObjectPtr<UDriftInventoryComponent> Inventory;
};
