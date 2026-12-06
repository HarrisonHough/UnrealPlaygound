// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/DriftPlayerController.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "Blueprint/UserWidget.h"
#include "Camera/DriftCameraModeComponent.h"
#include "Camera/DriftTargetingComponent.h"
#include "Character/DriftHeroCharacter.h"
#include "Core/DriftGameMode.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Input/DriftInputConfig.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "UI/DriftWidgets.h"
#include "Weapons/DriftWeaponComponent.h"
#include "World/DriftLandingPad.h"

ADriftPlayerController::ADriftPlayerController()
{
}

ADriftHeroCharacter* ADriftPlayerController::GetDriftHero() const
{
	return Cast<ADriftHeroCharacter>(GetPawn());
}

void ADriftPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		SetInputMode(FInputModeGameOnly());
		if (HUDWidgetClass)
		{
			HUDWidget = CreateWidget<UUserWidget>(this, HUDWidgetClass);
			HUDWidget->AddToPlayerScreen();
		}
	}
}

void ADriftPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	ActiveInputConfig = InputConfig ? InputConfig.Get() : UDriftInputConfig::CreateDefault(this);

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(ActiveInputConfig->MappingContext, 0);
	}

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	const UDriftInputConfig* Config = ActiveInputConfig;

	Input->BindAction(Config->Move, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
	Input->BindAction(Config->LookMouse, ETriggerEvent::Triggered, this, &ThisClass::Input_LookMouse);
	Input->BindAction(Config->LookStick, ETriggerEvent::Triggered, this, &ThisClass::Input_LookStick);
	Input->BindAction(Config->Jump, ETriggerEvent::Started, this, &ThisClass::Input_JumpPressed);
	Input->BindAction(Config->Jump, ETriggerEvent::Completed, this, &ThisClass::Input_JumpReleased);
	Input->BindAction(Config->LockOn, ETriggerEvent::Started, this, &ThisClass::Input_LockOn);
	Input->BindAction(Config->CycleTarget, ETriggerEvent::Started, this, &ThisClass::Input_CycleTarget);
	Input->BindAction(Config->WeaponNext, ETriggerEvent::Started, this, &ThisClass::Input_WeaponNext);
	Input->BindAction(Config->WeaponPrev, ETriggerEvent::Started, this, &ThisClass::Input_WeaponPrev);
	Input->BindAction(Config->WeaponWheel, ETriggerEvent::Started, this, &ThisClass::Input_WeaponWheelOpen);
	Input->BindAction(Config->WeaponWheel, ETriggerEvent::Completed, this, &ThisClass::Input_WeaponWheelClose);
	Input->BindAction(Config->Pause, ETriggerEvent::Started, this, &ThisClass::Input_Pause);

	for (const FDriftAbilityInputAction& Action : Config->AbilityInputActions)
	{
		if (Action.InputAction && Action.InputTag.IsValid())
		{
			Input->BindAction(Action.InputAction, ETriggerEvent::Started, this, &ThisClass::Input_AbilityPressed, Action.InputTag);
			Input->BindAction(Action.InputAction, ETriggerEvent::Completed, this, &ThisClass::Input_AbilityReleased, Action.InputTag);
		}
	}
}

void ADriftPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// Face the same way as the new pawn on spawn/respawn.
	if (InPawn)
	{
		SetControlRotation(FRotator(-10.f, InPawn->GetActorRotation().Yaw, 0.f));
	}
}

void ADriftPlayerController::Input_Move(const FInputActionValue& Value)
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return;
	}

	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotator YawRotation(0.f, GetControlRotation().Yaw, 0.f);
	ControlledPawn->AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Axis.Y);
	ControlledPawn->AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Axis.X);
}

void ADriftPlayerController::Input_LookMouse(const FInputActionValue& Value)
{
	if (bWeaponWheelOpen)
	{
		return;
	}

	AddLookDegrees(Value.Get<FVector2D>() * MouseSensitivity);

	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		Hero->GetCameraModeComponent()->NotifyLookInput();
	}
}

void ADriftPlayerController::Input_LookStick(const FInputActionValue& Value)
{
	if (bWeaponWheelOpen)
	{
		return;
	}

	ADriftHeroCharacter* Hero = GetDriftHero();
	const float AssistScale = Hero ? Hero->GetTargetingComponent()->GetAimAssistLookScale() : 1.f;
	// Use real time so look speed isn't affected by slow-motion.
	const float DeltaTime = FApp::GetDeltaTime();
	const FVector2D Axis = Value.Get<FVector2D>();

	AddLookDegrees(Axis * StickLookRate * AssistScale * DeltaTime);

	if (Hero)
	{
		Hero->GetCameraModeComponent()->NotifyLookInput();
	}
}

