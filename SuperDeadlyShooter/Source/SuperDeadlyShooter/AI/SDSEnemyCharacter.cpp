#include "AI/SDSEnemyCharacter.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "AI/SDSEnemyAIController.h"
#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyAttackBehavior.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/SDSDamageHandlerComponent.h"
#include "Combat/SDSHitZoneDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSCollisionChannels.h"
#include "Core/SDSGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "Encounters/SDSEnemyPoolSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Pickups/SDSLootDropComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<int32> CVarSDSDebugColliders(
	TEXT("sds.DebugColliders"),
	0,
	TEXT("Draw enemy PhysicsAsset bone colliders and hit-zone debug info (0=off, 1=on)."),
	ECVF_Cheat);

ASDSEnemyCharacter::ASDSEnemyCharacter()
{
	AIControllerClass = ASDSEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}

	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		SkelMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		SkelMesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		SkelMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		SkelMesh->SetCollisionResponseToChannel(ECC_WeaponTrace, ECR_Block);
	}

	EnemyAIComponent = CreateDefaultSubobject<USDSEnemyAIComponent>(TEXT("EnemyAIComponent"));
	LootDropComponent = CreateDefaultSubobject<USDSLootDropComponent>(TEXT("LootDropComponent"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.5f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BodyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	BodyMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	BodyMesh->SetCollisionResponseToChannel(ECC_WeaponTrace, ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderMesh.Object);
	}

	OverheadLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("OverheadLabel"));
	OverheadLabel->SetupAttachment(GetCapsuleComponent());
	OverheadLabel->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	OverheadLabel->SetHorizontalAlignment(EHTA_Center);
	OverheadLabel->SetVerticalAlignment(EVRTA_TextCenter);
	OverheadLabel->SetWorldSize(24.f);
	OverheadLabel->SetTextRenderColor(FColor::White);
	OverheadLabel->SetText(FText::FromString(TEXT("ENEMY")));

	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		static ConstructorHelpers::FObjectFinder<USoundBase> EnemyHurtFinder(TEXT("/Game/Audio/Cues/SC_Enemy_Hurt.SC_Enemy_Hurt"));
		if (EnemyHurtFinder.Succeeded())
		{
			DamageHandler->HurtSound = EnemyHurtFinder.Object;
		}

		static ConstructorHelpers::FObjectFinder<USoundBase> EnemyDeathFinder(TEXT("/Game/Audio/Cues/SC_Enemy_Death.SC_Enemy_Death"));
		if (EnemyDeathFinder.Succeeded())
		{
			DamageHandler->DeathSound = EnemyDeathFinder.Object;
		}

		static ConstructorHelpers::FObjectFinder<USDSHitZoneDataAsset> DefaultHitZonesFinder(TEXT("/Game/Data/Combat/DA_DefaultEnemyHitZones.DA_DefaultEnemyHitZones"));
		if (DefaultHitZonesFinder.Succeeded())
		{
			DamageHandler->HitZoneConfig = DefaultHitZonesFinder.Object;
		}
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> SharedAnimBP(TEXT("/Game/Art/Characters/Animations/ABP_SDS_Character"));
	if (SharedAnimBP.Succeeded())
	{
		SharedAnimBPClass = SharedAnimBP.Class;
	}

	static ConstructorHelpers::FObjectFinder<UAnimMontage> MeleeFinder(TEXT("/Game/Art/Characters/Animations/AM_Melee.AM_Melee"));
	if (MeleeFinder.Succeeded()) { MeleeMontage = MeleeFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> RangedFireFinder(TEXT("/Game/Art/Characters/Animations/AM_Fire_Rifle.AM_Fire_Rifle"));
	if (RangedFireFinder.Succeeded()) { RangedFireMontage = RangedFireFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> HitReactFinder(TEXT("/Game/Art/Characters/Animations/AM_HitReact.AM_HitReact"));
	if (HitReactFinder.Succeeded()) { HitReactMontage = HitReactFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> DeathFinder(TEXT("/Game/Art/Characters/Animations/AM_Death.AM_Death"));
	if (DeathFinder.Succeeded()) { DeathMontage = DeathFinder.Object; }
}

void ASDSEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (SharedAnimBPClass && GetMesh() && GetMesh()->GetSkeletalMeshAsset() && GetMesh()->GetAnimInstance() == nullptr)
	{
		GetMesh()->SetAnimInstanceClass(SharedAnimBPClass);
	}

	if (USDSAttributeSet* AttrSet = GetAttributeSet())
	{
		AttrSet->OnHealthChanged.AddDynamic(this, &ASDSEnemyCharacter::HandleEnemyHealthChanged);
	}
	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->OnDamageTaken.AddDynamic(this, &ASDSEnemyCharacter::HandleEnemyDamageTaken);
		DamageHandler->OnCharacterDied.AddDynamic(this, &ASDSEnemyCharacter::HandleEnemyDied);
	}
}

void ASDSEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USDSAttributeSet* AttrSet = GetAttributeSet())
	{
		AttrSet->OnHealthChanged.RemoveDynamic(this, &ASDSEnemyCharacter::HandleEnemyHealthChanged);
	}
	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->OnDamageTaken.RemoveDynamic(this, &ASDSEnemyCharacter::HandleEnemyDamageTaken);
		DamageHandler->OnCharacterDied.RemoveDynamic(this, &ASDSEnemyCharacter::HandleEnemyDied);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
		World->GetTimerManager().ClearTimer(CorpseRemovalTimerHandle);
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(GetActiveArchetype()))
	{
		if (EnemyArch->AttackBehavior)
		{
			EnemyArch->AttackBehavior->CancelAttack(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ASDSEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CVarSDSDebugColliders.GetValueOnGameThread() <= 0 || bInPool)
	{
		return;
	}

	UWorld* World = GetWorld();
	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (!World || !SkelMesh)
	{
		return;
	}

	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		DrawDebugCapsule(
			World,
			Capsule->GetComponentLocation(),
			Capsule->GetScaledCapsuleHalfHeight(),
			Capsule->GetScaledCapsuleRadius(),
			Capsule->GetComponentQuat(),
			FColor(120, 120, 120),
			false,
			-1.0f,
			0,
			0.75f);
	}

	const UPhysicsAsset* PhysAsset = SkelMesh->GetPhysicsAsset();
	if (!PhysAsset)
	{
		return;
	}

	const USDSHitZoneDataAsset* HitZones = GetDamageHandlerComponent() ? GetDamageHandlerComponent()->HitZoneConfig.Get() : nullptr;

	DrawDebugString(
		World,
		GetActorLocation() + FVector(0.f, 0.f, 125.f),
		FString::Printf(TEXT("B=%d Col=%d WT=%d"),
			SkelMesh->Bodies.Num(),
			(int32)SkelMesh->GetCollisionEnabled(),
			(int32)SkelMesh->GetCollisionResponseToChannel(ECC_WeaponTrace)),
		nullptr,
		FColor::White,
		0.0f,
		true,
		1.0f);

	for (const FBodyInstance* BI : SkelMesh->Bodies)
	{
		if (BI)
		{
			const FVector BodyLoc = BI->GetUnrealWorldTransform().GetLocation();
			DrawDebugSphere(World, BodyLoc, 5.0f, 6, FColor::Magenta, false, -1.0f, 0, 1.0f);
		}
	}

	for (const USkeletalBodySetup* BodySetup : PhysAsset->SkeletalBodySetups)
	{
		if (!BodySetup)
		{
			continue;
		}
		const int32 BoneIdx = SkelMesh->GetBoneIndex(BodySetup->BoneName);
		if (BoneIdx == INDEX_NONE)
		{
			continue;
		}

		const FTransform BoneTM = SkelMesh->GetBoneTransform(BoneIdx);
		const FTransform PhysBoneTM(BoneTM.GetRotation(), BoneTM.GetLocation(), SkelMesh->GetComponentScale());
		FColor Color = FColor::White;
		if (HitZones)
		{
			const FSDSHitZoneResolveResult Zone = HitZones->ResolveBone(BodySetup->BoneName);
			if (Zone.bIsCriticalZone)
			{
				Color = FColor::Yellow;
			}
			else if (Zone.DamageMultiplier < 1.0f)
			{
				Color = FColor::Cyan;
			}
			else if (Zone.ZoneName != NAME_None)
			{
				Color = FColor::Green;
			}
		}

		for (const FKSphereElem& Sphere : BodySetup->AggGeom.SphereElems)
		{
			const FVector Center = PhysBoneTM.TransformPosition(Sphere.Center);
			const float Radius = Sphere.Radius * PhysBoneTM.GetMaximumAxisScale();
			DrawDebugSphere(World, Center, Radius, 10, Color, false, -1.0f, 0, 1.0f);
		}
		for (const FKBoxElem& Box : BodySetup->AggGeom.BoxElems)
		{
			const FTransform ElemTM = FTransform(Box.Rotation, Box.Center) * PhysBoneTM;
			const FVector HalfExtent(Box.X * 0.5f, Box.Y * 0.5f, Box.Z * 0.5f);
			DrawDebugBox(World, ElemTM.GetLocation(), HalfExtent * ElemTM.GetScale3D(), ElemTM.GetRotation(), Color, false, -1.0f, 0, 1.0f);
		}
		for (const FKSphylElem& Sphyl : BodySetup->AggGeom.SphylElems)
		{
			const FTransform ElemTM = FTransform(Sphyl.Rotation, Sphyl.Center) * PhysBoneTM;
			const float Scale = ElemTM.GetMaximumAxisScale();
			const float Radius = Sphyl.Radius * Scale;
			const float HalfHeight = (Sphyl.Length * 0.5f + Sphyl.Radius) * Scale;
			DrawDebugCapsule(World, ElemTM.GetLocation(), HalfHeight, Radius, ElemTM.GetRotation(), Color, false, -1.0f, 0, 1.0f);
		}
	}
}

