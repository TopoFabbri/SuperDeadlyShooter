// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/SDSGameplayTags.h"

namespace SDSGameplayTags
{
	// States
	UE_DEFINE_GAMEPLAY_TAG(State_Alive, "State.Alive");
	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Dead");
	UE_DEFINE_GAMEPLAY_TAG(State_Invulnerable, "State.Invulnerable");
	UE_DEFINE_GAMEPLAY_TAG(State_Reloading, "State.Reloading");
	UE_DEFINE_GAMEPLAY_TAG(State_Interacting, "State.Interacting");
	UE_DEFINE_GAMEPLAY_TAG(State_Aiming, "State.Aiming");
	UE_DEFINE_GAMEPLAY_TAG(State_FlashlightOn, "State.FlashlightOn");

	// Weapon Slots
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Slot_MainArm, "Weapon.Slot.MainArm");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Slot_SideArm, "Weapon.Slot.SideArm");

	// Damage Types
	UE_DEFINE_GAMEPLAY_TAG(Damage_Type_Ranged_Trace, "Damage.Type.Ranged.Trace");
	UE_DEFINE_GAMEPLAY_TAG(Damage_Type_Ranged_Projectile, "Damage.Type.Ranged.Projectile");
	UE_DEFINE_GAMEPLAY_TAG(Damage_Type_Melee, "Damage.Type.Melee");

	// Pickups
	UE_DEFINE_GAMEPLAY_TAG(Pickup_Type_Health, "Pickup.Type.Health");
	UE_DEFINE_GAMEPLAY_TAG(Pickup_Type_Ammo_MainArm, "Pickup.Type.Ammo.MainArm");
	UE_DEFINE_GAMEPLAY_TAG(Pickup_Type_Ammo_SideArm, "Pickup.Type.Ammo.SideArm");

	// Items / Inventory
	UE_DEFINE_GAMEPLAY_TAG(Item_Key_0001, "Item.Key.0001");
	UE_DEFINE_GAMEPLAY_TAG(Item_Puzzle_Cog, "Item.Puzzle.Cog");
	UE_DEFINE_GAMEPLAY_TAG(Item_Puzzle_Fuse, "Item.Puzzle.Fuse");

	// Door / Quest
	UE_DEFINE_GAMEPLAY_TAG(Quest_Door_Key, "Quest.Door.Key");
	UE_DEFINE_GAMEPLAY_TAG(Quest_Door_Timer, "Quest.Door.Timer");

	// Interaction Failures
	UE_DEFINE_GAMEPLAY_TAG(Interaction_Fail_MissingItem, "Interaction.Fail.MissingItem");
	UE_DEFINE_GAMEPLAY_TAG(Interaction_Fail_WrongItem, "Interaction.Fail.WrongItem");
	UE_DEFINE_GAMEPLAY_TAG(Interaction_Fail_Locked, "Interaction.Fail.Locked");

	// Endings
	UE_DEFINE_GAMEPLAY_TAG(Ending_FinalA, "Ending.FinalA");
	UE_DEFINE_GAMEPLAY_TAG(Ending_FinalB, "Ending.FinalB");
	UE_DEFINE_GAMEPLAY_TAG(Ending_FinalBPlus, "Ending.FinalBPlus");
	UE_DEFINE_GAMEPLAY_TAG(Ending_FinalC, "Ending.FinalC");
	UE_DEFINE_GAMEPLAY_TAG(Ending_FinalZ, "Ending.FinalZ");

	bool AreNativeTagsLoaded()
	{
		const FNativeGameplayTag* Tags[] = {
			&State_Alive,
			&State_Dead,
			&State_Invulnerable,
			&State_Reloading,
			&State_Interacting,
			&State_Aiming,
			&State_FlashlightOn,
			&Weapon_Slot_MainArm,
			&Weapon_Slot_SideArm,
			&Damage_Type_Ranged_Trace,
			&Damage_Type_Ranged_Projectile,
			&Damage_Type_Melee,
			&Pickup_Type_Health,
			&Pickup_Type_Ammo_MainArm,
			&Pickup_Type_Ammo_SideArm,
			&Item_Key_0001,
			&Item_Puzzle_Cog,
			&Item_Puzzle_Fuse,
			&Quest_Door_Key,
			&Quest_Door_Timer,
			&Interaction_Fail_MissingItem,
			&Interaction_Fail_WrongItem,
			&Interaction_Fail_Locked,
			&Ending_FinalA,
			&Ending_FinalB,
			&Ending_FinalBPlus,
			&Ending_FinalC,
			&Ending_FinalZ
		};

		for (const FNativeGameplayTag* Tag : Tags)
		{
			if (!Tag || !Tag->GetTag().IsValid())
			{
				return false;
			}
		}
		return true;
	}

	int32 GetRegisteredTagCount()
	{
		return 28;
	}
}
