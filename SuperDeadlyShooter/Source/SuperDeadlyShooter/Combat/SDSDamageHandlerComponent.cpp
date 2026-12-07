#include "Combat/SDSDamageHandlerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/SDSHitZoneDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/SDSCollisionChannels.h"
#include "Core/SDSGameplayTags.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "Tools/SDSDamagePopupActor.h"
#include "HAL/IConsoleManager.h"
#include "UObject/ConstructorHelpers.h"

USDSDamageHandlerComponent::USDSDamageHandlerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> BloodVFXFinder(TEXT("/Game/Art/VFX/NS_BloodImpact.NS_BloodImpact"));
	if (BloodVFXFinder.Succeeded())
	{
		BloodImpactVFX = BloodVFXFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> HurtSoundFinder(TEXT("/Game/Audio/Cues/SC_Player_Hurt.SC_Player_Hurt"));
	if (HurtSoundFinder.Succeeded())
	{
		HurtSound = HurtSoundFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DeathSoundFinder(TEXT("/Game/Audio/Cues/SC_Enemy_Death.SC_Enemy_Death"));
	if (DeathSoundFinder.Succeeded())
	{
		DeathSound = DeathSoundFinder.Object;
	}
}

void USDSDamageHandlerComponent::BeginPlay()
{
	Super::BeginPlay();
	FallbackHealth = FallbackMaxHealth;
	bIsDead = false;
}

void USDSDamageHandlerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(HitFlashTimerHandle);
		TimerManager.ClearTimer(RagdollTimerHandle);
		TimerManager.ClearTimer(DestroyTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

bool USDSDamageHandlerComponent::ApplyDamage(
	float DamageAmount,
	FGameplayTag DamageTypeTag,
	AActor* InstigatorActor,
	const FHitResult& HitResult)
{
	AActor* Owner = GetOwner();
	if (!Owner || bIsDead || DamageAmount <= 0.0f)
	{
		return false;
	}

	if (UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent())
	{
		if (ASC->HasMatchingGameplayTag(SDSGameplayTags::State_Invulnerable) ||
			ASC->HasMatchingGameplayTag(SDSGameplayTags::State_Dead))
		{
			return false;
		}
	}

	float FinalDamage = DamageAmount;
	FLinearColor PopupColor = HitFlashColor;
	if (HitZoneConfig && HitResult.bBlockingHit)
	{
		const FSDSHitZoneResolveResult Zone = HitZoneConfig->ResolveBone(HitResult.BoneName);
		FinalDamage = DamageAmount * Zone.DamageMultiplier;
		PopupColor = Zone.PopupColor;

		if (const IConsoleVariable* DebugCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("sds.DebugColliders")))
		{
			if (DebugCVar->GetInt() > 0 && GetWorld())
			{
				const FString DebugText = FString::Printf(
					TEXT("%s [%s x%.2f]"),
					*HitResult.BoneName.ToString(),
					*Zone.ZoneName.ToString(),
					Zone.DamageMultiplier);
				DrawDebugString(GetWorld(), HitResult.ImpactPoint, DebugText, nullptr, PopupColor.ToFColor(true), 1.5f, true, 1.2f);
			}
		}
	}
	if (FinalDamage <= 0.0f)
	{
		return false;
	}

	float NewHealth = 0.0f;
	if (USDSAttributeSet* AttrSet = ResolveAttributeSet())
	{
		const float ClampedMax = FMath::Max(1.0f, AttrSet->GetMaxHealth());
		const float OldHealth = AttrSet->GetHealth();
		NewHealth = FMath::Clamp(OldHealth - FinalDamage, 0.0f, ClampedMax);
		AttrSet->SetHealth(NewHealth);
		AttrSet->OnHealthChanged.Broadcast(OldHealth, NewHealth, ClampedMax);
	}
	else
	{
		FallbackHealth = FMath::Clamp(FallbackHealth - FinalDamage, 0.0f, FallbackMaxHealth);
		NewHealth = FallbackHealth;
	}

	TriggerHitFlash();

	if (BloodImpactVFX)
	{
		const FVector ImpactLoc = HitResult.bBlockingHit
			? FVector(HitResult.ImpactPoint)
			: Owner->GetActorLocation() + FVector(0.0f, 0.0f, 90.0f);
		const FRotator ImpactRot = HitResult.bBlockingHit && !HitResult.ImpactNormal.IsNearlyZero()
			? HitResult.ImpactNormal.Rotation()
			: FRotator::ZeroRotator;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			BloodImpactVFX,
			ImpactLoc,
			ImpactRot,
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::AutoRelease);
	}

	if (bSpawnDamagePopups)
	{
		const FVector PopupLocation = HitResult.bBlockingHit
			? FVector(HitResult.ImpactPoint)
			: Owner->GetActorLocation() + FVector(0.0f, 0.0f, 195.0f);
		SpawnDamagePopup(FinalDamage, PopupLocation, PopupColor);
	}

	OnDamageTaken.Broadcast(Owner, FinalDamage, DamageTypeTag, InstigatorActor);

	if (NewHealth <= 0.0f)
	{
		HandleDeath(InstigatorActor, DamageTypeTag, HitResult);
	}
	else if (HurtSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HurtSound, Owner->GetActorLocation());
	}

	return true;
}

