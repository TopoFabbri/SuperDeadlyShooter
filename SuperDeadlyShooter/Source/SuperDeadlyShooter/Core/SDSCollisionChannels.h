// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/EngineTypes.h"

/** Weapon trace channel (uses ECC_Visibility so engine Trigger/Overlap profiles ignore it while enemy PhysicsAsset bodies block it). */
inline constexpr ECollisionChannel ECC_WeaponTrace = ECC_Visibility;
