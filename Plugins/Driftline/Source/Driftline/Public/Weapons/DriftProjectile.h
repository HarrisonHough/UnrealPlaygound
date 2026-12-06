// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DriftProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Simple damaging projectile with optional splash. */
UCLASS()
class DRIFTLINE_API ADriftProjectile : public AActor
{
	GENERATED_BODY()

public:

	ADriftProjectile();

	void InitProjectile(float InDamage, float Speed, const FLinearColor& Color);

protected:

	virtual void BeginPlay() override;

	UFUNCTION()
	void OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drift|Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	/** Damage falls off linearly to zero at this radius. 0 = direct hit only. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drift|Projectile")
	float SplashRadius = 0.f;

	float Damage = 10.f;
};
