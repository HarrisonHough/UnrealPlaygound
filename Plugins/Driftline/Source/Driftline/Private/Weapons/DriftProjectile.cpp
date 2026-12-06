// Fill out your copyright notice in the Description page of Project Settings.

#include "Weapons/DriftProjectile.h"
#include "Character/DriftCharacterBase.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DriftCombatLibrary.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ADriftProjectile::ADriftProjectile()
{
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(10.f);
	Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Collision->SetCanEverAffectNavigation(false);
	RootComponent = Collision;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.2f));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 4000.f;
	Movement->MaxSpeed = 4000.f;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;

	InitialLifeSpan = 4.f;
}

void ADriftProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* OwnerActor = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(OwnerActor, true);
	}
	Collision->OnComponentHit.AddDynamic(this, &ADriftProjectile::OnProjectileHit);
}

void ADriftProjectile::InitProjectile(float InDamage, float Speed, const FLinearColor& Color)
{
	Damage = InDamage;
	Movement->Velocity = GetActorForwardVector() * Speed;
	Movement->MaxSpeed = Speed;

	if (UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void ADriftProjectile::OnProjectileHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	AActor* DamageInstigator = GetOwner();

	if (SplashRadius > 0.f)
	{
		TArray<FOverlapResult> Overlaps;
		GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(SplashRadius));

		TSet<AActor*> Damaged;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Victim = Overlap.GetActor();
			if (Victim && Victim != DamageInstigator && !Damaged.Contains(Victim))
			{
				Damaged.Add(Victim);
				const float Falloff = 1.f - FMath::Clamp(FVector::Dist(Victim->GetActorLocation(), GetActorLocation()) / SplashRadius, 0.f, 1.f);
				UDriftCombatLibrary::ApplyDamage(DamageInstigator, Victim, Damage * Falloff);
			}
		}
	}
	else if (OtherActor && OtherActor != DamageInstigator)
	{
		UDriftCombatLibrary::ApplyDamage(DamageInstigator, OtherActor, Damage);
	}

	Destroy();
}
