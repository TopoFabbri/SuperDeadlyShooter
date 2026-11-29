#include "AI/SDSEnemyMeleeAttackBehavior.h"
#include "AI/SDSEnemyCharacter.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Combat/SDSDamageableInterface.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

USDSEnemyMeleeAttackBehavior::USDSEnemyMeleeAttackBehavior()
{
	static ConstructorHelpers::FObjectFinder<USoundBase> AttackSoundFinder(TEXT("/Game/Audio/Cues/SC_Enemy_MeleeAttack.SC_Enemy_MeleeAttack"));
	if (AttackSoundFinder.Succeeded())
	{
		AttackSound = AttackSoundFinder.Object;
	}
}

bool USDSEnemyMeleeAttackBehavior::CanAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const
{
	if (!Super::CanAttack_Implementation(Enemy, Target))
	{
		return false;
	}

	if (const FTimerHandle* ExistingHandle = ActiveWindupTimers.Find(Enemy))
	{
		if (UWorld* World = Enemy->GetWorld())
		{
			if (World->GetTimerManager().IsTimerActive(*ExistingHandle))
			{
				return false;
			}
		}
	}

	return true;
}

void USDSEnemyMeleeAttackBehavior::ExecuteAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target)
{
	if (!Enemy || !Target)
	{
		return;
	}

	UWorld* World = Enemy->GetWorld();
	if (!World)
	{
		return;
	}

	// Yaw-only facing toward target
	FVector ToTarget = Target->GetActorLocation() - Enemy->GetActorLocation();
	ToTarget.Z = 0.f;
	if (!ToTarget.IsNearlyZero())
	{
		Enemy->SetActorRotation(ToTarget.Rotation());
	}

	Enemy->PlayMeleeTelegraph();

	TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak(Enemy);
	TWeakObjectPtr<AActor> TargetWeak(Target);

	if (WindupDuration <= KINDA_SMALL_NUMBER)
	{
		PerformMeleeStrike(EnemyWeak, TargetWeak);
		return;
	}

	FTimerHandle& Handle = ActiveWindupTimers.FindOrAdd(EnemyWeak);
	World->GetTimerManager().ClearTimer(Handle);

	FTimerDelegate Delegate;
	Delegate.BindUObject(this, &USDSEnemyMeleeAttackBehavior::PerformMeleeStrike, EnemyWeak, TargetWeak);
	World->GetTimerManager().SetTimer(Handle, Delegate, WindupDuration, false);
}

void USDSEnemyMeleeAttackBehavior::CancelAttack_Implementation(ASDSEnemyCharacter* Enemy)
{
	CancelWindupForEnemy(Enemy);
}

void USDSEnemyMeleeAttackBehavior::CancelWindupForEnemy(ASDSEnemyCharacter* Enemy)
{
	if (!Enemy)
	{
		return;
	}

	TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak(Enemy);
	if (FTimerHandle* Handle = ActiveWindupTimers.Find(EnemyWeak))
	{
		if (UWorld* World = Enemy->GetWorld())
		{
			World->GetTimerManager().ClearTimer(*Handle);
		}
		ActiveWindupTimers.Remove(EnemyWeak);
	}

	Enemy->ResetBodyVisuals();
}

void USDSEnemyMeleeAttackBehavior::PerformMeleeStrike(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak)
{
	ASDSEnemyCharacter* Enemy = EnemyWeak.Get();
	if (!Enemy)
	{
		ActiveWindupTimers.Remove(EnemyWeak);
		return;
	}

	ActiveWindupTimers.Remove(EnemyWeak);

	if (ISDSDamageableInterface::Execute_IsDead(Enemy))
	{
		return;
	}

	Enemy->PlayMeleeStrikeFeedback();

	if (AttackSound)
	{
		UGameplayStatics::PlaySoundAtLocation(Enemy, AttackSound, Enemy->GetActorLocation());
	}

	UWorld* World = Enemy->GetWorld();
	if (!World)
	{
		return;
	}

	float DamageAmount = FallbackDamage;
	if (const USDSAttributeSet* Attrs = Enemy->GetAttributeSet())
	{
		if (Attrs->GetBaseMeleeDamage() > 0.f)
		{
			DamageAmount = Attrs->GetBaseMeleeDamage();
		}
	}

	const FVector StrikeCenter = Enemy->GetActorLocation() + Enemy->GetActorForwardVector() * MeleeForwardOffset;
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSMeleeAttack), false, Enemy);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		StrikeCenter,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(MeleeRadius),
		QueryParams);

	TSet<AActor*> HitActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* HitActor = Overlap.GetActor();
		if (!HitActor || HitActor == Enemy || HitActors.Contains(HitActor))
		{
			continue;
		}

		// Avoid friendly fire on other enemies
		if (HitActor->IsA(ASDSEnemyCharacter::StaticClass()))
		{
			continue;
		}

		if (HitActor->GetClass()->ImplementsInterface(USDSDamageableInterface::StaticClass()))
		{
			HitActors.Add(HitActor);

			FHitResult HitResult;
			HitResult.ImpactPoint = HitActor->GetActorLocation();
			HitResult.Location = HitActor->GetActorLocation();
			HitResult.ImpactNormal = (HitActor->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal();
			HitResult.Normal = HitResult.ImpactNormal;

			ISDSDamageableInterface::Execute_ReceiveDamage(
				HitActor,
				DamageAmount,
				SDSGameplayTags::Damage_Type_Melee,
				Enemy,
				HitResult);
		}
	}
}
