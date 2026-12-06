// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/DriftInteractable.h"
#include "DriftSurvivorPod.generated.h"

class UStaticMeshComponent;

/** Cryo-pod holding a stranded colonist. Interact to rescue (beam them up to the ship). */
UCLASS()
class DRIFTLINE_API ADriftSurvivorPod : public AActor, public IDriftInteractable
{
	GENERATED_BODY()

public:

	ADriftSurvivorPod();

	virtual bool CanInteract_Implementation(APawn* Interactor) const override;
	virtual void Interact_Implementation(APawn* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	/** Must be unique within the level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Survivor")
	FName SurvivorId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Survivor")
	FText SurvivorName;

protected:

	virtual void BeginPlay() override;
	void SetRescuedVisuals();

	UFUNCTION(BlueprintImplementableEvent, Category = "Drift|Survivor", meta = (DisplayName = "On Rescued"))
	void K2_OnRescued(APawn* Rescuer);

	UPROPERTY(VisibleAnywhere, Category = "Drift|Survivor")
	TObjectPtr<UStaticMeshComponent> Pod;

	UPROPERTY(VisibleAnywhere, Category = "Drift|Survivor")
	TObjectPtr<UStaticMeshComponent> Survivor;

private:

	bool bRescued = false;
};
