// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/DriftDebugHUD.h"
#include "AbilitySystem/DriftAbilitySystemComponent.h"
#include "Camera/DriftTargetingComponent.h"
#include "Character/DriftHeroCharacter.h"
#include "Character/DriftHeroData.h"
#include "DriftGameplayTags.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "Inventory/DriftInventoryComponent.h"
#include "Progression/DriftPlanetData.h"
#include "Progression/DriftProgressionSubsystem.h"
#include "Weapons/DriftWeaponComponent.h"
#include "Weapons/DriftWeaponData.h"
#include "World/DriftGate.h"
#include "World/DriftInteractable.h"

void ADriftDebugHUD::PushToast(const FText& Message)
{
	Toasts.Add({Message, GetWorld()->GetRealTimeSeconds() + ToastDuration});
}

void ADriftDebugHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X - 2.f, Y - 2.f, Width + 4.f, Height + 4.f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.f, 1.f), Height);
}

void ADriftDebugHUD::DrawTextLine(const FString& Text, float X, float& Y, const FLinearColor& Color, float Scale)
{
	DrawText(Text, Color, X, Y, nullptr, Scale);
	Y += 20.f * Scale;
}

void ADriftDebugHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!bDrawDriftHUD || !Canvas)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	ADriftHeroCharacter* Hero = Cast<ADriftHeroCharacter>(GetOwningPawn());
	const UDriftProgressionSubsystem* Progression = UDriftProgressionSubsystem::Get(this);

	if (Hero && !Hero->IsDead())
	{
		// Crosshair (tighter while aiming)
		const bool bAiming = Hero->GetDriftAbilitySystemComponent()->HasMatchingGameplayTag(DriftTags::State_Aiming);
		const float Gap = bAiming ? 4.f : 9.f;
		const FLinearColor CrossColor = bAiming ? FLinearColor(1.f, 0.9f, 0.3f) : FLinearColor::White;
		DrawLine(W * 0.5f - Gap - 8.f, H * 0.5f, W * 0.5f - Gap, H * 0.5f, CrossColor, 2.f);
		DrawLine(W * 0.5f + Gap, H * 0.5f, W * 0.5f + Gap + 8.f, H * 0.5f, CrossColor, 2.f);
		DrawLine(W * 0.5f, H * 0.5f - Gap - 8.f, W * 0.5f, H * 0.5f - Gap, CrossColor, 2.f);
		DrawLine(W * 0.5f, H * 0.5f + Gap, W * 0.5f, H * 0.5f + Gap + 8.f, CrossColor, 2.f);

		// Lock-on marker
		if (const AActor* Locked = Hero->GetTargetingComponent()->GetLockedTarget())
		{
			const FVector Screen = Project(Locked->GetActorLocation() + FVector(0.f, 0.f, 120.f));
			if (Screen.Z > 0.f)
			{
				DrawText(TEXT("v"), FLinearColor(1.f, 0.3f, 0.2f), Screen.X - 6.f, Screen.Y - 10.f, nullptr, 2.f);
			}
		}

		// Vitals, bottom-left
		float Y = H - 110.f;
		const UDriftHeroData* HeroData = Hero->GetHeroData();
		DrawTextLine(HeroData ? HeroData->DisplayName.ToString() : TEXT("Hero"), 30.f, Y, FLinearColor::White, 1.5f);
		DrawBar(30.f, Y + 4.f, 260.f, 14.f, Hero->GetHealth() / FMath::Max(Hero->GetMaxHealth(), 1.f), FLinearColor(0.2f, 0.9f, 0.3f));
		Y += 24.f;
		if (Hero->GetMaxShield() > 0.f)
		{
			DrawBar(30.f, Y, 260.f, 8.f, Hero->GetShield() / Hero->GetMaxShield(), FLinearColor(0.3f, 0.6f, 1.f));
		}

		// Weapon, bottom-right
		const UDriftWeaponComponent* Weapons = Hero->GetWeaponComponent();
		if (const UDriftWeaponData* Weapon = Weapons->GetCurrentWeapon())
		{
			const int32 Ammo = Weapons->GetCurrentAmmo();
			float WY = H - 90.f;
			DrawTextLine(Weapon->DisplayName.ToString(), W - 300.f, WY, FLinearColor::White, 1.5f);
			DrawTextLine(Ammo < 0 ? FString(TEXT("Ammo: --")) : FString::Printf(TEXT("Ammo: %d"), Ammo), W - 300.f, WY, Ammo == 0 ? FLinearColor::Red : FLinearColor::White);
		}

		// Interact prompt / locked gate reason, centre-bottom
		if (AActor* Interactable = Hero->FindBestInteractable())
		{
			const FString Prompt = FString::Printf(TEXT("[E / X]  %s"), *IDriftInteractable::Execute_GetInteractPrompt(Interactable).ToString());
			DrawText(Prompt, FLinearColor(0.4f, 1.f, 1.f), W * 0.5f - 120.f, H * 0.72f, nullptr, 1.4f);
		}
		else
		{
			for (TActorIterator<ADriftGate> It(GetWorld()); It; ++It)
			{
				if (!It->IsOpen() && FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation()) < 400.f && !It->MeetsRequirements(Hero))
				{
					DrawText(It->GetLockedReason().ToString(), FLinearColor(1.f, 0.5f, 0.4f), W * 0.5f - 120.f, H * 0.72f, nullptr, 1.3f);
					break;
				}
			}
		}
	}

	// Progression, top-left
	float Y = 30.f;
	if (Progression)
	{
		const UDriftPlanetData* Planet = Progression->GetCurrentPlanet();
		DrawTextLine(Planet ? Planet->DisplayName.ToString() : TEXT("The Wayfarer"), 30.f, Y, FLinearColor(1.f, 0.8f, 0.4f), 1.5f);
		if (Planet)
		{
			DrawTextLine(FString::Printf(TEXT("Completion %d%%"), FMath::RoundToInt(Progression->GetPlanetCompletion(Planet) * 100.f)), 30.f, Y);
		}
		DrawTextLine(FString::Printf(TEXT("Drive parts: %d   Survivors: %d"), Progression->GetDrivePartCount(), Progression->GetTotalSurvivorsRescued()), 30.f, Y);
	}
	if (const UDriftInventoryComponent* Inventory = Hero ? Hero->GetInventory() : nullptr)
	{
		DrawTextLine(FString::Printf(TEXT("Shards: %d"), Inventory->GetShards()), 30.f, Y, FLinearColor(0.8f, 0.5f, 1.f));
	}
	if (!Hero || Hero->IsDead())
	{
		DrawText(TEXT("Respawning..."), FLinearColor::White, W * 0.5f - 70.f, H * 0.45f, nullptr, 2.f);
	}

	// Toasts, top-centre
	const double Now = GetWorld()->GetRealTimeSeconds();
	Toasts.RemoveAll([Now](const FToast& Toast) { return Toast.ExpireTime < Now; });
	float TY = 80.f;
	for (const FToast& Toast : Toasts)
	{
		DrawText(Toast.Message.ToString(), FLinearColor(1.f, 1.f, 0.6f), W * 0.5f - 120.f, TY, nullptr, 1.5f);
		TY += 30.f;
	}
}
