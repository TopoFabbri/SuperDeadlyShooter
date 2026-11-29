// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SDSPlayerMeleeComponent.generated.h"

class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnMeleeExecutedSignature,
	bool, bHitTarget,
	float, DamageDealt
);

/**
 * Reusable player close-range melee strike component.
 * Reads BaseMeleeDamage from the owner's USDSAttributeSet and applies Damage.Type.Melee
 * via ISDSDamageableInterface without consuming weapon ammo.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSPlayerMeleeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSPlayerMeleeComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee")
	float MeleeRange = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee")
	float MeleeSweepRadius = 55.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee")
	float MeleeCooldown = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee")
	float FallbackMeleeDamage = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee|Debug")
	bool bDrawDebugSweep = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee|Audio")
	TObjectPtr<USoundBase> SwingSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Melee|Audio")
	TObjectPtr<USoundBase> HitSound;

	UPROPERTY(BlueprintAssignable, Category = "Melee|Events")
	FSDSOnMeleeExecutedSignature OnMeleeExecuted;

	/** Attempts a forward melee sweep from the owner's viewpoint. Returns true if executed. */
	UFUNCTION(BlueprintCallable, Category = "Melee")
	bool TryPerformMelee();

protected:
	float ResolveMeleeDamage() const;
	bool IsOwnerDead() const;

private:
	double LastMeleeTimeSeconds = -1000.0;
};
