#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyAttackBehavior.h"
#include "AI/SDSEnemyCharacter.h"
#include "Combat/SDSDamageableInterface.h"
#include "Kismet/GameplayStatics.h"

USDSEnemyAIComponent::USDSEnemyAIComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void USDSEnemyAIComponent::BeginPlay()
{
	Super::BeginPlay();
}

void USDSEnemyAIComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (Owner->Implements<USDSDamageableInterface>() && ISDSDamageableInterface::Execute_IsDead(Owner))
	{
		if (CurrentState != ESDSEnemyAIState::Dead)
		{
			TargetActor.Reset();
			SetAIState(ESDSEnemyAIState::Dead);
		}
		return;
	}

	const USDSEnemyArchetypeDataAsset* Archetype = GetEnemyArchetype();
	const float AggroRadius = Archetype ? Archetype->AggroRadius : 1500.f;
	const float LoseSightRadius = Archetype ? Archetype->LoseSightRadius : 2200.f;
	const float AttackRange = GetAttackRange();

	if (CurrentState == ESDSEnemyAIState::Idle)
	{
		if (bAutoAggroByRadius)
		{
			if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
			{
				const float DistSq = FVector::DistSquared(Owner->GetActorLocation(), PlayerPawn->GetActorLocation());
				if (DistSq <= FMath::Square(AggroRadius))
				{
					TriggerAggro(PlayerPawn);
				}
			}
		}
		return;
	}

	AActor* Target = TargetActor.Get();
	if (!Target || (Target->Implements<USDSDamageableInterface>() && ISDSDamageableInterface::Execute_IsDead(Target)))
	{
		TargetActor.Reset();
		SetAIState(ESDSEnemyAIState::Idle);
		return;
	}

	const float DistSq = FVector::DistSquared(Owner->GetActorLocation(), Target->GetActorLocation());
	if (bAutoAggroByRadius && LoseSightRadius > 0.f && DistSq > FMath::Square(LoseSightRadius))
	{
		TargetActor.Reset();
		SetAIState(ESDSEnemyAIState::Idle);
		return;
	}

	bool bHasLOS = true;
	ASDSEnemyCharacter* EnemyChar = Cast<ASDSEnemyCharacter>(Owner);
	if (Archetype && Archetype->AttackBehavior && EnemyChar)
	{
		bHasLOS = Archetype->AttackBehavior->HasLineOfSightToTarget(EnemyChar, Target);
	}

	if (DistSq <= FMath::Square(AttackRange) && bHasLOS)
	{
		SetAIState(ESDSEnemyAIState::Attacking);

		if (Archetype && Archetype->AttackBehavior)
		{
			const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
			const float Cooldown = Archetype->AttackBehavior->AttackCooldown > 0.f
				? Archetype->AttackBehavior->AttackCooldown
				: Archetype->AttackCooldown;

			if (EnemyChar && (Now - LastAttackTime) >= Cooldown && Archetype->AttackBehavior->CanAttack(EnemyChar, Target))
			{
				LastAttackTime = Now;
				Archetype->AttackBehavior->ExecuteAttack(EnemyChar, Target);
			}
		}
	}
	else
	{
		SetAIState(ESDSEnemyAIState::Chasing);
	}
}

float USDSEnemyAIComponent::GetAttackRange() const
{
	if (const USDSEnemyArchetypeDataAsset* Archetype = GetEnemyArchetype())
	{
		if (Archetype->AttackBehavior && Archetype->AttackBehavior->AttackRange > 0.f)
		{
			return Archetype->AttackBehavior->AttackRange;
		}
		return Archetype->AttackRange;
	}
	return 160.f;
}

float USDSEnemyAIComponent::GetPreferredCombatRange() const
{
	if (const USDSEnemyArchetypeDataAsset* Archetype = GetEnemyArchetype())
	{
		if (Archetype->AttackBehavior)
		{
			const float Preferred = Archetype->AttackBehavior->GetPreferredCombatRange();
			if (Preferred > 0.f)
			{
				return Preferred;
			}
		}
	}
	return GetAttackRange();
}

bool USDSEnemyAIComponent::HasLineOfSightToTarget() const
{
	AActor* Target = TargetActor.Get();
	AActor* Owner = GetOwner();
	if (!Target || !Owner)
	{
		return false;
	}

	const USDSEnemyArchetypeDataAsset* Archetype = GetEnemyArchetype();
	ASDSEnemyCharacter* EnemyChar = Cast<ASDSEnemyCharacter>(Owner);
	if (Archetype && Archetype->AttackBehavior && EnemyChar)
	{
		return Archetype->AttackBehavior->HasLineOfSightToTarget(EnemyChar, Target);
	}

	return true;
}

void USDSEnemyAIComponent::TriggerAggro(AActor* NewTarget)
{
	if (!NewTarget || CurrentState == ESDSEnemyAIState::Dead)
	{
		return;
	}

	TargetActor = NewTarget;
	bAutoAggroByRadius = true;

	const float DistSq = GetOwner() ? FVector::DistSquared(GetOwner()->GetActorLocation(), NewTarget->GetActorLocation()) : MAX_FLT;
	bool bHasLOS = true;
	if (const USDSEnemyArchetypeDataAsset* Archetype = GetEnemyArchetype())
	{
		if (Archetype->AttackBehavior)
		{
			if (ASDSEnemyCharacter* EnemyChar = Cast<ASDSEnemyCharacter>(GetOwner()))
			{
				bHasLOS = Archetype->AttackBehavior->HasLineOfSightToTarget(EnemyChar, NewTarget);
			}
		}
	}

	if (DistSq <= FMath::Square(GetAttackRange()) && bHasLOS)
	{
		SetAIState(ESDSEnemyAIState::Attacking);
	}
	else
	{
		SetAIState(ESDSEnemyAIState::Chasing);
	}
}

void USDSEnemyAIComponent::ResetAI()
{
	TargetActor.Reset();
	LastAttackTime = -100.f;
	SetAIState(ESDSEnemyAIState::Idle);
}

void USDSEnemyAIComponent::SetAIState(ESDSEnemyAIState NewState)
{
	if (CurrentState != NewState)
	{
		const ESDSEnemyAIState OldState = CurrentState;
		CurrentState = NewState;
		OnAIStateChanged.Broadcast(OldState, NewState);
	}
}

const USDSEnemyArchetypeDataAsset* USDSEnemyAIComponent::GetEnemyArchetype() const
{
	if (const ASDSBaseCharacter* BaseChar = Cast<ASDSBaseCharacter>(GetOwner()))
	{
		return Cast<USDSEnemyArchetypeDataAsset>(BaseChar->GetActiveArchetype());
	}
	return nullptr;
}