void ADriftPlayerController::AddLookDegrees(const FVector2D& Degrees)
{
	// Written straight to RotationInput so look speed doesn't depend on the legacy input scale project setting.
	if (!IsLookInputIgnored())
	{
		RotationInput.Yaw += Degrees.X;
		RotationInput.Pitch += Degrees.Y;
	}
}

void ADriftPlayerController::Input_JumpPressed()
{
	if (ACharacter* ControlledCharacter = GetCharacter())
	{
		ControlledCharacter->Jump();
	}
}

void ADriftPlayerController::Input_JumpReleased()
{
	if (ACharacter* ControlledCharacter = GetCharacter())
	{
		ControlledCharacter->StopJumping();
	}
}

void ADriftPlayerController::Input_LockOn()
{
	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		Hero->GetTargetingComponent()->ToggleLockOn();
	}
}

void ADriftPlayerController::Input_CycleTarget(const FInputActionValue& Value)
{
	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		const float Direction = Value.Get<float>();
		Hero->GetTargetingComponent()->CycleTarget(FMath::IsNearlyZero(Direction) ? 1.f : Direction);
	}
}

void ADriftPlayerController::Input_WeaponNext()
{
	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		Hero->GetWeaponComponent()->CycleWeapon(1);
	}
}

void ADriftPlayerController::Input_WeaponPrev()
{
	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		Hero->GetWeaponComponent()->CycleWeapon(-1);
	}
}

void ADriftPlayerController::Input_WeaponWheelOpen()
{
	if (!WeaponWheelWidgetClass || ActiveMenu)
	{
		// Without a wheel widget, a tap just cycles weapons.
		Input_WeaponNext();
		return;
	}

	if (!WeaponWheelWidget)
	{
		WeaponWheelWidget = CreateWidget<UUserWidget>(this, WeaponWheelWidgetClass);
	}
	WeaponWheelWidget->AddToPlayerScreen(10);
	UGameplayStatics::SetGlobalTimeDilation(this, WeaponWheelTimeDilation);
	bWeaponWheelOpen = true;
}

void ADriftPlayerController::Input_WeaponWheelClose()
{
	if (!bWeaponWheelOpen)
	{
		return;
	}

	// The widget applies its highlighted selection in NativeDestruct / on removal.
	WeaponWheelWidget->RemoveFromParent();
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	bWeaponWheelOpen = false;
}

void ADriftPlayerController::Input_Pause()
{
	if (ActiveMenu)
	{
		CloseMenu();
		return;
	}

	if (PauseWidgetClass)
	{
		ShowMenu(PauseWidgetClass);
		SetPause(true);
	}
}

void ADriftPlayerController::Input_AbilityPressed(FGameplayTag InputTag)
{
	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		Hero->GetDriftAbilitySystemComponent()->AbilityInputTagPressed(InputTag);
	}
}

void ADriftPlayerController::Input_AbilityReleased(FGameplayTag InputTag)
{
	if (ADriftHeroCharacter* Hero = GetDriftHero())
	{
		Hero->GetDriftAbilitySystemComponent()->AbilityInputTagReleased(InputTag);
	}
}

UUserWidget* ADriftPlayerController::ShowMenu(TSubclassOf<UUserWidget> WidgetClass)
{
	CloseMenu();

	ActiveMenu = CreateWidget<UUserWidget>(this, WidgetClass);
	ActiveMenu->AddToPlayerScreen(20);

	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(ActiveMenu->TakeWidget());
	SetInputMode(Mode);
	SetShowMouseCursor(true);
	return ActiveMenu;
}

void ADriftPlayerController::CloseMenu()
{
	if (ActiveMenu)
	{
		ActiveMenu->RemoveFromParent();
		ActiveMenu = nullptr;
	}
	SetPause(false);
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void ADriftPlayerController::OpenLandingPadMenu(ADriftLandingPad* Pad)
{
	if (LandingPadWidgetClass)
	{
		if (UDriftLandingPadWidget* Menu = Cast<UDriftLandingPadWidget>(ShowMenu(LandingPadWidgetClass)))
		{
			Menu->SetLandingPad(Pad);
		}
		return;
	}

	if (ADriftGameMode* GameMode = GetWorld()->GetAuthGameMode<ADriftGameMode>())
	{
		GameMode->SwapToNextHero(this);
	}
}

bool ADriftPlayerController::OpenGalaxyMap()
{
	if (!GalaxyMapWidgetClass)
	{
		return false;
	}
	ShowMenu(GalaxyMapWidgetClass);
	return true;
}
