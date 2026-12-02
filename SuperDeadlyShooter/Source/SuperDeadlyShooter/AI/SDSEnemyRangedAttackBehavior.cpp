#include "AI/SDSEnemyRangedAttackBehavior.h"
#include "AI/SDSEnemyCharacter.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Combat/SDSDamageableInterface.h"
#include "Core/SDSGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/SDSPhysicsProjectile.h"

USDSEnemyRangedAttackBehavior::USDSEnemyRangedAttackBehavior()
{
	AttackRange = 1350.f;
	AttackCooldown = 2.0f;
	ProjectileClass = ASDSPhysicsProjectile::StaticClass();

	static ConstructorHelpers::FObjectFinder<USoundBase> RangedFireFinder(TEXT("/Game/Audio/Cues/SC_Enemy_RangedFire.SC_Enemy_RangedFire"));
	if (RangedFireFinder.Succeeded())
	{
		FireSound = RangedFireFinder.Object;
	}
}

float USDSEnemyRangedAttackBehavior::GetPreferredCombatRange_Implementation() const
{
	return PreferredCombatRange > 0.f ? PreferredCombatRange : AttackRange;
}

bool USDSEnemyRangedAttackBehavior::HasLineOfSightToTarget_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const
{
	if (!Enemy || !Target)
	{
		return false;
	}

	UWorld* World = Enemy->GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector Start = GetMuzzleLocation(Enemy);
	const FVector End = Target->GetActorLocation() + FVector(0.f, 0.f, 35.f);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSRangedLOS), false, Enemy);
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams);
	return !bHit || Hit.GetActor() == Target;
}

bool USDSEnemyRangedAttackBehavior::CanAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target) const
{
	if (!Super::CanAttack_Implementation(Enemy, Target))
	{
		return false;
	}

	if (UWorld* World = Enemy->GetWorld())
	{
		if (const FTimerHandle* TelegraphHandle = ActiveTelegraphTimers.Find(Enemy))
		{
			if (World->GetTimerManager().IsTimerActive(*TelegraphHandle))
			{
				return false;
			}
		}
		if (const FTimerHandle* BurstHandle = ActiveBurstTimers.Find(Enemy))
		{
			if (World->GetTimerManager().IsTimerActive(*BurstHandle))
			{
				return false;
			}
		}
	}

	return HasLineOfSightToTarget(Enemy, Target);
}

void USDSEnemyRangedAttackBehavior::ExecuteAttack_Implementation(ASDSEnemyCharacter* Enemy, AActor* Target)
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

	FaceTargetYawOnly(Enemy, Target);
	Enemy->PlayMeleeTelegraph();

	TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak(Enemy);
	TWeakObjectPtr<AActor> TargetWeak(Target);

	if (AimTelegraphDuration <= KINDA_SMALL_NUMBER)
	{
		BeginBurstFire(EnemyWeak, TargetWeak);
		return;
	}

	DrawTelegraphLaser(EnemyWeak, TargetWeak);

	FTimerHandle& LaserHandle = ActiveLaserTimers.FindOrAdd(EnemyWeak);
	World->GetTimerManager().ClearTimer(LaserHandle);
	FTimerDelegate LaserDelegate;
	LaserDelegate.BindUObject(this, &USDSEnemyRangedAttackBehavior::DrawTelegraphLaser, EnemyWeak, TargetWeak);
	World->GetTimerManager().SetTimer(LaserHandle, LaserDelegate, 0.05f, true);

	FTimerHandle& TelegraphHandle = ActiveTelegraphTimers.FindOrAdd(EnemyWeak);
	World->GetTimerManager().ClearTimer(TelegraphHandle);
	FTimerDelegate TelegraphDelegate;
	TelegraphDelegate.BindUObject(this, &USDSEnemyRangedAttackBehavior::BeginBurstFire, EnemyWeak, TargetWeak);
	World->GetTimerManager().SetTimer(TelegraphHandle, TelegraphDelegate, AimTelegraphDuration, false);
}

void USDSEnemyRangedAttackBehavior::CancelAttack_Implementation(ASDSEnemyCharacter* Enemy)
{
	if (!Enemy)
	{
		return;
	}

	TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak(Enemy);
	UWorld* World = Enemy->GetWorld();

	if (FTimerHandle* TelegraphHandle = ActiveTelegraphTimers.Find(EnemyWeak))
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(*TelegraphHandle);
		}
		ActiveTelegraphTimers.Remove(EnemyWeak);
	}

	if (FTimerHandle* LaserHandle = ActiveLaserTimers.Find(EnemyWeak))
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(*LaserHandle);
		}
		ActiveLaserTimers.Remove(EnemyWeak);
	}

	if (FTimerHandle* BurstHandle = ActiveBurstTimers.Find(EnemyWeak))
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(*BurstHandle);
		}
		ActiveBurstTimers.Remove(EnemyWeak);
	}

	RemainingBurstShots.Remove(EnemyWeak);
	Enemy->ResetBodyVisuals();
}

