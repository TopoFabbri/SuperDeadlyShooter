// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "SDSCharacterAnimInstance.generated.h"

/**
 * Shared AnimInstance base class for Player (Bob) and Enemies.
 * Drives Speed-based locomotion and exposes death state to ABP_SDS_Character.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSCharacterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	float Speed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bIsDead = false;

	UPROPERTY(BlueprintReadOnly, Category = "Animation")
	bool bIsAiming = false;
};
