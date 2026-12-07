#include "AbilitySystem/PolarisGameplayTags.h"

namespace PolarisGameplayTags
{
	// Combat & Movement States
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Aiming, "State.Aiming", "Character is currently aiming down sights (ADS)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Sprinting, "State.Sprinting", "Character is sprinting");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_WeaponBlocked, "State.WeaponBlocked", "Weapon is obstructed by a wall or obstacle");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Action_Firing, "State.Action.Firing", "Character is firing a weapon");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Action_Reloading, "State.Action.Reloading", "Character is reloading a weapon");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Action_Dashing, "State.Action.Dashing", "Character is performing a directional dash");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Buff_OverloadShield, "State.Buff.OverloadShield", "Character has Overload Shield speed boost active");

	// State Blocking Dictionary
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Block_Fire, "State.Block.Fire", "Prevents weapon firing");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Block_Reload, "State.Block.Reload", "Prevents weapon reloading");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Block_Aim, "State.Block.Aim", "Prevents aiming down sights (ADS)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Block_Dash, "State.Block.Dash", "Prevents performing a dash");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Block_StaminaRegen, "State.Block.StaminaRegen", "Pauses passive stamina regeneration");

	// Equipped States
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Equipped_Rifle, "State.Equipped.Rifle", "Character has a rifle equipped in hands");

	// Abilities
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Combat_Fire, "Ability.Combat.Fire", "Ability to fire a weapon");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Combat_Reload, "Ability.Combat.Reload", "Ability to reload a weapon");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Mobility_Dash, "Ability.Mobility.Dash", "Ability to perform a directional dash");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Defense_OverloadShield, "Ability.Defense.OverloadShield", "Ability to restore shield and gain speed boost");

	// Cooldowns
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Ability_Dash, "Cooldown.Ability.Dash", "Cooldown tag for Dash ability");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Ability_OverloadShield, "Cooldown.Ability.OverloadShield", "Cooldown tag for Overload Shield ability");

	// SetByCaller Data
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Damage, "Data.Damage", "Gameplay effect data tag for damage");

	// Events
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Montage_ReloadCommit, "Event.Montage.ReloadCommit", "Event triggered when reload montage is committed");
}