// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSPhysicsProjectile.h"

#include "Combat/SDSDamageHandlerComponent.h"
#include "Combat/SDSDamageableInterface.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SDSGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASDSPhysicsProjectile::ASDSPhysicsProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Projectile;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(14.f);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	CollisionSphere->SetNotifyRigidBodyCollision(false);
	SetRootComponent(CollisionSphere);

	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
	ProjectileMesh->SetupAttachment(CollisionSphere);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ProjectileMesh->SetRelativeScale3D(FVector(0.28f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMeshAsset.Succeeded())
	{
		ProjectileMesh->SetStaticMesh(SphereMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> ExplosionVFXFinder(TEXT("/Game/Art/VFX/NS_Explosion.NS_Explosion"));
	if (ExplosionVFXFinder.Succeeded())
	{
		ExplosionVFX = ExplosionVFXFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> ExplosionSoundFinder(TEXT("/Game/Audio/Cues/SC_Weapon_Explosion.SC_Weapon_Explosion"));
	if (ExplosionSoundFinder.Succeeded())
	{
		ExplosionSound = ExplosionSoundFinder.Object;
	}

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = LaunchSpeed;
	ProjectileMovement->MaxSpeed = LaunchSpeed;
	ProjectileMovement->ProjectileGravityScale = ProjectileGravityScale;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = bBounceOnSurfaces;
	ProjectileMovement->Bounciness = Bounciness;
	ProjectileMovement->Friction = 0.2f;
	ProjectileMovement->BounceVelocityStopSimulatingThreshold = 40.f;
}

void ASDSPhysicsProjectile::InitializeProjectile(
	AActor* InInstigator,
	AController* InController,
	const FVector& LaunchDirection,
	float InBaseDamage,
	FGameplayTag InDamageTypeTag)
{
	InstigatorActor = InInstigator;
	InstigatorController = InController;
	if (APawn* InstigatorPawn = Cast<APawn>(InInstigator))
	{
		SetInstigator(InstigatorPawn);
	}

	if (InBaseDamage >= 0.f)
	{
		BaseDamage = InBaseDamage;
	}
	if (InDamageTypeTag.IsValid())
	{
		DamageTypeTag = InDamageTypeTag;
	}

	if (CollisionSphere && InInstigator)
	{
		CollisionSphere->IgnoreActorWhenMoving(InInstigator, true);
	}

	if (ProjectileMesh)
	{
		if (UMaterialInstanceDynamic* DynMat = ProjectileMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.0f, 0.35f, 0.05f, 1.0f));
			DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.35f, 0.05f, 1.0f));
		}
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->InitialSpeed = LaunchSpeed;
		ProjectileMovement->MaxSpeed = FMath::Max(LaunchSpeed, 100.f);
		ProjectileMovement->ProjectileGravityScale = ProjectileGravityScale;
		ProjectileMovement->bShouldBounce = bBounceOnSurfaces;
		ProjectileMovement->Bounciness = Bounciness;
		ProjectileMovement->Velocity = LaunchDirection.GetSafeNormal() * LaunchSpeed;
		ProjectileMovement->OnProjectileBounce.AddDynamic(this, &ASDSPhysicsProjectile::HandleProjectileBounce);
	}

	if (UWorld* World = GetWorld())
	{
		if (FuseTime > 0.f)
		{
			World->GetTimerManager().SetTimer(
				FuseTimerHandle,
				this,
				&ASDSPhysicsProjectile::Detonate,
				FuseTime,
				false);
		}
	}
}

void ASDSPhysicsProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ASDSPhysicsProjectile::HandleProjectileBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	if (bHasDetonated)
	{
		return;
	}

	++BounceCount;

	if (UWorld* World = GetWorld())
	{
		DrawDebugSphere(World, ImpactResult.ImpactPoint, 16.f, 8, FColor(255, 220, 40), false, 0.45f);
	}

	if (!bBounceOnSurfaces || BounceCount >= MaxBounces)
	{
		Detonate();
	}
}

void ASDSPhysicsProjectile::Detonate()
{
	if (bHasDetonated)
	{
		return;
	}
	bHasDetonated = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, GetActorLocation());
	}

	World->GetTimerManager().ClearTimer(FuseTimerHandle);

	const FVector Origin = GetActorLocation();
	if (ExplosionVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			ExplosionVFX,
			Origin,
			FRotator::ZeroRotator,
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::AutoRelease);
	}
	DrawDebugSphere(World, Origin, ExplosionRadius, 20, FColor(255, 90, 20), false, 0.6f, 0, 2.5f);

	if (BaseDamage > 0.f && ExplosionRadius > 0.f)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSProjectileExplosion), false);
		QueryParams.AddIgnoredActor(this);
		if (!bDamageInstigator && InstigatorActor)
		{
			QueryParams.AddIgnoredActor(InstigatorActor);
		}

		World->OverlapMultiByObjectType(
			Overlaps,
			Origin,
			FQuat::Identity,
			FCollisionObjectQueryParams::AllObjects,
			FCollisionShape::MakeSphere(ExplosionRadius),
			QueryParams);

		TSet<AActor*> DamagedActors;
		const FGameplayTag EffectiveDamageTag = DamageTypeTag.IsValid()
			? DamageTypeTag
			: SDSGameplayTags::Damage_Type_Ranged_Projectile;

		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* HitActor = Overlap.GetActor();
			if (!HitActor || DamagedActors.Contains(HitActor))
			{
				continue;
			}
			if (!bDamageInstigator && HitActor == InstigatorActor)
			{
				continue;
			}

			DamagedActors.Add(HitActor);

			const float Distance = FVector::Dist(Origin, HitActor->GetActorLocation());
			const float InnerRadius = ExplosionRadius * FMath::Clamp(InnerRadiusFraction, 0.f, 1.f);
			const float ClampedMinFraction = FMath::Clamp(MinDamageFraction, 0.f, 1.f);
			float ScaledDamage = BaseDamage;
			if (Distance > InnerRadius)
			{
				const float Alpha = FMath::Clamp(
					(Distance - InnerRadius) / FMath::Max(ExplosionRadius - InnerRadius, KINDA_SMALL_NUMBER),
					0.f,
					1.f);
				ScaledDamage = FMath::Lerp(BaseDamage, BaseDamage * ClampedMinFraction, Alpha);
			}

			FHitResult ExplosionHit;
			ExplosionHit.ImpactPoint = Origin;
			ExplosionHit.Location = HitActor->GetActorLocation();
			ExplosionHit.ImpactNormal = (HitActor->GetActorLocation() - Origin).GetSafeNormal();

			if (HitActor->Implements<USDSDamageableInterface>())
			{
				ISDSDamageableInterface::Execute_ReceiveDamage(
					HitActor,
					ScaledDamage,
					EffectiveDamageTag,
					InstigatorActor,
					ExplosionHit);
			}
			else if (USDSDamageHandlerComponent* DamageHandler = HitActor->FindComponentByClass<USDSDamageHandlerComponent>())
			{
				DamageHandler->ApplyDamage(ScaledDamage, EffectiveDamageTag, InstigatorActor, ExplosionHit);
			}
		}
	}

	Destroy();
}
