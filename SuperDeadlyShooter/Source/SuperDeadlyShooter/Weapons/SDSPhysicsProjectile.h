// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SDSPhysicsProjectile.generated.h"

class AController;
class UNiagaraSystem;
class UProjectileMovementComponent;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;

/**
 * Physics-simulated arcing and bouncing projectile with configurable fuse and radial explosion damage.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSPhysicsProjectile : public AActor
{
	GENERATED_BODY()

public:
	ASDSPhysicsProjectile();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ProjectileMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "100.0"))
	float LaunchSpeed = 1600.f;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile|Explosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InnerRadiusFraction = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile|Explosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinDamageFraction = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "0.05"))
	float FuseTime = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile", meta = (ClampMin = "0.0"))
	float BaseDamage = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile")
	FGameplayTag DamageTypeTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Projectile")
	bool bDamageInstigator = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|VFX")
	TObjectPtr<UNiagaraSystem> ExplosionVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> ExplosionSound;

	/** Initializes movement, instigator ignore, bounce binding, and fuse timer after spawn. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Projectile")
	void InitializeProjectile(
		AActor* InInstigator,
		AController* InController,
		const FVector& LaunchDirection,
		float InBaseDamage,
		FGameplayTag InDamageTypeTag);

	/** Detonates immediately, applying radial damage within ExplosionRadius. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Projectile")
	void Detonate();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleProjectileBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

	UPROPERTY(Transient)
	TObjectPtr<AActor> InstigatorActor;

	UPROPERTY(Transient)
	TObjectPtr<AController> InstigatorController;

	FTimerHandle FuseTimerHandle;
	int32 BounceCount = 0;
	bool bHasDetonated = false;
};