void USDSEnemyRangedAttackBehavior::DrawTelegraphLaser(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak)
{
	ASDSEnemyCharacter* Enemy = EnemyWeak.Get();
	AActor* Target = TargetWeak.Get();
	if (!Enemy || !Target || ISDSDamageableInterface::Execute_IsDead(Enemy))
	{
		if (FTimerHandle* LaserHandle = ActiveLaserTimers.Find(EnemyWeak))
		{
			UWorld* World = Enemy ? Enemy->GetWorld() : (Target ? Target->GetWorld() : nullptr);
			if (World)
			{
				World->GetTimerManager().ClearTimer(*LaserHandle);
			}
			ActiveLaserTimers.Remove(EnemyWeak);
		}
		return;
	}

	UWorld* World = Enemy->GetWorld();
	if (!World)
	{
		return;
	}

	FaceTargetYawOnly(Enemy, Target);

	const FVector Start = GetMuzzleLocation(Enemy);
	const FVector TargetPos = Target->GetActorLocation() + FVector(0.f, 0.f, 35.f);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSRangedLaser), false, Enemy);
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, TargetPos, ECC_Visibility, QueryParams);
	const FVector End = bHit ? Hit.ImpactPoint : TargetPos;

	DrawDebugLine(World, Start, End, TelegraphLaserColor, false, 0.06f, 0, 2.5f);
}

void USDSEnemyRangedAttackBehavior::BeginBurstFire(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak)
{
	ASDSEnemyCharacter* Enemy = EnemyWeak.Get();
	if (!Enemy)
	{
		ActiveTelegraphTimers.Remove(EnemyWeak);
		ActiveLaserTimers.Remove(EnemyWeak);
		RemainingBurstShots.Remove(EnemyWeak);
		return;
	}

	UWorld* World = Enemy->GetWorld();
	ActiveTelegraphTimers.Remove(EnemyWeak);

	if (FTimerHandle* LaserHandle = ActiveLaserTimers.Find(EnemyWeak))
	{
		if (World)
		{
			World->GetTimerManager().ClearTimer(*LaserHandle);
		}
		ActiveLaserTimers.Remove(EnemyWeak);
	}

	if (ISDSDamageableInterface::Execute_IsDead(Enemy))
	{
		RemainingBurstShots.Remove(EnemyWeak);
		return;
	}

	Enemy->ResetBodyVisuals();

	const int32 TotalShots = FMath::Max(1, BurstCount);
	RemainingBurstShots.Add(EnemyWeak, TotalShots);
	FireNextBurstShot(EnemyWeak, TargetWeak);
}

void USDSEnemyRangedAttackBehavior::FireNextBurstShot(TWeakObjectPtr<ASDSEnemyCharacter> EnemyWeak, TWeakObjectPtr<AActor> TargetWeak)
{
	ASDSEnemyCharacter* Enemy = EnemyWeak.Get();
	AActor* Target = TargetWeak.Get();
	if (!Enemy || !Target || ISDSDamageableInterface::Execute_IsDead(Enemy))
	{
		ActiveBurstTimers.Remove(EnemyWeak);
		RemainingBurstShots.Remove(EnemyWeak);
		return;
	}

	if (Target->Implements<USDSDamageableInterface>() && ISDSDamageableInterface::Execute_IsDead(Target))
	{
		ActiveBurstTimers.Remove(EnemyWeak);
		RemainingBurstShots.Remove(EnemyWeak);
		return;
	}

	int32* ShotsLeft = RemainingBurstShots.Find(EnemyWeak);
	if (!ShotsLeft || *ShotsLeft <= 0)
	{
		ActiveBurstTimers.Remove(EnemyWeak);
		RemainingBurstShots.Remove(EnemyWeak);
		return;
	}

	FireSingleShot(Enemy, Target);
	--(*ShotsLeft);

	if (*ShotsLeft > 0)
	{
		if (UWorld* World = Enemy->GetWorld())
		{
			FTimerHandle& BurstHandle = ActiveBurstTimers.FindOrAdd(EnemyWeak);
			World->GetTimerManager().ClearTimer(BurstHandle);
			FTimerDelegate BurstDelegate;
			BurstDelegate.BindUObject(this, &USDSEnemyRangedAttackBehavior::FireNextBurstShot, EnemyWeak, TargetWeak);
			World->GetTimerManager().SetTimer(BurstHandle, BurstDelegate, FMath::Max(0.01f, BurstInterval), false);
			return;
		}
	}

	ActiveBurstTimers.Remove(EnemyWeak);
	RemainingBurstShots.Remove(EnemyWeak);
}