void ASDSEnemyCharacter::ApplyArchetype(USDSCharacterArchetypeDataAsset* NewArchetype)
{
	Super::ApplyArchetype(NewArchetype);

	if (!NewArchetype)
	{
		return;
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(NewArchetype))
	{
		if (LootDropComponent)
		{
			LootDropComponent->LootTable = EnemyArch->LootTable;
		}
	}

	BaseBodyScale = FVector(0.7f, 0.7f, 1.5f) * NewArchetype->VisualScale;
	BaseBodyColor = NewArchetype->DebugColor;
	CachedArchetypeName = NewArchetype->ArchetypeName;

	if (NewArchetype->CharacterMesh && GetMesh())
	{
		GetMesh()->EmptyOverrideMaterials();
		GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GetMesh()->SetCollisionResponseToChannel(ECC_WeaponTrace, ECR_Block);
		GetMesh()->SetSkeletalMeshAsset(NewArchetype->CharacterMesh);
		if (SharedAnimBPClass)
		{
			GetMesh()->SetAnimInstanceClass(SharedAnimBPClass);
		}
		const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 88.f;
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight));
		GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
		GetMesh()->SetRelativeScale3D(NewArchetype->VisualScale);
		GetMesh()->RefreshBoneTransforms();
		GetMesh()->RecreatePhysicsState();
		GetMesh()->UpdateKinematicBonesToAnim(GetMesh()->GetComponentSpaceTransforms(), ETeleportType::TeleportPhysics, true);
		GetMesh()->SetVisibility(true);
		GetMesh()->SetComponentTickEnabled(true);
		if (BodyMesh)
		{
			BodyMesh->SetVisibility(false);
			BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	else if (BodyMesh)
	{
		if (GetMesh())
		{
			GetMesh()->SetVisibility(false);
		}
		BodyMesh->SetVisibility(true);
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
		BodyMesh->SetRelativeScale3D(BaseBodyScale);
		if (UMaterialInstanceDynamic* DynMat = BodyMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), BaseBodyColor);
		}
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nHP %.0f / %.0f"),
			*CachedArchetypeName.ToString(),
			NewArchetype->MaxHealth,
			NewArchetype->MaxHealth)));
	}
}

