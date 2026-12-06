// Fill out your copyright notice in the Description page of Project Settings.

#include "Input/DriftInputConfig.h"
#include "DriftGameplayTags.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = ValueType;
		return Action;
	}

	void MapKeyWithModifiers(UInputMappingContext* Context, const UInputAction* Action, const FKey& Key, bool bNegate, bool bSwizzle)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(Action, Key);
		if (bSwizzle)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		}
	}
}

UDriftInputConfig* UDriftInputConfig::CreateDefault(UObject* Outer)
{
	UDriftInputConfig* Config = NewObject<UDriftInputConfig>(Outer, TEXT("DriftDefaultInputConfig"));
	UInputMappingContext* Context = NewObject<UInputMappingContext>(Config, TEXT("IMC_DriftDefault"));
	Config->MappingContext = Context;

	Config->Move = MakeAction(Config, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	Config->LookMouse = MakeAction(Config, TEXT("IA_LookMouse"), EInputActionValueType::Axis2D);
	Config->LookStick = MakeAction(Config, TEXT("IA_LookStick"), EInputActionValueType::Axis2D);
	Config->Jump = MakeAction(Config, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	Config->LockOn = MakeAction(Config, TEXT("IA_LockOn"), EInputActionValueType::Boolean);
	Config->CycleTarget = MakeAction(Config, TEXT("IA_CycleTarget"), EInputActionValueType::Axis1D);
	Config->WeaponNext = MakeAction(Config, TEXT("IA_WeaponNext"), EInputActionValueType::Boolean);
	Config->WeaponPrev = MakeAction(Config, TEXT("IA_WeaponPrev"), EInputActionValueType::Boolean);
	Config->WeaponWheel = MakeAction(Config, TEXT("IA_WeaponWheel"), EInputActionValueType::Boolean);
	Config->Pause = MakeAction(Config, TEXT("IA_Pause"), EInputActionValueType::Boolean);

	// Move: WASD (X = right, Y = forward) + left stick
	MapKeyWithModifiers(Context, Config->Move, EKeys::W, false, true);
	MapKeyWithModifiers(Context, Config->Move, EKeys::S, true, true);
	MapKeyWithModifiers(Context, Config->Move, EKeys::D, false, false);
	MapKeyWithModifiers(Context, Config->Move, EKeys::A, true, false);
	Context->MapKey(Config->Move, EKeys::Gamepad_Left2D);

	// Look: positive Y = up for both mouse and stick; the controller converts to pitch
	Context->MapKey(Config->LookMouse, EKeys::Mouse2D);
	Context->MapKey(Config->LookStick, EKeys::Gamepad_Right2D);

	Context->MapKey(Config->Jump, EKeys::SpaceBar);
	Context->MapKey(Config->Jump, EKeys::Gamepad_FaceButton_Bottom);

	Context->MapKey(Config->LockOn, EKeys::MiddleMouseButton);
	Context->MapKey(Config->LockOn, EKeys::Gamepad_RightThumbstick);

	Context->MapKey(Config->CycleTarget, EKeys::Tab);
	Context->MapKey(Config->CycleTarget, EKeys::Gamepad_DPad_Right);
	MapKeyWithModifiers(Context, Config->CycleTarget, EKeys::Gamepad_DPad_Left, true, false);

	Context->MapKey(Config->WeaponNext, EKeys::MouseScrollUp);
	Context->MapKey(Config->WeaponNext, EKeys::Gamepad_RightShoulder);
	Context->MapKey(Config->WeaponPrev, EKeys::MouseScrollDown);
	Context->MapKey(Config->WeaponWheel, EKeys::Q);
	Context->MapKey(Config->WeaponWheel, EKeys::Gamepad_DPad_Up);
	Context->MapKey(Config->Pause, EKeys::Escape);
	Context->MapKey(Config->Pause, EKeys::Gamepad_Special_Right);

	auto AddAbilityAction = [Config, Context](const TCHAR* Name, const FGameplayTag& Tag, std::initializer_list<FKey> Keys)
	{
		UInputAction* Action = MakeAction(Config, Name, EInputActionValueType::Boolean);
		for (const FKey& Key : Keys)
		{
			Context->MapKey(Action, Key);
		}
		Config->AbilityInputActions.Add({Action, Tag});
	};

	AddAbilityAction(TEXT("IA_Fire"), DriftTags::InputTag_Fire, {EKeys::LeftMouseButton, EKeys::Gamepad_RightTriggerAxis});
	AddAbilityAction(TEXT("IA_Aim"), DriftTags::InputTag_Aim, {EKeys::RightMouseButton, EKeys::Gamepad_LeftTriggerAxis});
	AddAbilityAction(TEXT("IA_Dodge"), DriftTags::InputTag_Dodge, {EKeys::LeftShift, EKeys::Gamepad_FaceButton_Right});
	AddAbilityAction(TEXT("IA_Interact"), DriftTags::InputTag_Interact, {EKeys::E, EKeys::Gamepad_FaceButton_Left});
	AddAbilityAction(TEXT("IA_AbilityPrimary"), DriftTags::InputTag_Ability_Primary, {EKeys::F, EKeys::Gamepad_FaceButton_Top});
	AddAbilityAction(TEXT("IA_AbilitySecondary"), DriftTags::InputTag_Ability_Secondary, {EKeys::LeftControl, EKeys::Gamepad_LeftShoulder});

	return Config;
}
