// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "DriftPlayerController.generated.h"

class ADriftHeroCharacter;
class ADriftLandingPad;
class UDriftInputConfig;
class UUserWidget;
struct FInputActionValue;

/**
 * Owns all input so bindings survive hero swaps. Native actions drive movement/camera/targeting directly;
 * ability actions are forwarded by input tag to the possessed hero's ASC.
 *
 * Widget classes are optional: without them the debug HUD still shows everything and menus fall back to simple
 * behaviour (landing pads cycle heroes, beacons travel straight to their destination).
 */
UCLASS()
class DRIFTLINE_API ADriftPlayerController : public APlayerController
{
	GENERATED_BODY()

public:

	ADriftPlayerController();

	UFUNCTION(BlueprintPure, Category = "Drift")
	ADriftHeroCharacter* GetDriftHero() const;

	/** Shows the landing pad menu (hero select), or cycles to the next hero if no widget is set. */
	void OpenLandingPadMenu(ADriftLandingPad* Pad);

	/** Shows the galaxy map. Returns false if no widget class is set. */
	bool OpenGalaxyMap();

	/** Closes whichever menu is open and returns to gameplay input. */
	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	void CloseMenu();

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	bool IsWeaponWheelOpen() const { return bWeaponWheelOpen; }

protected:

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

	void Input_Move(const FInputActionValue& Value);
	void Input_LookMouse(const FInputActionValue& Value);
	void Input_LookStick(const FInputActionValue& Value);
	/** Positive X = right, positive Y = up. */
	void AddLookDegrees(const FVector2D& Degrees);
	void Input_JumpPressed();
	void Input_JumpReleased();
	void Input_LockOn();
	void Input_CycleTarget(const FInputActionValue& Value);
	void Input_WeaponNext();
	void Input_WeaponPrev();
	void Input_WeaponWheelOpen();
	void Input_WeaponWheelClose();
	void Input_Pause();
	void Input_AbilityPressed(FGameplayTag InputTag);
	void Input_AbilityReleased(FGameplayTag InputTag);

	UUserWidget* ShowMenu(TSubclassOf<UUserWidget> WidgetClass);

	/** Optional asset; a default keyboard/mouse + gamepad layout is generated if empty. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Input")
	TObjectPtr<UDriftInputConfig> InputConfig;

	/** Degrees per second at full stick deflection. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Input")
	FVector2D StickLookRate = FVector2D(200.f, 140.f);

	UPROPERTY(EditDefaultsOnly, Category = "Drift|Input")
	float MouseSensitivity = 2.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|UI")
	TSubclassOf<UUserWidget> WeaponWheelWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|UI")
	TSubclassOf<UUserWidget> PauseWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|UI")
	TSubclassOf<UUserWidget> LandingPadWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Drift|UI")
	TSubclassOf<UUserWidget> GalaxyMapWidgetClass;

	/** Time dilation while the weapon wheel is open. Single-player only; co-op should pause per player instead. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|UI")
	float WeaponWheelTimeDilation = 0.2f;

private:

	UPROPERTY()
	TObjectPtr<UDriftInputConfig> ActiveInputConfig;

	UPROPERTY()
	TObjectPtr<UUserWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> ActiveMenu;

	UPROPERTY()
	TObjectPtr<UUserWidget> WeaponWheelWidget;

	bool bWeaponWheelOpen = false;
};
