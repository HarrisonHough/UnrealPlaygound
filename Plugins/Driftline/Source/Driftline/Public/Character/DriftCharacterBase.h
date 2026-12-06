// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "DriftCharacterBase.generated.h"

class UDriftAbilitySystemComponent;
class UDriftAttributeSet;
class UDriftWeaponComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDriftCharacterDeathSignature, ADriftCharacterBase*, Character, AActor*, Killer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDriftCharacterDamagedSignature, ADriftCharacterBase*, Character, AActor*, DamageInstigator, float, Damage);

/**
 * Shared base for heroes and enemies: ability system, attributes, weapons, death handling, and forgiving jump input
 * (coyote time + jump buffering).
 *
 * Visuals are a tinted placeholder static mesh so everything is readable in greybox; swap BodyMesh for a skeletal
 * mesh (GetMesh()) once characters have art.
 */
UCLASS(Abstract)
class DRIFTLINE_API ADriftCharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:

	ADriftCharacterBase(const FObjectInitializer& ObjectInitializer);

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UDriftAbilitySystemComponent* GetDriftAbilitySystemComponent() const { return AbilitySystemComponent; }
	UDriftAttributeSet* GetAttributeSet() const { return AttributeSet; }
	UDriftWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

	/** Heroes are on the player team; enemies are not. Targeting and AI use this. */
	virtual bool IsPlayerTeam() const { return false; }

	UFUNCTION(BlueprintPure, Category = "Drift|Character")
	bool IsDead() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Character")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Character")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Character")
	float GetShield() const;

	UFUNCTION(BlueprintPure, Category = "Drift|Character")
	float GetMaxShield() const;

	/** Where weapons fire from. Uses BodyMesh's "Muzzle" socket if present. */
	virtual FVector GetMuzzleLocation() const;

	/** Point other actors aim at. */
	virtual FVector GetAimTargetLocation() const { return GetActorLocation() + FVector(0.f, 0.f, 20.f); }

	void SetBodyColor(const FLinearColor& Color);

	UPROPERTY(BlueprintAssignable, Category = "Drift|Character")
	FDriftCharacterDeathSignature OnDeath;

	UPROPERTY(BlueprintAssignable, Category = "Drift|Character")
	FDriftCharacterDamagedSignature OnDamaged;

	// ACharacter
	virtual void Jump() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnJumped_Implementation() override;

protected:

	virtual void BeginPlay() override;
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode) override;

	/** Initialises the ASC's actor info. Called once the owner/avatar are known. */
	virtual void InitAbilityActorInfo();

	virtual void HandleDamaged(AActor* DamageInstigator, float Damage, float NewHealth);
	virtual void HandleDeath(AActor* Killer);

	UFUNCTION(BlueprintImplementableEvent, Category = "Drift|Character", meta = (DisplayName = "On Death"))
	void K2_OnDeath(AActor* Killer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Character")
	TObjectPtr<UDriftAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UDriftAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Character")
	TObjectPtr<UDriftWeaponComponent> WeaponComponent;

	/** Greybox body. Hidden automatically if a skeletal mesh is assigned to GetMesh(). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Character")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Grace period after walking off a ledge during which jump still works. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Movement")
	float CoyoteTime = 0.15f;

	/** Jump presses this close before landing are executed on landing. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Movement")
	float JumpBufferTime = 0.15f;

	/** Seconds before a dead body is removed. */
	UPROPERTY(EditDefaultsOnly, Category = "Drift|Character")
	float CorpseLifeSpan = 3.f;

private:

	double LeftGroundTime = -1.0;
	double BufferedJumpTime = -1.0;
	bool bCoyoteJumpAvailable = false;
};
