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
