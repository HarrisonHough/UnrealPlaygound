// Fill out your copyright notice in the Description page of Project Settings.

#include "DriftGameplayTags.h"

namespace DriftTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Fire, "InputTag.Fire", "Fire equipped weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Aim, "InputTag.Aim", "Hold to aim over the shoulder.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Dodge, "InputTag.Dodge", "Dodge roll.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Interact, "InputTag.Interact", "Interact with the nearest interactable.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Ability_Primary, "InputTag.Ability.Primary", "Hero primary traversal ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Ability_Secondary, "InputTag.Ability.Secondary", "Hero secondary traversal ability.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "Character is dead.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Aiming, "State.Aiming", "Character is aiming over the shoulder.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "Character is mid-dodge.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Invulnerable, "State.Invulnerable", "Incoming damage is ignored.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Hovering, "State.Hovering", "Character is hovering.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Phasing, "State.Phasing", "Character is phased and can pass energy barriers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_MagBoots, "State.MagBoots", "Mag-boots engaged.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Traversal_Grapple, "Traversal.Grapple", "Can use grapple points.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Traversal_MagBoots, "Traversal.MagBoots", "Can use magnetic surfaces.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Traversal_Vent, "Traversal.Vent", "Small enough to pass through vents.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Traversal_Phase, "Traversal.Phase", "Can phase through energy barriers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Traversal_RadiationImmune, "Traversal.RadiationImmune", "Ignores radiation hazard volumes.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(SetByCaller_Damage, "SetByCaller.Damage", "Damage magnitude for the damage gameplay effect.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ammo_Pulse, "Ammo.Pulse", "Pulse pistol ammo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ammo_Rivet, "Ammo.Rivet", "Rivet cannon ammo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ammo_Arc, "Ammo.Arc", "Arc beam charge.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Key_Red, "Key.Red", "Red keycard.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Key_Blue, "Key.Blue", "Blue keycard.");
}
