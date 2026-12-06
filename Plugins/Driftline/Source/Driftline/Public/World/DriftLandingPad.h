// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/DriftInteractable.h"
#include "DriftLandingPad.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UDriftPlanetData;

/**
 * Where the ship drops heroes off. Acts as the level's spawn point (matched by PadId) and as the hero swap station.
 * Place a pad with PadId "Main" in every planet level.
 */
UCLASS()
class DRIFTLINE_API ADriftLandingPad : public AActor, public IDriftInteractable
{
	GENERATED_BODY()

public:

	ADriftLandingPad();

	virtual bool CanInteract_Implementation(APawn* Interactor) const override { return true; }
	virtual void Interact_Implementation(APawn* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|LandingPad")
	FName PadId = TEXT("Main");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|LandingPad")
	FText DisplayName;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Drift|LandingPad")
	TObjectPtr<USceneComponent> SpawnPoint;

	UPROPERTY(VisibleAnywhere, Category = "Drift|LandingPad")
	TObjectPtr<UStaticMeshComponent> Platform;
};

/**
 * Travel console. On a planet: returns to the ship. On the ship: opens the galaxy map, or (without a galaxy map
 * widget) travels straight to Destination.
 */
UCLASS()
class DRIFTLINE_API ADriftTravelBeacon : public AActor, public IDriftInteractable
{
	GENERATED_BODY()

public:

	ADriftTravelBeacon();

	virtual bool CanInteract_Implementation(APawn* Interactor) const override;
	virtual void Interact_Implementation(APawn* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	/** Empty = return to ship. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Travel")
	TObjectPtr<UDriftPlanetData> Destination;

	/** On the ship, prefer the galaxy map widget over travelling directly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Travel")
	bool bOpenGalaxyMap = true;

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Drift|Travel")
	TObjectPtr<UStaticMeshComponent> Mesh;
};

/** Touch to set the respawn point and save. */
UCLASS()
class DRIFTLINE_API ADriftCheckpoint : public AActor
{
	GENERATED_BODY()

public:

	ADriftCheckpoint();

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, Category = "Drift|Checkpoint")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category = "Drift|Checkpoint")
	TObjectPtr<UStaticMeshComponent> Marker;

private:

	TSet<TWeakObjectPtr<AController>> ActivatedBy;
};
