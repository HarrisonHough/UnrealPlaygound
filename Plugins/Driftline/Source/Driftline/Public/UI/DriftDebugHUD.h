// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DriftDebugHUD.generated.h"

/**
 * Canvas HUD that works with zero assets: crosshair, health/shield, weapon & ammo, progression counters,
 * interact prompt, lock-on marker and pickup toasts. Turn off bDrawHUD once a UMG HUD widget replaces it.
 */
UCLASS()
class DRIFTLINE_API ADriftDebugHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

	UFUNCTION(BlueprintCallable, Category = "Drift|HUD")
	void PushToast(const FText& Message);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|HUD")
	bool bDrawDriftHUD = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drift|HUD")
	float ToastDuration = 2.5f;

private:

	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);
	void DrawTextLine(const FString& Text, float X, float& Y, const FLinearColor& Color = FLinearColor::White, float Scale = 1.2f);

	struct FToast
	{
		FText Message;
		double ExpireTime;
	};
	TArray<FToast> Toasts;
};
