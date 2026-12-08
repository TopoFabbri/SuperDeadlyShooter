// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSProjectileFireBehavior.h"

#include "Core/SDSGameplayTags.h"
#include "Engine/World.h"
#include "Weapons/SDSPhysicsProjectile.h"
#include "Weapons/SDSWeaponDataAsset.h"

USDSProjectileFireBehavior::USDSProjectileFireBehavior()
{
	ProjectileClass = ASDSPhysicsProjectile::StaticClass();
}

bool USDSProjectileFireBehavior::ExecuteFire(const FSDSWeaponFireContext& Context, FSDSWeaponFireResult& OutResult)
{
	OutResult = FSDSWeaponFireResult();

	UWorld* World = Context.World ? Context.World.Get() : (Context.InstigatorActor ? Context.InstigatorActor->GetWorld() : nullptr);
	if (!World)
	{
		return false;
	}

	TSubclassOf<ASDSPhysicsProjectile> ClassToSpawn = ProjectileClass ? ProjectileClass : TSubclassOf<ASDSPhysicsProjectile>(ASDSPhysicsProjectile::StaticClass());
	const FVector LaunchDir = Context.AimDirection.IsNearlyZero() ? FVector::ForwardVector : Context.AimDirection.GetSafeNormal();
	const FVector SpawnLoc = Context.MuzzleLocation.IsNearlyZero() ? Context.AimOrigin : Context.MuzzleLocation;
	const FRotator SpawnRot = LaunchDir.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Context.InstigatorActor;
	SpawnParams.Instigator = Cast<APawn>(Context.InstigatorActor);

	ASDSPhysicsProjectile* Projectile = World->SpawnActor<ASDSPhysicsProjectile>(ClassToSpawn, SpawnLoc, SpawnRot, SpawnParams);
	if (!Projectile)
	{
		return false;
	}

	Projectile->LaunchSpeed = Context.bIsAiming ? (LaunchSpeed * ADSLaunchSpeedMultiplier) : LaunchSpeed;
	Projectile->ProjectileGravityScale = ProjectileGravityScale;
	Projectile->bBounceOnSurfaces = bBounceOnSurfaces;
	Projectile->Bounciness = Bounciness;
	Projectile->MaxBounces = MaxBounces;
	Projectile->ExplosionRadius = ExplosionRadius;
	Projectile->FuseTime = FuseTime;

	const float BaseDamage = Context.WeaponData ? Context.WeaponData->Damage : Projectile->BaseDamage;
	const float Damage = (Context.bIsAiming && Context.WeaponData)
		? BaseDamage * Context.WeaponData->ADSDamageMultiplier
		: BaseDamage;
	const FGameplayTag DamageTag = Context.WeaponData && Context.WeaponData->DamageTypeTag.IsValid()
		? Context.WeaponData->DamageTypeTag
		: SDSGameplayTags::Damage_Type_Ranged_Projectile;

	Projectile->InitializeProjectile(
		Context.InstigatorActor,
		Context.InstigatorController,
		LaunchDir,
		Damage,
		DamageTag);

	OutResult.bRolledHit = true;
	OutResult.TraceStart = SpawnLoc;
	OutResult.TraceEnd = SpawnLoc + LaunchDir * 100.f;
	return true;
}
