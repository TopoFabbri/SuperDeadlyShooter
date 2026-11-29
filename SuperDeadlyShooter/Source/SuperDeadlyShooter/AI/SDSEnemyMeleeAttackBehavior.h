#pragma once

#include "CoreMinimal.h"
#include "AI/SDSEnemyAttackBehavior.h"
#include "SDSEnemyMeleeAttackBehavior.generated.h"

class ASDSEnemyCharacter;
class USoundBase;

/**
 * Melee attack behavior with windup telegraph, yaw-only facing, sphere overlap,
 * and ISDSDamageableInterface::Execute_ReceiveDamage with Damage.Type.Melee.
 */
UCLASS(Blueprintable, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSEnemyMeleeAttackBehavior : public USDSEnemyAttackBehavior
{
	GENERATED_BODY()

public:
	USDSEnemyMeleeAttackBehavior();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Melee")
	float WindupDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Melee")
	float MeleeRadius = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Melee")
	float MeleeForwardOffset = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Melee")
	float FallbackDamage = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior|Audio")
	TObjectPtr<USoundBase> AttackSound;

	virtual bool CanAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const override;
	virtual void ExecuteAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) override;
	virtual void CancelAttack_Implementation(ASDSEnemyCharacter* Enemy) override;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat|Melee")
	void CancelWindupForEnemy(ASDSEnemyCharacter* Enemy);

protected:
	void PerformMeleeStrike(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak);

	TMap<TWeakObjectPtr<ASDSEnemyCharacter>, FTimerHandle> ActiveWindupTimers;
};
