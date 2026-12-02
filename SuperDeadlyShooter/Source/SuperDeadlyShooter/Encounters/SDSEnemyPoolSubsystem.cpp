#include "Encounters/SDSEnemyPoolSubsystem.h"

#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyCharacter.h"
#include "Engine/World.h"
#include "SuperDeadlyShooter.h"

bool USDSEnemyPoolSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void USDSEnemyPoolSubsystem::Deinitialize()
{
	AvailableEnemies.Empty();
	ActiveEnemies.Empty();
	Super::Deinitialize();
}

void USDSEnemyPoolSubsystem::PrewarmPool(int32 Count, TSubclassOf<ASDSEnemyCharacter> EnemyClass)
{
	if (Count <= 0)
	{
		return;
	}

	const FTransform ParkTransform(FRotator::ZeroRotator, FVector(0.0f, 0.0f, -5000.0f));
	int32 SpawnedCount = 0;

	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (ASDSEnemyCharacter* NewEnemy = SpawnPooledEnemy(ParkTransform, EnemyClass))
		{
			NewEnemy->SetOwningPool(this);
			NewEnemy->DeactivateForPool();
			AvailableEnemies.Add(NewEnemy);
			++SpawnedCount;
		}
	}

	SDS_LOG(Log, TEXT("EnemyPool prewarmed %d enemies (Available=%d)"), SpawnedCount, AvailableEnemies.Num());
}

ASDSEnemyCharacter* USDSEnemyPoolSubsystem::AcquireEnemy(
	const FTransform& SpawnTransform,
	USDSEnemyArchetypeDataAsset* Archetype,
	TSubclassOf<ASDSEnemyCharacter> EnemyClass)
{
	UClass* DesiredClass = EnemyClass ? EnemyClass.Get() : ASDSEnemyCharacter::StaticClass();
	ASDSEnemyCharacter* AcquiredEnemy = nullptr;

	for (int32 Index = AvailableEnemies.Num() - 1; Index >= 0; --Index)
	{
		ASDSEnemyCharacter* Candidate = AvailableEnemies[Index].Get();
		if (!IsValid(Candidate))
		{
			AvailableEnemies.RemoveAtSwap(Index);
			continue;
		}

		if (Candidate->IsA(DesiredClass))
		{
			AvailableEnemies.RemoveAtSwap(Index);
			AcquiredEnemy = Candidate;
			break;
		}
	}

	if (!AcquiredEnemy)
	{
		AcquiredEnemy = SpawnPooledEnemy(SpawnTransform, DesiredClass);
		if (!AcquiredEnemy)
		{
			return nullptr;
		}
		AcquiredEnemy->SetOwningPool(this);
	}
	else
	{
		AcquiredEnemy->SetOwningPool(this);
		AcquiredEnemy->ActivateFromPool(SpawnTransform);
	}

	if (Archetype)
	{
		AcquiredEnemy->ApplyArchetype(Archetype);
	}

	ActiveEnemies.AddUnique(AcquiredEnemy);
	return AcquiredEnemy;
}

void USDSEnemyPoolSubsystem::ReleaseEnemy(ASDSEnemyCharacter* Enemy)
{
	if (!IsValid(Enemy))
	{
		return;
	}

	ActiveEnemies.Remove(Enemy);

	if (Enemy->IsInPool())
	{
		return;
	}

	Enemy->SetOwningPool(this);
	Enemy->DeactivateForPool();
	AvailableEnemies.AddUnique(Enemy);
}

ASDSEnemyCharacter* USDSEnemyPoolSubsystem::SpawnPooledEnemy(const FTransform& SpawnTransform, TSubclassOf<ASDSEnemyCharacter> EnemyClass)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	UClass* ClassToSpawn = EnemyClass ? EnemyClass.Get() : ASDSEnemyCharacter::StaticClass();
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	return World->SpawnActor<ASDSEnemyCharacter>(
		ClassToSpawn,
		SpawnTransform.GetLocation(),
		SpawnTransform.GetRotation().Rotator(),
		SpawnParams);
}