float USDSDamageHandlerComponent::ApplyHealing(float HealAmount)
{
	AActor* Owner = GetOwner();
	if (!Owner || bIsDead || HealAmount <= 0.0f)
	{
		return 0.0f;
	}

	if (USDSAttributeSet* AttrSet = ResolveAttributeSet())
	{
		const float ClampedMax = FMath::Max(1.0f, AttrSet->GetMaxHealth());
		const float OldHealth = AttrSet->GetHealth();
		const float NewHealth = FMath::Clamp(OldHealth + HealAmount, 0.0f, ClampedMax);
		const float ActualHealed = FMath::Max(0.0f, NewHealth - OldHealth);
		if (ActualHealed > 0.0f)
		{
			AttrSet->SetHealth(NewHealth);
			AttrSet->OnHealthChanged.Broadcast(OldHealth, NewHealth, ClampedMax);
		}
		return ActualHealed;
	}

	const float OldHealth = FallbackHealth;
	FallbackHealth = FMath::Clamp(FallbackHealth + HealAmount, 0.0f, FallbackMaxHealth);
	return FMath::Max(0.0f, FallbackHealth - OldHealth);
}

float USDSDamageHandlerComponent::GetCurrentHealth() const
{
	if (const USDSAttributeSet* AttrSet = ResolveAttributeSet())
	{
		return AttrSet->GetHealth();
	}
	return FallbackHealth;
}

float USDSDamageHandlerComponent::GetMaxHealth() const
{
	if (const USDSAttributeSet* AttrSet = ResolveAttributeSet())
	{
		return FMath::Max(1.0f, AttrSet->GetMaxHealth());
	}
	return FMath::Max(1.0f, FallbackMaxHealth);
}

float USDSDamageHandlerComponent::GetHealthNormalized() const
{
	return FMath::Clamp(GetCurrentHealth() / GetMaxHealth(), 0.0f, 1.0f);
}

void USDSDamageHandlerComponent::ResetHealth()
{
	PrepareForPool();
	bIsDead = false;
	if (USDSAttributeSet* AttrSet = ResolveAttributeSet())
	{
		const float OldHealth = AttrSet->GetHealth();
		const float ClampedMax = FMath::Max(1.0f, AttrSet->GetMaxHealth());
		AttrSet->SetHealth(ClampedMax);
		AttrSet->OnHealthChanged.Broadcast(OldHealth, ClampedMax, ClampedMax);
	}
	else
	{
		FallbackHealth = FallbackMaxHealth;
	}

	if (UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent())
	{
		ASC->RemoveLooseGameplayTag(SDSGameplayTags::State_Dead);
	}
}

void USDSDamageHandlerComponent::PrepareForPool()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFlashTimerHandle);
		World->GetTimerManager().ClearTimer(RagdollTimerHandle);
		World->GetTimerManager().ClearTimer(DestroyTimerHandle);
	}

	ClearHitFlash();
	CachedDynamicMaterials.Empty();
	OriginalMaterialColors.Empty();
	CachedMaterialParamNames.Empty();
}

