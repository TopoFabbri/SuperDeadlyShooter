// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSHitscanFireBehavior.h"

#include "Combat/SDSDamageHandlerComponent.h"
#include "Combat/SDSDamageableInterface.h"
#include "Core/SDSGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Weapons/SDSWeaponDataAsset.h"

bool USDSHitscanFireBehavior::ExecuteFire(const FSDSWeaponFireContext& Context, FSDSWeaponFireResult& OutResult)
{
	OutResult = FSDSWeaponFireResult();

	UWorld* World = Context.World ? Context.World.Get() : (Context.InstigatorActor ? Context.InstigatorActor->GetWorld() : nullptr);
	if (!World)
	{
		return false;
	}

	const FVector BaseAimDir = Context.AimDirection.IsNearlyZero() ? FVector::ForwardVector : Context.AimDirection.GetSafeNormal();
	const FVector TraceStart = Context.AimOrigin;
	const FVector TracerOrigin = Context.MuzzleLocation.IsNearlyZero() ? Context.AimOrigin : Context.MuzzleLocation;
	const int32 NumPellets = FMath::Max(1, PelletCount);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSHitscanFire), false);
	if (Context.InstigatorActor)
	{
		QueryParams.AddIgnoredActor(Context.InstigatorActor);
	}

	const float Damage = Context.WeaponData ? Context.WeaponData->Damage : 0.f;
	const FGameplayTag DamageTypeTag = Context.WeaponData
		? Context.WeaponData->DamageTypeTag
		: SDSGameplayTags::Damage_Type_Ranged_Trace;

	for (int32 PelletIdx = 0; PelletIdx < NumPellets; ++PelletIdx)
	{
		const bool bRolledHit = FMath::FRand() <= FMath::Clamp(BaseHitProbability, 0.f, 1.f);
		const float ConeHalfAngleDeg = bRolledHit ? FMath::Max(0.f, SpreadAngleDegrees) : FMath::Max(0.f, MissDeflectionDegrees);
		const float ConeHalfAngleRad = FMath::DegreesToRadians(ConeHalfAngleDeg);
		const FVector ShotDir = (ConeHalfAngleRad > 0.f) ? FMath::VRandCone(BaseAimDir, ConeHalfAngleRad) : BaseAimDir;
		const FVector MaxTraceEnd = TraceStart + (ShotDir * FMath::Max(0.f, MaxRange));

		FHitResult HitResult;
		const bool bHit = World->LineTraceSingleByChannel(
			HitResult,
			TraceStart,
			MaxTraceEnd,
			TraceChannel.GetValue(),
			QueryParams);

		const FVector TraceEnd = bHit ? HitResult.ImpactPoint : MaxTraceEnd;

		if (PelletIdx == 0)
		{
			OutResult.bRolledHit = bRolledHit;
			OutResult.TraceStart = TraceStart;
			OutResult.TraceEnd = TraceEnd;
			OutResult.HitResult = HitResult;
		}
		if (bHit)
		{
			OutResult.bHit = true;
			if (AActor* HitActor = HitResult.GetActor())
			{
				if (Damage > 0.f)
				{
					if (HitActor->Implements<USDSDamageableInterface>())
					{
						ISDSDamageableInterface::Execute_ReceiveDamage(
							HitActor,
							Damage,
							DamageTypeTag,
							Context.InstigatorActor,
							HitResult);
						OutResult.DamageDealt += Damage;
					}
					else if (USDSDamageHandlerComponent* DamageHandler = HitActor->FindComponentByClass<USDSDamageHandlerComponent>())
					{
						if (DamageHandler->ApplyDamage(Damage, DamageTypeTag, Context.InstigatorActor, HitResult))
						{
							OutResult.DamageDealt += Damage;
						}
					}
				}
			}
		}

		DrawDebugLine(
			World,
			TracerOrigin,
			TraceEnd,
			TracerColor,
			false,
			TracerDuration,
			0,
			TracerThickness);

		if (bHit)
		{
			DrawDebugSphere(
				World,
				HitResult.ImpactPoint,
				ImpactSparkRadius,
				12,
				ImpactSparkColor,
				false,
				ImpactSparkDuration);
		}
	}

	return true;
}
