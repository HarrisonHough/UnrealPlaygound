// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DriftWidgets.generated.h"

class ADriftHeroCharacter;
class ADriftLandingPad;
class UButton;
class UDriftHeroData;
class UDriftInventoryComponent;
class UDriftPlanetData;
class UDriftProgressionSubsystem;
class UDriftWeaponData;
class UTextBlock;

/**
 * C++ bases for Driftline's UMG screens. Each one exposes the data and actions its screen needs, so the WBP only
 * handles layout. Assign the WBP subclasses on the player controller Blueprint.
 */
UCLASS(Abstract)
class DRIFTLINE_API UDriftUserWidget : public UUserWidget
{
	GENERATED_BODY()

protected:

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	ADriftHeroCharacter* GetHero() const;

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	UDriftInventoryComponent* GetInventory() const;

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	UDriftProgressionSubsystem* GetProgression() const;

	/** Closes this menu via the player controller (restores game input). */
	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	void CloseMenu();
};

/** Hero select shown at a landing pad. */
UCLASS(Abstract)
class DRIFTLINE_API UDriftLandingPadWidget : public UDriftUserWidget
{
	GENERATED_BODY()

public:

	void SetLandingPad(ADriftLandingPad* Pad) { LandingPad = Pad; }

protected:

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	TArray<UDriftHeroData*> GetAvailableHeroes() const;

	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	void SelectHero(UDriftHeroData* Hero);

	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	void ReturnToShip();

	UPROPERTY(BlueprintReadOnly, Category = "Drift|UI")
	TObjectPtr<ADriftLandingPad> LandingPad;
};

/** Planet select on the ship. */
UCLASS(Abstract)
class DRIFTLINE_API UDriftGalaxyMapWidget : public UDriftUserWidget
{
	GENERATED_BODY()

protected:

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	TArray<UDriftPlanetData*> GetPlanets() const;

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	bool IsPlanetUnlocked(const UDriftPlanetData* Planet) const;

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	float GetPlanetCompletion(const UDriftPlanetData* Planet) const;

	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	bool TravelTo(UDriftPlanetData* Planet, UDriftHeroData* Hero);
};

/** Radial weapon select. Highlight while open; the highlighted weapon is equipped when the wheel closes. */
UCLASS(Abstract)
class DRIFTLINE_API UDriftWeaponWheelWidget : public UDriftUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	TArray<UDriftWeaponData*> GetWeapons() const;

	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	void HighlightWeapon(int32 Index) { HighlightedIndex = Index; }

	/** Picks the slot under a stick/mouse direction (X right, Y up). Returns the index or INDEX_NONE. */
	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	int32 HighlightFromDirection(FVector2D Direction);

	UPROPERTY(BlueprintReadOnly, Category = "Drift|UI")
	int32 HighlightedIndex = INDEX_NONE;
};

/** Pause screen with the current planet's checklist. */
UCLASS(Abstract)
class DRIFTLINE_API UDriftPauseWidget : public UDriftUserWidget
{
	GENERATED_BODY()

protected:

	UFUNCTION(BlueprintPure, Category = "Drift|UI")
	UDriftPlanetData* GetCurrentPlanet() const;

	UFUNCTION(BlueprintCallable, Category = "Drift|UI")
	void ResetAllProgress();
};

class UDriftMenuButton;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDriftMenuButtonClicked, UDriftMenuButton*, Button);

/** Label + button pair, same pattern as the Asteroid menu button. */
UCLASS()
class DRIFTLINE_API UDriftMenuButton : public UUserWidget
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button", meta = (ExposeOnSpawn = true))
	FText ButtonText = FText::FromString(TEXT("Button"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	int32 FontSize = 24;

	/** Free payload so lists of buttons can carry what they represent (a planet, a hero...). */
	UPROPERTY(BlueprintReadWrite, Category = "Button", meta = (ExposeOnSpawn = true))
	TObjectPtr<UObject> Payload;

	UPROPERTY(BlueprintAssignable, Category = "Button")
	FOnDriftMenuButtonClicked OnClicked;

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Label;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button;

private:

	UFUNCTION()
	void HandleButtonClicked();
};
