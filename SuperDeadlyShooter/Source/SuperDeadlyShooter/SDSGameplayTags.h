#pragma once

#include "NativeGameplayTags.h"

namespace SDSGameplayTags
{
	// Input Tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Move);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Look);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Fire);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Reload);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Jump);

	// Character States
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Dead);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Firing);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Reloading);

	// Weapon Types
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Rifle);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Pistol);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Weapon_Shotgun);
}