void ASDSEnemyCharacter::PlayMeleeTelegraph()
{
	if (!BodyMesh)
	{
		return;
	}

	BodyMesh->SetRelativeScale3D(BaseBodyScale * FVector(1.15f, 1.15f, 1.1f));
	if (UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0)))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.65f, 0.0f));
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.0f, 0.65f, 0.0f));
	}
}

void ASDSEnemyCharacter::PlayMeleeStrikeFeedback()
{
	if (MeleeMontage && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		PlayAnimMontage(MeleeMontage);
	}

	if (!BodyMesh)
	{
		return;
	}

	BodyMesh->SetRelativeScale3D(BaseBodyScale * FVector(1.3f, 1.3f, 0.9f));
	if (UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0)))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor::White);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
		World->GetTimerManager().SetTimer(StrikeFeedbackTimerHandle, this, &ASDSEnemyCharacter::ResetBodyVisuals, 0.15f, false);
	}
}

void ASDSEnemyCharacter::PlayRangedFireFeedback()
{
	if (RangedFireMontage && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		PlayAnimMontage(RangedFireMontage);
	}
}

void ASDSEnemyCharacter::ResetBodyVisuals()
{
	if (!BodyMesh)
	{
		return;
	}

	BodyMesh->SetRelativeScale3D(BaseBodyScale);
	if (UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0)))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), BaseBodyColor);
	}
}

void ASDSEnemyCharacter::HandleEnemyHealthChanged(float OldHealth, float NewHealth, float MaxHealth)
{
	if (OverheadLabel && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		OverheadLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nHP %.0f / %.0f"),
			*CachedArchetypeName.ToString(),
			FMath::Max(0.f, NewHealth),
			MaxHealth)));
	}
}

void ASDSEnemyCharacter::HandleEnemyDamageTaken(AActor* Victim, float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor)
{
	if (HitReactMontage && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		PlayAnimMontage(HitReactMontage);
	}
}

void ASDSEnemyCharacter::HandleEnemyDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(GetActiveArchetype()))
	{
		if (EnemyArch->AttackBehavior)
		{
			EnemyArch->AttackBehavior->CancelAttack(this);
		}
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetText(FText::FromString(TEXT("DEAD")));
		OverheadLabel->SetTextRenderColor(FColor::Red);
	}

	if (BodyMesh)
	{
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BodyMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.12f));
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -80.f));
	}

	if (bAutoRemoveCorpse)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(CorpseRemovalTimerHandle);
			const float Delay = FMath::Max(0.1f, CorpseLifetimeSeconds);
			World->GetTimerManager().SetTimer(
				CorpseRemovalTimerHandle,
				this,
				&ASDSEnemyCharacter::HandleCorpseLifetimeExpired,
				Delay,
				false);
		}
	}
}

void ASDSEnemyCharacter::HandleCorpseLifetimeExpired()
{
	if (OwningPool.IsValid())
	{
		OwningPool->ReleaseEnemy(this);
	}
	else
	{
		Destroy();
	}
}

void ASDSEnemyCharacter::SetOwningPool(USDSEnemyPoolSubsystem* InPool)
{
	OwningPool = InPool;
}

