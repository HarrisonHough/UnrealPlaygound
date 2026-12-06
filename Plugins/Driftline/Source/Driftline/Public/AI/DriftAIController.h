// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "DriftAIController.generated.h"

class ADriftEnemyCharacter;
class ADriftCharacterBase;

UENUM(BlueprintType)
enum class EDriftAIState : uint8
{
	Patrol,
	Combat
};

/**
 * Small code-driven brain: wander around home until a hero is seen, then keep preferred range, strafe and fire in
 * bursts. Deliberately simple and readable; graduate to a StateTree once enemy behaviours need designer control.
 */
UCLASS()
class DRIFTLINE_API ADriftAIController : public AAIController
{
	GENERATED_BODY()

public:

	ADriftAIController();

	UFUNCTION(BlueprintPure, Category = "Drift|AI")
	EDriftAIState GetAIState() const { return State; }

protected:

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	void Think();
	ADriftCharacterBase* FindTarget() const;
	bool CanSee(const AActor* Target) const;
	void UpdatePatrol();
	void UpdateCombat();
	void SetFiring(bool bFire);

	/** Without a navmesh (bare greybox maps) the AI falls back to straight-line moves. */
	bool HasNavMesh() const;

	/** Seconds between decisions. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|AI")
	float ThinkInterval = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|AI")
	float PatrolRadius = 800.f;

	/** How long a target can be out of sight before the enemy gives up. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|AI")
	float LoseTargetTime = 3.f;

private:

	UPROPERTY()
	TObjectPtr<ADriftEnemyCharacter> Enemy;

	TWeakObjectPtr<ADriftCharacterBase> Target;
	EDriftAIState State = EDriftAIState::Patrol;
	FVector HomeLocation;
	FTimerHandle ThinkTimer;
	double LastSeenTime = 0.0;
	double NextPatrolTime = 0.0;
	double NextStrafeTime = 0.0;
	double BurstToggleTime = 0.0;
	bool bFiring = false;
};
