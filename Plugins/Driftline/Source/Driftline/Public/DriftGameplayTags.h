// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NativeGameplayTags.h"

/** Native gameplay tags used across Driftline. Add new tags here so C++ and data share one source of truth. */
namespace DriftTags
{
	// Ability input (routed to the hero's ability system component)
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Fire);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Aim);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Dodge);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Interact);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Ability_Primary);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Ability_Secondary);

	// States
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Aiming);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dodging);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Invulnerable);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Hovering);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Phasing);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_MagBoots);

	// Traversal capabilities a hero owns permanently (checked by gates and hazard volumes)
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Traversal_Grapple);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Traversal_MagBoots);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Traversal_Vent);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Traversal_Phase);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Traversal_RadiationImmune);

	// Effects
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SetByCaller_Damage);

	// Ammo types
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_Pulse);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_Rivet);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ammo_Arc);

	// Keys
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Key_Red);
	DRIFTLINE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Key_Blue);
}