void USDSEnemyRangedAttackBehavior::FireSingleShot(ASDSEnemyCharacter* Enemy, AActor* Target)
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

	FaceTargetYawOnly(Enemy, Target);
	Enemy->PlayRangedFireFeedback();

	float DamageAmount = FallbackDamage;
	if (const USDSAttributeSet* Attrs = Enemy->GetAttributeSet())
	{
		if (Attrs->GetBaseRangedDamage() > 0.f)
		{
			DamageAmount = Attrs->GetBaseRangedDamage();
		}
	}

	const FVector MuzzleLoc = GetMuzzleLocation(Enemy);
	const FVector TargetLoc = Target->GetActorLocation() + FVector(0.f, 0.f, 35.f);
	const float SpreadRad = FMath::DegreesToRadians(FMath::Max(0.f, AccuracySpread));

	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(Enemy, FireSound, MuzzleLoc);
	}

	if (FireMode == ESDSRangedFireMode::Trace)
	{
		const FVector BaseDir = (TargetLoc - MuzzleLoc).GetSafeNormal();
		const FVector ShotDir = FMath::VRandCone(BaseDir, SpreadRad);
		const float TraceDistance = FMath::Max(AttackRange * 1.5f, 2000.f);
		const FVector TraceEnd = MuzzleLoc + ShotDir * TraceDistance;

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSRangedTraceAttack), false, Enemy);
		for (TActorIterator<ASDSEnemyCharacter> It(World); It; ++It)
		{
			if (*It && *It != Enemy)
			{
				QueryParams.AddIgnoredActor(*It);
			}
		}

		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(Hit, MuzzleLoc, TraceEnd, ECC_Visibility, QueryParams);
		const FVector ImpactEnd = bHit ? Hit.ImpactPoint : TraceEnd;

		DrawDebugLine(World, MuzzleLoc, ImpactEnd, FColor(255, 190, 40), false, 0.25f, 0, 1.8f);

		if (bHit)
		{
			if (AActor* HitActor = Hit.GetActor())
			{
				if (!HitActor->IsA(ASDSEnemyCharacter::StaticClass()) &&
					HitActor->GetClass()->ImplementsInterface(USDSDamageableInterface::StaticClass()))
				{
					ISDSDamageableInterface::Execute_ReceiveDamage(
						HitActor,
						DamageAmount,
						SDSGameplayTags::Damage_Type_Ranged_Trace,
						Enemy,
						Hit);
				}
			}
		}
	}
	else
	{
		UClass* EffectiveClass = ProjectileClass ? ProjectileClass.Get() : ASDSPhysicsProjectile::StaticClass();
		const FVector SpawnLoc = MuzzleLoc + Enemy->GetActorForwardVector() * 60.f;
		const float Dist = FVector::Dist(SpawnLoc, TargetLoc);
		const FVector BaseDir = (TargetLoc - SpawnLoc + FVector(0.f, 0.f, Dist * 0.12f)).GetSafeNormal();
		const FVector ShotDir = FMath::VRandCone(BaseDir, SpreadRad);
		const FTransform SpawnTransform(ShotDir.Rotation(), SpawnLoc);

		ASDSPhysicsProjectile* Projectile = World->SpawnActorDeferred<ASDSPhysicsProjectile>(
			EffectiveClass,
			SpawnTransform,
			Enemy,
			Enemy,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (Projectile)
		{
			Projectile->LaunchSpeed = ProjectileSpeed;
			Projectile->ExplosionRadius = ProjectileExplosionRadius;
			Projectile->FuseTime = ProjectileFuseTime;
			Projectile->bBounceOnSurfaces = bProjectileBounce;
			Projectile->FinishSpawning(SpawnTransform);

			Projectile->InitializeProjectile(
				Enemy,
				Enemy->GetController(),
				ShotDir,
				DamageAmount,
				SDSGameplayTags::Damage_Type_Ranged_Projectile);
		}
	}
}

void USDSEnemyRangedAttackBehavior::FaceTargetYawOnly(ASDSEnemyCharacter* Enemy, const AActor* Target) const
{
	if (!Enemy || !Target)
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - Enemy->GetActorLocation();
	ToTarget.Z = 0.f;
	if (!ToTarget.IsNearlyZero())
	{
		Enemy->SetActorRotation(ToTarget.Rotation());
	}
}

FVector USDSEnemyRangedAttackBehavior::GetMuzzleLocation(const ASDSEnemyCharacter* Enemy) const
{
	if (!Enemy)
	{
		return FVector::ZeroVector;
	}

	return Enemy->GetActorLocation() + FVector(0.f, 0.f, 45.f);
}
