// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

/** Helpers for placeholder visuals built from the engine's basic shapes (whose material exposes a "Color" parameter). */
namespace DriftGreybox
{
	/** Constructor-only: creates a static mesh component using /Engine/BasicShapes/<Shape>. */
	inline UStaticMeshComponent* CreateShape(UObject* Owner, FName ComponentName, const TCHAR* ShapePath)
	{
		ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(ShapePath);
		UStaticMeshComponent* Component = Owner->CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
		if (Mesh.Succeeded())
		{
			Component->SetStaticMesh(Mesh.Object);
		}
		return Component;
	}

	inline void Tint(UStaticMeshComponent* Component, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* MID = Component ? Component->CreateDynamicMaterialInstance(0) : nullptr)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}

	inline const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	inline const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	inline const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	inline const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone.Cone");
}
