// Fill out your copyright notice in the Description page of Project Settings.

#include "Camera/DriftTargetingComponent.h"
#include "Character/DriftCharacterBase.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

UDriftTargetingComponent::UDriftTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

bool UDriftTargetingComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller)
	{
		return false;
	}
	Controller->GetPlayerViewPoint(OutLocation, OutRotation);
	return true;
}

bool UDriftTargetingComponent::HasLineOfSight(const FVector& From, const AActor* Target) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DriftTargetingLOS), false, GetOwner());
	Params.AddIgnoredActor(Target);
	FHitResult Hit;
	const FVector To = Target->GetActorLocation();
	return !GetWorld()->LineTraceSingleByObjectType(Hit, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

void UDriftTargetingComponent::GatherCandidates(float MaxAngle, float Range, TArray<FCandidate>& OutCandidates) const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	if (!GetViewPoint(ViewLocation, ViewRotation))
	{
		return;
	}

	const FVector Forward = ViewRotation.Vector();
	const FVector OwnerLocation = GetOwner()->GetActorLocation();
	const float CosMax = FMath::Cos(FMath::DegreesToRadians(MaxAngle));

	for (TActorIterator<ADriftCharacterBase> It(GetWorld()); It; ++It)
	{
		ADriftCharacterBase* Candidate = *It;
		if (Candidate == GetOwner() || Candidate->IsPlayerTeam() || Candidate->IsDead())
		{
			continue;
		}

		const FVector TargetLocation = Candidate->GetAimTargetLocation();
		const float Distance = FVector::Dist(OwnerLocation, TargetLocation);
		if (Distance > Range)
		{
			continue;
		}

		const FVector ToTarget = (TargetLocation - ViewLocation).GetSafeNormal();
		const float Dot = FVector::DotProduct(Forward, ToTarget);
		if (Dot < CosMax || !HasLineOfSight(ViewLocation, Candidate))
		{
			continue;
		}

		FCandidate Entry;
		Entry.Actor = Candidate;
		Entry.Angle = FMath::RadiansToDegrees(FMath::Acos(Dot));
		Entry.SignedYaw = FRotator::NormalizeAxis(ToTarget.Rotation().Yaw - ViewRotation.Yaw);
		Entry.Distance = Distance;
		OutCandidates.Add(Entry);
	}
}

void UDriftTargetingComponent::SetLockedTarget(AActor* NewTarget)
{
	if (LockedTarget.Get() != NewTarget)
	{
		LockedTarget = NewTarget;
		OnLockedTargetChanged.Broadcast(NewTarget);
	}
}

void UDriftTargetingComponent::ToggleLockOn()
{
	if (LockedTarget.IsValid())
	{
		ClearLockOn();
		return;
	}

	TArray<FCandidate> Candidates;
	GatherCandidates(LockOnAcquireAngle, LockOnRange, Candidates);

	// Favour targets near screen centre, then distance.
	const FCandidate* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (const FCandidate& Candidate : Candidates)
	{
		const float Score = Candidate.Angle * 2.f + Candidate.Distance / LockOnRange * 30.f;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = &Candidate;
		}
	}

	if (Best)
	{
		SetLockedTarget(Best->Actor);
	}
}

void UDriftTargetingComponent::CycleTarget(float Direction)
{
	if (!LockedTarget.IsValid() || FMath::IsNearlyZero(Direction))
	{
		return;
	}

	// While locked the camera faces the current target, so its yaw offset is ~0; pick the nearest one on the requested side.
	TArray<FCandidate> Candidates;
	GatherCandidates(90.f, LockOnRange, Candidates);

	const FCandidate* Best = nullptr;
	for (const FCandidate& Candidate : Candidates)
	{
		if (Candidate.Actor == LockedTarget.Get())
		{
			continue;
		}
		const bool bCorrectSide = Direction > 0.f ? Candidate.SignedYaw > 0.f : Candidate.SignedYaw < 0.f;
		if (bCorrectSide && (!Best || FMath::Abs(Candidate.SignedYaw) < FMath::Abs(Best->SignedYaw)))
		{
			Best = &Candidate;
		}
	}

	if (Best)
	{
		SetLockedTarget(Best->Actor);
	}
}

void UDriftTargetingComponent::ClearLockOn()
{
	SetLockedTarget(nullptr);
}

AActor* UDriftTargetingComponent::FindAimAssistTarget(float ConeDegrees, float Range) const
{
	if (ConeDegrees <= 0.f)
	{
		return nullptr;
	}

	TArray<FCandidate> Candidates;
	GatherCandidates(ConeDegrees, Range, Candidates);

	const FCandidate* Best = nullptr;
	for (const FCandidate& Candidate : Candidates)
	{
		if (!Best || Candidate.Angle < Best->Angle)
		{
			Best = &Candidate;
		}
	}
	return Best ? Best->Actor : nullptr;
}

float UDriftTargetingComponent::GetAimAssistLookScale() const
{
	if (LockedTarget.IsValid())
	{
		return 1.f;
	}
	return FindAimAssistTarget(AimAssistSlowdownAngle, LockOnRange) ? AimAssistSlowdownScale : 1.f;
}

void UDriftTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ADriftCharacterBase* Target = Cast<ADriftCharacterBase>(LockedTarget.Get());
	if (LockedTarget.IsValid() && (!Target || Target->IsDead() || FVector::Dist(Target->GetActorLocation(), GetOwner()->GetActorLocation()) > LockOnRange * 1.25f))
	{
		ClearLockOn();
	}
	else if (!LockedTarget.IsValid() && LockedTarget.IsStale())
	{
		ClearLockOn();
	}
}
