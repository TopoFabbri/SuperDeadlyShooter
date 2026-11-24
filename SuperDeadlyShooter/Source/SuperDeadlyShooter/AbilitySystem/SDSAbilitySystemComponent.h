// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "SDSAbilitySystemComponent.generated.h"

/**
 * USDSAbilitySystemComponent
 * Custom Ability System Component for SuperDeadlyShooter.
 * Configured for single-player execution by default.
 */
UCLASS(ClassGroup = (AbilitySystem), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	USDSAbilitySystemComponent();
};
