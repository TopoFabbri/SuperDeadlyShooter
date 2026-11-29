// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/SDSPlayerMeleeComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Combat/SDSDamageableInterface.h"
#include "Core/SDSGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

USDSPlayerMeleeComponent::USDSPlayerMeleeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<USoundBase> SwingFinder(TEXT("/Game/Audio/Cues/SC_Melee_Swing.SC_Melee_Swing"));
	if (SwingFinder.Succeeded())
	{
		SwingSound = SwingFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> HitFinder(TEXT("/Game/Audio/Cues/SC_Melee_Hit.SC_Melee_Hit"));
	if (HitFinder.Succeeded())
	{
		HitSound = HitFinder.Object;
	}
}

bool USDSPlayerMeleeComponent::TryPerformMelee()
{
	AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (!OwnerActor || !World || IsOwnerDead())
	{
		return false;
	}

	const double CurrentTime = World->GetTimeSeconds();
	if ((CurrentTime - LastMeleeTimeSeconds) < static_cast<double>(MeleeCooldown))
	{
		return false;
	}
	LastMeleeTimeSeconds = CurrentTime;

	if (SwingSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SwingSound, OwnerActor->GetActorLocation());
	}

	FVector PlayerOrigin = OwnerActor->GetActorLocation() + FVector(0.f, 0.f, 64.f);
	FRotator ViewRotation = OwnerActor->GetActorRotation();
	OwnerActor->GetActorEyesViewPoint(PlayerOrigin, ViewRotation);

	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		if (const AController* Controller = OwnerPawn->GetController())
		{
			FVector UnusedCameraLocation;
			Controller->GetPlayerViewPoint(UnusedCameraLocation, ViewRotation);
		}
	}

	const FVector ForwardDir = ViewRotation.Vector();
	const FVector TraceStart = PlayerOrigin + ForwardDir * 25.f;
	const FVector TraceEnd = PlayerOrigin + ForwardDir * MeleeRange;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSPlayerMeleeSweep), false, OwnerActor);
	QueryParams.AddIgnoredActor(OwnerActor);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);

	TArray<FHitResult> HitResults;
	World->SweepMultiByObjectType(
		HitResults,
		TraceStart,
		TraceEnd,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(MeleeSweepRadius),
		QueryParams);

	const float MeleeDamage = ResolveMeleeDamage();
	TSet<AActor*> DamagedActors;
	bool bHitAny = false;

	for (const FHitResult& Hit : HitResults)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || DamagedActors.Contains(HitActor))
		{
			continue;
		}
		if (!HitActor->GetClass()->ImplementsInterface(USDSDamageableInterface::StaticClass()))
		{
			continue;
		}

		DamagedActors.Add(HitActor);
		ISDSDamageableInterface::Execute_ReceiveDamage(
			HitActor,
			MeleeDamage,
			SDSGameplayTags::Damage_Type_Melee,
			OwnerActor,
			Hit);
		bHitAny = true;

#if ENABLE_DRAW_DEBUG
		if (bDrawDebugSweep)
		{
			DrawDebugSphere(World, Hit.ImpactPoint, 14.f, 8, FColor::Orange, false, 0.45f, 0, 2.f);
		}
#endif
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugSweep)
	{
		const FColor LineColor = bHitAny ? FColor::Orange : FColor::Cyan;
		DrawDebugLine(World, TraceStart, TraceEnd, LineColor, false, 0.25f, 0, 2.5f);
	}
#endif

	OnMeleeExecuted.Broadcast(bHitAny, bHitAny ? MeleeDamage : 0.f);
	if (bHitAny && HitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, TraceEnd);
	}
	return true;
}

float USDSPlayerMeleeComponent::ResolveMeleeDamage() const
{
	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner()))
	{
		if (const UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent())
		{
			if (const USDSAttributeSet* AttrSet = ASC->GetSet<USDSAttributeSet>())
			{
				const float AttrDamage = AttrSet->GetBaseMeleeDamage();
				if (AttrDamage > 0.f)
				{
					return AttrDamage;
				}
			}
		}
	}
	return FallbackMeleeDamage;
}

bool USDSPlayerMeleeComponent::IsOwnerDead() const
{
	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner()))
	{
		if (const UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent())
		{
			return ASC->HasMatchingGameplayTag(SDSGameplayTags::State_Dead);
		}
	}
	return false;
}