void USDSDamageHandlerComponent::TriggerHitFlash()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (CachedDynamicMaterials.Num() == 0)
	{
		TArray<UMeshComponent*> MeshComponents;
		Owner->GetComponents<UMeshComponent>(MeshComponents);

		for (UMeshComponent* MeshComp : MeshComponents)
		{
			if (!MeshComp)
			{
				continue;
			}

			const int32 NumMats = MeshComp->GetNumMaterials();
			for (int32 i = 0; i < NumMats; ++i)
			{
				UMaterialInstanceDynamic* MID = MeshComp->CreateAndSetMaterialInstanceDynamic(i);
				if (MID)
				{
					const TArray<FName> CandidateParams = {
						HitFlashMaterialParamName,
						FName(TEXT("BaseColor")),
						FName(TEXT("Tint")),
						FName(TEXT("EmissiveColor"))
					};

					FName MatchedParam = HitFlashMaterialParamName;
					FLinearColor OriginalColor = FLinearColor::White;
					for (const FName& Candidate : CandidateParams)
					{
						if (MID->GetVectorParameterValue(Candidate, OriginalColor))
						{
							MatchedParam = Candidate;
							break;
						}
					}

					CachedDynamicMaterials.Add(MID);
					OriginalMaterialColors.Add(OriginalColor);
					CachedMaterialParamNames.Add(MatchedParam);
				}
			}
		}
	}

	for (int32 i = 0; i < CachedDynamicMaterials.Num(); ++i)
	{
		if (UMaterialInstanceDynamic* MID = CachedDynamicMaterials[i])
		{
			const FName ParamName = CachedMaterialParamNames.IsValidIndex(i)
				? CachedMaterialParamNames[i]
				: HitFlashMaterialParamName;
			MID->SetVectorParameterValue(ParamName, HitFlashColor);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFlashTimerHandle);
		World->GetTimerManager().SetTimer(
			HitFlashTimerHandle,
			this,
			&USDSDamageHandlerComponent::ClearHitFlash,
			HitFlashDuration,
			false
		);
	}
}

void USDSDamageHandlerComponent::ClearHitFlash()
{
	for (int32 i = 0; i < CachedDynamicMaterials.Num(); ++i)
	{
		if (UMaterialInstanceDynamic* MID = CachedDynamicMaterials[i])
		{
			const FLinearColor RestoreColor = OriginalMaterialColors.IsValidIndex(i)
				? OriginalMaterialColors[i]
				: FLinearColor::White;
			const FName ParamName = CachedMaterialParamNames.IsValidIndex(i)
				? CachedMaterialParamNames[i]
				: HitFlashMaterialParamName;
			MID->SetVectorParameterValue(ParamName, RestoreColor);
		}
	}
}

static TAutoConsoleVariable<int32> CVarSDSMaxDamagePopups(
	TEXT("sds.MaxDamagePopups"),
	PLATFORM_ANDROID ? 8 : 20,
	TEXT("Maximum concurrent floating damage popup actors."));

static TAutoConsoleVariable<int32> CVarSDSMaxConcurrentRagdolls(
	TEXT("sds.MaxConcurrentRagdolls"),
	PLATFORM_ANDROID ? 3 : 12,
	TEXT("Maximum concurrent active Chaos ragdoll skeletal meshes."));

static TArray<TWeakObjectPtr<ASDSDamagePopupActor>> GActiveDamagePopups;
static TArray<TWeakObjectPtr<USkeletalMeshComponent>> GActiveRagdolls;

void USDSDamageHandlerComponent::SpawnDamagePopup(float DamageAmount, const FVector& WorldLocation, const FLinearColor& PopupColor)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector SpawnLoc = WorldLocation + FVector(0.0f, 0.0f, 20.0f);
	GActiveDamagePopups.RemoveAll([World](const TWeakObjectPtr<ASDSDamagePopupActor>& Ptr)
	{
		ASDSDamagePopupActor* Popup = Ptr.Get();
		return !IsValid(Popup) || Popup->GetWorld() != World;
	});

	const int32 MaxPopups = FMath::Max(1, CVarSDSMaxDamagePopups.GetValueOnGameThread());
	if (GActiveDamagePopups.Num() >= MaxPopups)
	{
		if (ASDSDamagePopupActor* Reused = GActiveDamagePopups[0].Get())
		{
			GActiveDamagePopups.RemoveAt(0);
			Reused->SetActorLocation(SpawnLoc);
			Reused->InitDamagePopup(DamageAmount, PopupColor);
			Reused->SetLifeSpan(0.9f);
			GActiveDamagePopups.Add(Reused);
			return;
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSDamagePopupActor* Popup = World->SpawnActor<ASDSDamagePopupActor>(
		ASDSDamagePopupActor::StaticClass(),
		SpawnLoc,
		FRotator::ZeroRotator,
		SpawnParams))
	{
		Popup->InitDamagePopup(DamageAmount, PopupColor);
		GActiveDamagePopups.Add(Popup);
	}
}

