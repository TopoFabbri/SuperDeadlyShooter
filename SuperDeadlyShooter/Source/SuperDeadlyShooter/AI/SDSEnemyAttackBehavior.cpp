#include "AI/SDSEnemyAttackBehavior.h"
#include "AI/SDSEnemyCharacter.h"

bool USDSEnemyAttackBehavior::CanAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const
{
	if (!Enemy || !Target)
	{
		return false;
	}

	const float DistSq = FVector::DistSquared(Enemy->GetActorLocation(), Target->GetActorLocation());
	return DistSq <= FMath::Square(AttackRange);
}

void USDSEnemyAttackBehavior::ExecuteAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target)
{
	// Implemented by subclasses (Session 09 Melee, Session 21 Ranged).
}

float USDSEnemyAttackBehavior::GetPreferredCombatRange_Implementation() const
{
	return AttackRange;
}

bool USDSEnemyAttackBehavior::HasLineOfSightToTarget_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const
{
	return Enemy != nullptr && Target != nullptr;
}

void USDSEnemyAttackBehavior::CancelAttack_Implementation(ASDSEnemyCharacter* Enemy)
{
	// Implemented by subclasses with active windup/telegraph timers.
}
