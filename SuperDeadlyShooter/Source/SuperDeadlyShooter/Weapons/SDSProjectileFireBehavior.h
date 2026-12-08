// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/SDSWeaponFireBehavior.h"
#include "SDSProjectileFireBehavior.generated.h"

class ASDSPhysicsProjectile;

/**
 * Weapon fire behavior that spawns a physics-simulated arcing/bouncing projectile.
 */
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSProjectileFireBehavior : public USDSWeaponFireBehavior
{
	GENERATED_BODY()

public:
	USDSProjectileFireBehavior();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile")
	TSubclassOf<ASDSPhysicsProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "100.0"))
	float LaunchSpeed = 1600.f;

	/** Launch speed multiplier applied while aiming down sights (ADS). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireBehavior|Projectile", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float ADSLaunchSpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "0.0"))
	float ProjectileGravityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile")
	bool bBounceOnSurfaces = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Bounciness = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "0"))
	int32 MaxBounces = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "10.0"))
	float ExplosionRadius = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "0.05"))
	float FuseTime = 2.5f;

	virtual bool ExecuteFire(const FSDSWeaponFireContext& Context, FSDSWeaponFireResult& OutResult) override;
};
