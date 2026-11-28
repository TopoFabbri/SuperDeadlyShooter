#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "SDSEnemyAttackBehavior.generated.h"

class ASDSEnemyCharacter;

/**
 * Abstract strategy base for enemy attack behaviors (Melee in Session 09, Ranged in Session 21).
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSEnemyAttackBehavior : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior")
	float AttackRange = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AttackBehavior")
	float AttackCooldown = 1.2f;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enemy|Combat")
	bool CanAttack(ASDSEnemyCharacter* Enemy, AActor* Target) const;
	virtual bool CanAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enemy|Combat")
	void ExecuteAttack(ASDSEnemyCharacter* Enemy, AActor* Target);
	virtual void ExecuteAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enemy|Combat")
	float GetPreferredCombatRange() const;
	virtual float GetPreferredCombatRange_Implementation() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enemy|Combat")
	bool HasLineOfSightToTarget(ASDSEnemyCharacter* Enemy, AActor* Target) const;
	virtual bool HasLineOfSightToTarget_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Enemy|Combat")
	void CancelAttack(ASDSEnemyCharacter* Enemy);
	virtual void CancelAttack_Implementation(ASDSEnemyCharacter* Enemy);
};
