#pragma once

#include "CoreMinimal.h"
#include "AI/SDSEnemyAttackBehavior.h"
#include "SDSEnemyRangedAttackBehavior.generated.h"

class ASDSEnemyCharacter;
class ASDSPhysicsProjectile;
class USoundBase;

UENUM(BlueprintType)
enum class ESDSRangedFireMode : uint8
{
	Trace,
	Projectile
};

/**
 * Ranged attack behavior supporting hitscan trace and arcing physics projectiles,
 * with LOS checks, world-space telegraph laser, cone spread, and burst fire.
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSEnemyRangedAttackBehavior : public USDSEnemyAttackBehavior
{
	GENERATED_BODY()

public:
	USDSEnemyRangedAttackBehavior();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged")
	ESDSRangedFireMode FireMode = ESDSRangedFireMode::Trace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged", meta = (ClampMin = "100.0"))
	float PreferredCombatRange = 950.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged", meta = (ClampMin = "0.0"))
	float AimTelegraphDuration = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float AccuracySpread = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged", meta = (ClampMin = "1"))
	int32 BurstCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged", meta = (ClampMin = "0.01"))
	float BurstInterval = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged", meta = (ClampMin = "0.0"))
	float FallbackDamage = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged|Projectile")
	TSubclassOf<ASDSPhysicsProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged|Projectile", meta = (ClampMin = "100.0"))
	float ProjectileSpeed = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged|Projectile", meta = (ClampMin = "10.0"))
	float ProjectileExplosionRadius = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged|Projectile", meta = (ClampMin = "0.05"))
	float ProjectileFuseTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged|Projectile")
	bool bProjectileBounce = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Ranged")
	FColor TelegraphLaserColor = FColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Audio")
	TObjectPtr<USoundBase> FireSound;

	virtual float GetPreferredCombatRange_Implementation() const override;
	virtual bool HasLineOfSightToTarget_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const override;
	virtual bool CanAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const override;
	virtual void ExecuteAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) override;
	virtual void CancelAttack_Implementation(ASDSEnemyCharacter* Enemy) override;

protected:
	void DrawTelegraphLaser(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak);
	void BeginBurstFire(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak);
	void FireNextBurstShot(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak);
	void FireSingleShot(ASDSEnemyCharacter* Enemy, AActor* Target);
	void FaceTargetYawOnly(ASDSEnemyCharacter* Enemy, const AActor* Target) const;
	FVector GetMuzzleLocation(const ASDSEnemyCharacter* Enemy) const;

	TMap<TWeakObjectPtr<ASDSEnemyCharacter>, FTimerHandle> ActiveTelegraphTimers;
	TMap<TWeakObjectPtr<ASDSEnemyCharacter>, FTimerHandle> ActiveLaserTimers;
	TMap<TWeakObjectPtr<ASDSEnemyCharacter>, FTimerHandle> ActiveBurstTimers;
	TMap<TWeakObjectPtr<ASDSEnemyCharacter>, int32> RemainingBurstShots;
};
