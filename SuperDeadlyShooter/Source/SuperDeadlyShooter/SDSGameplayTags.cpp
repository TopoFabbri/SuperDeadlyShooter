#include "SDSGameplayTags.h"

namespace SDSGameplayTags
{
	// Input Tags
	UE_DEFINE_GAMEPLAY_TAG(Input_Move, "Input.Move");
	UE_DEFINE_GAMEPLAY_TAG(Input_Look, "Input.Look");
	UE_DEFINE_GAMEPLAY_TAG(Input_Fire, "Input.Fire");
	UE_DEFINE_GAMEPLAY_TAG(Input_Reload, "Input.Reload");
	UE_DEFINE_GAMEPLAY_TAG(Input_Jump, "Input.Jump");

	// Character States
	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Dead");
	UE_DEFINE_GAMEPLAY_TAG(State_Firing, "State.Firing");
	UE_DEFINE_GAMEPLAY_TAG(State_Reloading, "State.Reloading");

	// Weapon Types
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Rifle, "Weapon.Rifle");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Pistol, "Weapon.Pistol");
	UE_DEFINE_GAMEPLAY_TAG(Weapon_Shotgun, "Weapon.Shotgun");
}
