// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "DriftGate.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EDriftGateMode : uint8
{
	/** Opens for everyone once requirements are met, and stays open. (Keys, drive parts, survivor counts.) */
	OpenPermanently,
	/** Stays solid, but lets through only pawns that meet the requirements. (Vents, energy barriers.) */
	PerPawnPassage
};

/**
 * Progress/traversal gate. Requirements are any mix of: tags on the pawn's ability system (e.g. Traversal.Vent or
 * State.Phasing), a key in the player's inventory, or overall drive part / survivor counts.
 */
UCLASS()
class DRIFTLINE_API ADriftGate : public AActor
{
	GENERATED_BODY()

public:

	ADriftGate();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "Drift|Gate")
	bool MeetsRequirements(APawn* Pawn) const;

	/** Human-readable reason the gate is closed, for the HUD. */
	UFUNCTION(BlueprintPure, Category = "Drift|Gate")
	FText GetLockedReason() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Gate")
	bool IsOpen() const { return bOpen; }

protected:

	virtual void BeginPlay() override;

	void Open();
	void SetPawnPassage(APawn* Pawn, bool bAllowed);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION(BlueprintImplementableEvent, Category = "Drift|Gate", meta = (DisplayName = "On Opened"))
	void K2_OnOpened();

	UPROPERTY(VisibleAnywhere, Category = "Drift|Gate")
	TObjectPtr<UStaticMeshComponent> Blocker;

	UPROPERTY(VisibleAnywhere, Category = "Drift|Gate")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate")
	EDriftGateMode Mode = EDriftGateMode::OpenPermanently;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate|Requirements")
	FGameplayTagContainer RequiredTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate|Requirements", meta = (Categories = "Key"))
	FGameplayTag RequiredKey;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate|Requirements")
	int32 RequiredDriveParts = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate|Requirements")
	int32 RequiredSurvivors = 0;

	/** Shown on the HUD when a pawn is near but can't pass. Auto-generated if empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate")
	FText LockedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drift|Gate")
	FLinearColor Color = FLinearColor(0.9f, 0.2f, 0.2f);

private:

	TSet<TWeakObjectPtr<APawn>> PassingPawns;
	bool bOpen = false;
};
