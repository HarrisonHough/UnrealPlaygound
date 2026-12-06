// Fill out your copyright notice in the Description page of Project Settings.

#include "AI/DriftAIController.h"
#include "Character/DriftEnemyCharacter.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "Weapons/DriftWeaponComponent.h"

ADriftAIController::ADriftAIController()
{
	bSetControlRotationFromPawnOrientation = false;
}

void ADriftAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	Enemy = Cast<ADriftEnemyCharacter>(InPawn);
	if (!Enemy)
	{
		return;
	}

	HomeLocation = Enemy->GetActorLocation();
	// Stagger think ticks so groups of enemies don't all decide on the same frame.
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &ADriftAIController::Think, ThinkInterval, true, FMath::FRandRange(0.f, ThinkInterval));
}

void ADriftAIController::OnUnPossess()
{
	SetFiring(false);
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	Enemy = nullptr;
	Super::OnUnPossess();
}

bool ADriftAIController::CanSee(const AActor* InTarget) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftAISight), false, Enemy);
	Params.AddIgnoredActor(InTarget);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByObjectType(Hit, Enemy->GetActorLocation() + FVector(0.f, 0.f, 50.f), InTarget->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

ADriftCharacterBase* ADriftAIController::FindTarget() const
{
	const float SightRange = Enemy->GetEnemyDataOrDefault()->SightRange;

	// Nearest visible hero: works for any number of local players.
	ADriftCharacterBase* Best = nullptr;
	float BestDist = SightRange;
	for (TActorIterator<ADriftCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsPlayerTeam() || It->IsDead())
		{
			continue;
		}
		const float Dist = FVector::Dist(It->GetActorLocation(), Enemy->GetActorLocation());
		if (Dist < BestDist && CanSee(*It))
		{
			BestDist = Dist;
			Best = *It;
		}
	}
	return Best;
}

void ADriftAIController::Think()
{
	if (!Enemy || Enemy->IsDead())
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	ADriftCharacterBase* Current = Target.Get();

	if (Current && !Current->IsDead() && CanSee(Current))
	{
		LastSeenTime = Now;
	}
	else if (ADriftCharacterBase* NewTarget = FindTarget())
	{
		Target = NewTarget;
		LastSeenTime = Now;
		if (State != EDriftAIState::Combat)
		{
			State = EDriftAIState::Combat;
			BurstToggleTime = Now + 0.5; // brief reaction delay before the first burst
		}
	}

	Current = Target.Get();
	if (State == EDriftAIState::Combat && (!Current || Current->IsDead() || Now - LastSeenTime > LoseTargetTime))
	{
		State = EDriftAIState::Patrol;
		Target.Reset();
		ClearFocus(EAIFocusPriority::Gameplay);
		SetFiring(false);
		Enemy->GetWeaponComponent()->SetAimTarget(nullptr);
	}

	if (State == EDriftAIState::Combat)
	{
		UpdateCombat();
	}
	else
	{
		UpdatePatrol();
	}
}

void ADriftAIController::UpdatePatrol()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextPatrolTime)
	{
		return;
	}
	NextPatrolTime = Now + FMath::FRandRange(3.f, 6.f);

	FNavLocation Point;
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (HasNavMesh() && NavSys->GetRandomReachablePointInRadius(HomeLocation, PatrolRadius, Point))
	{
		MoveToLocation(Point.Location, 50.f);
	}
	else if (!HasNavMesh())
	{
		const FVector2D Offset = FMath::RandPointInCircle(PatrolRadius);
		MoveToLocation(HomeLocation + FVector(Offset, 0.f), 50.f, true, false);
	}
}

bool ADriftAIController::HasNavMesh() const
{
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	return NavSys && NavSys->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) != nullptr;
}

void ADriftAIController::UpdateCombat()
{
	ADriftCharacterBase* Current = Target.Get();
	const UDriftEnemyData* Data = Enemy->GetEnemyDataOrDefault();
	const double Now = GetWorld()->GetTimeSeconds();

	SetFocus(Current);
	Enemy->GetWeaponComponent()->SetAimTarget(Current);

	const FVector ToTarget = Current->GetActorLocation() - Enemy->GetActorLocation();
	const float Dist = ToTarget.Size();

	if (Dist > Data->PreferredRange * 1.3f)
	{
		MoveToActor(Current, Data->PreferredRange, true, HasNavMesh());
	}
	else if (Now >= NextStrafeTime)
	{
		// Strafe sideways (or back off if too close) so enemies aren't static turrets.
		NextStrafeTime = Now + FMath::FRandRange(1.5f, 2.5f);
		const FVector Side = FVector::CrossProduct(ToTarget.GetSafeNormal(), FVector::UpVector) * (FMath::RandBool() ? 1.f : -1.f);
		const FVector Back = Dist < Data->PreferredRange * 0.6f ? -ToTarget.GetSafeNormal() * 300.f : FVector::ZeroVector;
		const FVector Desired = Enemy->GetActorLocation() + Side * FMath::FRandRange(200.f, 400.f) + Back;

		FNavLocation Projected;
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (!HasNavMesh())
		{
			MoveToLocation(Desired, 30.f, false, false);
		}
		else if (NavSys->ProjectPointToNavigation(Desired, Projected))
		{
			MoveToLocation(Projected.Location, 30.f, false);
		}
	}

	// Burst fire: alternate firing and cooling down.
	if (Now >= BurstToggleTime)
	{
		SetFiring(!bFiring);
		BurstToggleTime = Now + (bFiring ? Data->BurstDuration : Data->BurstCooldown * FMath::FRandRange(0.8f, 1.3f));
	}
}

void ADriftAIController::SetFiring(bool bFire)
{
	bFiring = bFire;
	if (!Enemy)
	{
		return;
	}

	if (bFire)
	{
		Enemy->GetWeaponComponent()->StartFiring();
	}
	else
	{
		Enemy->GetWeaponComponent()->StopFiring();
	}
}
