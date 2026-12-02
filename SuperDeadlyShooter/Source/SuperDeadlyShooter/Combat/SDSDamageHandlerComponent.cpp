#include "Combat/SDSDamageHandlerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/SDSGameplayTags.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "Tools/SDSDamagePopupActor.h"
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

	float NewHealth = 0.0f;
	if (USDSAttributeSet* AttrSet = ResolveAttributeSet())
	{
		const float ClampedMax = FMath::Max(1.0f, AttrSet->GetMaxHealth());
		const float OldHealth = AttrSet->GetHealth();
		NewHealth = FMath::Clamp(OldHealth - DamageAmount, 0.0f, ClampedMax);
		AttrSet->SetHealth(NewHealth);
		AttrSet->OnHealthChanged.Broadcast(OldHealth, NewHealth, ClampedMax);
	}
	else
	{
		FallbackHealth = FMath::Clamp(FallbackHealth - DamageAmount, 0.0f, FallbackMaxHealth);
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
		SpawnDamagePopup(DamageAmount, PopupLocation);
	}

	OnDamageTaken.Broadcast(Owner, DamageAmount, DamageTypeTag, InstigatorActor);

	if (NewHealth <= 0.0f)
	{
		HandleDeath(InstigatorActor, DamageTypeTag);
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

void USDSDamageHandlerComponent::SpawnDamagePopup(float DamageAmount, const FVector& WorldLocation)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSDamagePopupActor* Popup = World->SpawnActor<ASDSDamagePopupActor>(
		ASDSDamagePopupActor::StaticClass(),
		WorldLocation + FVector(0.0f, 0.0f, 20.0f),
		FRotator::ZeroRotator,
		SpawnParams))
	{
		Popup->InitDamagePopup(DamageAmount, HitFlashColor);
	}
}

void USDSDamageHandlerComponent::HandleDeath(AActor* Killer, FGameplayTag DamageTypeTag)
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
				UAnimInstance* AnimInst = SkelMesh->GetAnimInstance();
				UAnimMontage* ActiveMontage = AnimInst ? AnimInst->GetCurrentActiveMontage() : nullptr;
				if (ActiveMontage && GetWorld())
				{
					const float RagdollDelay = FMath::Max(0.1f, ActiveMontage->GetPlayLength() * 0.85f);
					GetWorld()->GetTimerManager().ClearTimer(RagdollTimerHandle);
					GetWorld()->GetTimerManager().SetTimer(
						RagdollTimerHandle,
						[WeakMesh = TWeakObjectPtr<USkeletalMeshComponent>(SkelMesh)]()
						{
							if (WeakMesh.IsValid())
							{
								WeakMesh->SetCollisionProfileName(TEXT("Ragdoll"));
								WeakMesh->SetSimulatePhysics(true);
							}
						},
						RagdollDelay,
						false
					);
				}
				else
				{
					SkelMesh->SetCollisionProfileName(TEXT("Ragdoll"));
					SkelMesh->SetSimulatePhysics(true);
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
