// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "World/DriftInteractable.h"
#include "DriftTraversalActors.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** Anchor for Kestrel's grapple. */
UCLASS()
class DRIFTLINE_API ADriftGrapplePoint : public AActor
{
	GENERATED_BODY()

public:

	ADriftGrapplePoint();

	/** Where the hero is flung toward (slightly above/in front of the anchor). */
	FVector GetLandingLocation() const { return GetActorTransform().TransformPosition(LandingOffset); }

protected:

	UPROPERTY(VisibleAnywhere, Category = "Drift")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, Category = "Drift", meta = (MakeEditWidget = true))
	FVector LandingOffset = FVector(0.f, 0.f, 150.f);
};

/** Cracked floor / wall that Bram's ground slam destroys. */
UCLASS()
class DRIFTLINE_API ADriftBreakable : public AActor
{
	GENERATED_BODY()

public:

	ADriftBreakable();

	UFUNCTION(BlueprintCallable, Category = "Drift")
	void Break();

protected:

	UFUNCTION(BlueprintImplementableEvent, Category = "Drift", meta = (DisplayName = "On Broken"))
	void K2_OnBroken();

	UPROPERTY(VisibleAnywhere, Category = "Drift")
	TObjectPtr<UStaticMeshComponent> Mesh;
};

/** Damages anyone inside unless they carry an immunity tag (e.g. radiation vs Traversal.RadiationImmune). */
UCLASS()
class DRIFTLINE_API ADriftHazardVolume : public AActor
{
	GENERATED_BODY()

public:

	ADriftHazardVolume();

protected:

	virtual void BeginPlay() override;
	void ApplyHazard();

	UPROPERTY(VisibleAnywhere, Category = "Drift")
	TObjectPtr<UBoxComponent> Volume;

	UPROPERTY(VisibleAnywhere, Category = "Drift")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(EditAnywhere, Category = "Drift")
	float DamagePerSecond = 25.f;

	/** Any of these tags makes an actor immune. */
	UPROPERTY(EditAnywhere, Category = "Drift")
	FGameplayTagContainer ImmunityTags;

	UPROPERTY(EditAnywhere, Category = "Drift")
	float TickInterval = 0.5f;

private:

	FTimerHandle HazardTimer;
};

/** Bram's mag-boots: interact to ride a magnetic rail from the base to its end point (up walls, across ceilings). */
UCLASS()
class DRIFTLINE_API ADriftMagRail : public AActor, public IDriftInteractable
{
	GENERATED_BODY()

public:

	ADriftMagRail();

	virtual void Tick(float DeltaSeconds) override;

	virtual bool CanInteract_Implementation(APawn* Interactor) const override;
	virtual void Interact_Implementation(APawn* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

protected:

	UPROPERTY(VisibleAnywhere, Category = "Drift")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Local-space end of the rail. */
	UPROPERTY(EditAnywhere, Category = "Drift", meta = (MakeEditWidget = true))
	FVector EndPoint = FVector(0.f, 0.f, 800.f);

	UPROPERTY(EditAnywhere, Category = "Drift")
	float TravelTime = 1.2f;

	UPROPERTY(EditAnywhere, Category = "Drift")
	FGameplayTagContainer RequiredTags;

private:

	TWeakObjectPtr<ACharacter> Rider;
	FVector RideStart;
	float RideAlpha = 0.f;
};
