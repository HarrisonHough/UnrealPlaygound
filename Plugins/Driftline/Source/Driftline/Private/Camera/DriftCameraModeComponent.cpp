// Fill out your copyright notice in the Description page of Project Settings.

#include "Camera/DriftCameraModeComponent.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/DriftTargetingComponent.h"
#include "Character/DriftHeroCharacter.h"
#include "DriftGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

UDriftCameraModeComponent::UDriftCameraModeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

	auto MakeSettings = [](float ArmLength, const FVector& SocketOffset, float FieldOfView, bool bStrafe)
	{
		FDriftCameraModeSettings Settings;
		Settings.ArmLength = ArmLength;
		Settings.SocketOffset = SocketOffset;
		Settings.FieldOfView = FieldOfView;
		Settings.bStrafe = bStrafe;
		return Settings;
	};

	Explore = MakeSettings(420.f, FVector(0.f, 0.f, 60.f), 90.f, false);
	Aim = MakeSettings(170.f, FVector(0.f, 65.f, 55.f), 70.f, true);
	LockOn = MakeSettings(480.f, FVector(0.f, 0.f, 90.f), 85.f, true);
}

void UDriftCameraModeComponent::BeginPlay()
{
	Super::BeginPlay();
	Hero = Cast<ADriftHeroCharacter>(GetOwner());
}

void UDriftCameraModeComponent::NotifyLookInput()
{
	LastLookInputTime = GetWorld()->GetTimeSeconds();
}

EDriftCameraMode UDriftCameraModeComponent::EvaluateMode() const
{
	if (Hero->GetTargetingComponent()->GetLockedTarget())
	{
		return EDriftCameraMode::LockOn;
	}
	if (Hero->GetDriftAbilitySystemComponent()->HasMatchingGameplayTag(DriftTags::State_Aiming))
	{
		return EDriftCameraMode::Aim;
	}
	return EDriftCameraMode::Explore;
}

void UDriftCameraModeComponent::ApplyStrafe(bool bStrafe)
{
	UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	Movement->bOrientRotationToMovement = !bStrafe;
	Movement->bUseControllerDesiredRotation = bStrafe;
}

void UDriftCameraModeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AController* Controller = Hero ? Hero->GetController() : nullptr;
	if (!Controller || !Controller->IsLocalPlayerController())
	{
		return;
	}

	CurrentMode = EvaluateMode();
	const FDriftCameraModeSettings& Settings = CurrentMode == EDriftCameraMode::Aim ? Aim : CurrentMode == EDriftCameraMode::LockOn ? LockOn : Explore;

	USpringArmComponent* SpringArm = Hero->GetSpringArm();
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, Settings.ArmLength, DeltaTime, BlendSpeed);
	SpringArm->SocketOffset = FMath::VInterpTo(SpringArm->SocketOffset, Settings.SocketOffset, DeltaTime, BlendSpeed);
	UCameraComponent* Camera = Hero->GetCamera();
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, Settings.FieldOfView, DeltaTime, BlendSpeed));
	ApplyStrafe(Settings.bStrafe);

	const FRotator ControlRotation = Controller->GetControlRotation();

	if (CurrentMode == EDriftCameraMode::LockOn)
	{
		const AActor* Target = Hero->GetTargetingComponent()->GetLockedTarget();
		FRotator Desired = (Target->GetActorLocation() - Hero->GetActorLocation()).Rotation();
		Desired.Pitch = LockOnPitch;
		Controller->SetControlRotation(FMath::RInterpTo(ControlRotation, Desired, DeltaTime, LockOnTurnSpeed));
		return;
	}

	// Auto-recenter: once the player stops steering the camera, swing it gently behind the direction of travel.
	const FVector Velocity2D = Hero->GetVelocity().GetSafeNormal2D();
	if (CurrentMode == EDriftCameraMode::Explore && AutoRecenterDelay > 0.f && !Velocity2D.IsNearlyZero()
		&& GetWorld()->GetTimeSeconds() - LastLookInputTime > AutoRecenterDelay)
	{
		FRotator Desired = ControlRotation;
		Desired.Yaw = Velocity2D.Rotation().Yaw;
		// Only recenter when moving mostly away from the camera, so strafing/backpedalling doesn't spin it around.
		if (FMath::Abs(FRotator::NormalizeAxis(Desired.Yaw - ControlRotation.Yaw)) < 100.f)
		{
			Controller->SetControlRotation(FMath::RInterpTo(ControlRotation, Desired, DeltaTime, AutoRecenterSpeed));
		}
	}
}