void ASDSEnemyCharacter::ActivateFromPool(const FTransform& SpawnTransform)
{
	bInPool = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
		World->GetTimerManager().ClearTimer(CorpseRemovalTimerHandle);
	}

	SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	}

	const bool bHasSkeletalMesh = GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr;
	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		if (UAnimInstance* AnimInst = SkelMesh->GetAnimInstance())
		{
			AnimInst->StopAllMontages(0.0f);
		}
		SkelMesh->SetSimulatePhysics(false);
		SkelMesh->SetAllBodiesSimulatePhysics(false);
		SkelMesh->PutAllRigidBodiesToSleep();
		SkelMesh->bPauseAnims = false;
		SkelMesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		SkelMesh->SetCollisionEnabled(bHasSkeletalMesh ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		SkelMesh->SetCollisionResponseToChannel(ECC_WeaponTrace, bHasSkeletalMesh ? ECR_Block : ECR_Ignore);
		if (UCapsuleComponent* Capsule = GetCapsuleComponent())
		{
			SkelMesh->AttachToComponent(Capsule, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
			SkelMesh->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight));
			SkelMesh->SetRelativeRotation(FRotator::ZeroRotator);
		}
		SkelMesh->RefreshBoneTransforms();
		if (bHasSkeletalMesh)
		{
			SkelMesh->RecreatePhysicsState();
			SkelMesh->UpdateKinematicBonesToAnim(SkelMesh->GetComponentSpaceTransforms(), ETeleportType::TeleportPhysics, true);
		}
		SkelMesh->SetVisibility(bHasSkeletalMesh);
		SkelMesh->SetComponentTickEnabled(true);
	}

	if (BodyMesh)
	{
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
		BodyMesh->SetRelativeScale3D(BaseBodyScale);
		BodyMesh->SetCollisionEnabled(bHasSkeletalMesh ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
		BodyMesh->SetVisibility(!bHasSkeletalMesh);
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetTextRenderColor(FColor::White);
		OverheadLabel->SetVisibility(true);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->SetMovementMode(MOVE_Walking);
		MoveComp->SetComponentTickEnabled(true);
	}

	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->ResetHealth();
		if (OverheadLabel)
		{
			OverheadLabel->SetText(FText::FromString(FString::Printf(
				TEXT("%s\nHP %.0f / %.0f"),
				*CachedArchetypeName.ToString(),
				DamageHandler->GetCurrentHealth(),
				DamageHandler->GetMaxHealth())));
		}
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (!ASC->HasMatchingGameplayTag(SDSGameplayTags::State_Alive))
		{
			ASC->AddLooseGameplayTag(SDSGameplayTags::State_Alive);
		}
	}

	if (EnemyAIComponent)
	{
		EnemyAIComponent->ResetAI();
		EnemyAIComponent->SetComponentTickEnabled(true);
	}

	if (GetController() == nullptr)
	{
		SpawnDefaultController();
	}
	if (AController* Ctrl = GetController())
	{
		Ctrl->SetActorTickEnabled(true);
	}
}

void ASDSEnemyCharacter::DeactivateForPool()
{
	bInPool = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
		World->GetTimerManager().ClearTimer(CorpseRemovalTimerHandle);
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(GetActiveArchetype()))
	{
		if (EnemyArch->AttackBehavior)
		{
			EnemyArch->AttackBehavior->CancelAttack(this);
		}
	}

	if (EnemyAIComponent)
	{
		EnemyAIComponent->ResetAI();
		EnemyAIComponent->SetComponentTickEnabled(false);
	}

	if (AController* Ctrl = GetController())
	{
		if (AAIController* AICtrl = Cast<AAIController>(Ctrl))
		{
			AICtrl->StopMovement();
		}
		Ctrl->SetActorTickEnabled(false);
	}

	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->PrepareForPool();
	}

	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		if (UAnimInstance* AnimInst = SkelMesh->GetAnimInstance())
		{
			AnimInst->StopAllMontages(0.0f);
		}
		SkelMesh->SetSimulatePhysics(false);
		SkelMesh->SetAllBodiesSimulatePhysics(false);
		SkelMesh->PutAllRigidBodiesToSleep();
		SkelMesh->bPauseAnims = false;
		SkelMesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		SkelMesh->EmptyOverrideMaterials();
		SkelMesh->SetVisibility(false);
		SkelMesh->SetComponentTickEnabled(false);
	}

	if (BodyMesh)
	{
		BodyMesh->EmptyOverrideMaterials();
		BodyMesh->SetVisibility(false);
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetVisibility(false);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
		MoveComp->SetComponentTickEnabled(false);
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
}