void USDSDamageHandlerComponent::HandleDeath(AActor* Killer, FGameplayTag DamageTypeTag, const FHitResult& HitResult)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, Owner->GetActorLocation());
	}

	if (UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent())
	{
		ASC->AddLooseGameplayTag(SDSGameplayTags::State_Dead);
	}

	OnCharacterDied.Broadcast(Owner, Killer, DamageTypeTag);

	if (UWorld* World = GetWorld())
	{
		if (ASuperDeadlyShooterGameModeBase* GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>())
		{
			GM->NotifyActorDied(Owner, Killer, DamageTypeTag);
		}
	}

	if (DeathBehavior == ESDSDeathBehavior::Ragdoll)
	{
		if (ACharacter* CharacterOwner = Cast<ACharacter>(Owner))
		{
			if (UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent())
			{
				Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			if (UCharacterMovementComponent* MoveComp = CharacterOwner->GetCharacterMovement())
			{
				MoveComp->DisableMovement();
				MoveComp->StopMovementImmediately();
			}
			if (USkeletalMeshComponent* SkelMesh = CharacterOwner->GetMesh())
			{
				if (UAnimInstance* AnimInst = SkelMesh->GetAnimInstance())
				{
					AnimInst->StopAllMontages(0.05f);
				}
				const bool bHasScaledRootBone = (SkelMesh->GetNumBones() > 0)
					&& (SkelMesh->GetBoneTransform(0).GetScale3D().GetAbsMax() > 2.0f);
				if (bHasScaledRootBone)
				{
					Owner->SetActorEnableCollision(false);
					SkelMesh->SetSimulatePhysics(false);
					SkelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					SkelMesh->bPauseAnims = true;
					SkelMesh->AddLocalRotation(FRotator(-90.f, 0.f, 0.f));
				}
				else
				{
					UWorld* World = GetWorld();
					GActiveRagdolls.RemoveAll([World](const TWeakObjectPtr<USkeletalMeshComponent>& Ptr)
					{
						USkeletalMeshComponent* Comp = Ptr.Get();
						return !IsValid(Comp) || Comp->GetWorld() != World || !Comp->IsSimulatingPhysics();
					});

					const int32 MaxRagdolls = FMath::Max(1, CVarSDSMaxConcurrentRagdolls.GetValueOnGameThread());
					while (GActiveRagdolls.Num() >= MaxRagdolls)
					{
						if (USkeletalMeshComponent* Oldest = GActiveRagdolls[0].Get())
						{
							Oldest->PutAllRigidBodiesToSleep();
							Oldest->SetSimulatePhysics(false);
							Oldest->SetCollisionEnabled(ECollisionEnabled::NoCollision);
							Oldest->bPauseAnims = true;
						}
						GActiveRagdolls.RemoveAt(0);
					}

					SkelMesh->SetCollisionProfileName(TEXT("Ragdoll"));
					SkelMesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
					SkelMesh->SetCollisionResponseToChannel(ECC_WeaponTrace, ECR_Ignore);
					SkelMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
					SkelMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
					SkelMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
					SkelMesh->SetSimulatePhysics(true);
					GActiveRagdolls.Add(SkelMesh);

					if (HitResult.bBlockingHit && RagdollDeathImpulse > 0.0f)
					{
						FVector ImpulseDir = FVector(HitResult.TraceEnd - HitResult.TraceStart).GetSafeNormal();
						if (ImpulseDir.IsNearlyZero())
						{
							ImpulseDir = -FVector(HitResult.ImpactNormal).GetSafeNormal();
						}
						if (!ImpulseDir.IsNearlyZero())
						{
							const float VelChange = FMath::Clamp(RagdollDeathImpulse, 0.0f, 250.0f);
							SkelMesh->AddImpulse(ImpulseDir * VelChange, HitResult.BoneName, true);
						}
					}
				}
			}
		}
	}
	else if (DeathBehavior == ESDSDeathBehavior::DestroyAfterSeconds)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				DestroyTimerHandle,
				[WeakOwner = TWeakObjectPtr<AActor>(Owner)]()
				{
					if (WeakOwner.IsValid())
					{
						WeakOwner->Destroy();
					}
				},
				FMath::Max(0.01f, DestroyDelaySeconds),
				false
			);
		}
	}
}

UAbilitySystemComponent* USDSDamageHandlerComponent::ResolveAbilitySystemComponent() const
{
	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner()))
	{
		return ASI->GetAbilitySystemComponent();
	}
	return nullptr;
}

USDSAttributeSet* USDSDamageHandlerComponent::ResolveAttributeSet() const
{
	if (const UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent())
	{
		return const_cast<USDSAttributeSet*>(ASC->GetSet<USDSAttributeSet>());
	}
	return nullptr;
}
