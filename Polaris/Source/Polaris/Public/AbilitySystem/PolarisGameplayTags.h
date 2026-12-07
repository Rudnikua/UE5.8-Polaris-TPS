#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace PolarisGameplayTags
{
	// Combat & Movement States
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Aiming);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Sprinting);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_WeaponBlocked);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Action_Firing);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Action_Reloading);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Action_Dashing);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Buff_OverloadShield);

	// State Blocking Dictionary
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Block_Fire);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Block_Reload);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Block_Aim);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Block_Dash);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Block_StaminaRegen);

	// Equipped States
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Equipped_Rifle);

	// Abilities
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat_Fire);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Combat_Reload);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Mobility_Dash);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Defense_OverloadShield);

	// Cooldowns
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Ability_Dash);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Ability_OverloadShield);

	// SetByCaller Data
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Damage);

	// Events
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Montage_ReloadCommit);
}