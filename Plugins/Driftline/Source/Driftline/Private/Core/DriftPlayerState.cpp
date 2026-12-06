// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/DriftPlayerState.h"
#include "Inventory/DriftInventoryComponent.h"

ADriftPlayerState::ADriftPlayerState()
{
	Inventory = CreateDefaultSubobject<UDriftInventoryComponent>(TEXT("Inventory"));
}
