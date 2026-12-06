// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSWeaponEquipmentComponent.h"

#include "Camera/SDSCameraComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Core/SDSCollisionChannels.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "SuperDeadlyShooter.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/SDSWeaponDataAsset.h"

USDSWeaponEquipmentComponent::USDSWeaponEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> MuzzleVFXFinder(TEXT("/Game/Art/VFX/NS_MuzzleFlash.NS_MuzzleFlash"));
	if (MuzzleVFXFinder.Succeeded())
	{
		MuzzleFlashVFX = MuzzleVFXFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> FireSoundFinder(TEXT("/Game/Audio/Cues/SC_Weapon_Rifle_Fire.SC_Weapon_Rifle_Fire"));
	if (FireSoundFinder.Succeeded())
	{
		DefaultFireSound = FireSoundFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> ReloadSoundFinder(TEXT("/Game/Audio/Cues/SC_Weapon_Reload.SC_Weapon_Reload"));
	if (ReloadSoundFinder.Succeeded())
	{
		DefaultReloadSound = ReloadSoundFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> EmptySoundFinder(TEXT("/Game/Audio/Cues/SC_Weapon_Empty.SC_Weapon_Empty"));
	if (EmptySoundFinder.Succeeded())
	{
		DefaultEmptySound = EmptySoundFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> EquipSoundFinder(TEXT("/Game/Audio/Cues/SC_Weapon_Equip.SC_Weapon_Equip"));
	if (EquipSoundFinder.Succeeded())
	{
		DefaultEquipSound = EquipSoundFinder.Object;
	}
}

void USDSWeaponEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoEquipDefaultOnBeginPlay)
	{
		USDSWeaponDataAsset* SideArmToEquip = DefaultSideArmWeapon
			? DefaultSideArmWeapon.Get()
			: USDSWeaponDataAsset::CreateDefaultSideArmPistolPreset(this);
		if (SideArmToEquip)
		{
			EquipWeapon(SideArmToEquip, false);
		}

		USDSWeaponDataAsset* WeaponToEquip = DefaultMainArmWeapon
			? DefaultMainArmWeapon.Get()
			: USDSWeaponDataAsset::CreateDefaultMainRiflePreset(this);
		if (WeaponToEquip)
		{
			EquipWeapon(WeaponToEquip, true);
		}
	}
}

void USDSWeaponEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoFireTimerHandle);
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}

	CancelReload();
	Super::EndPlay(EndPlayReason);
}

void USDSWeaponEquipmentComponent::EquipWeapon(USDSWeaponDataAsset* WeaponData, bool bSwitchToSlot)
{
	if (!WeaponData)
	{
		return;
	}

	FGameplayTag TargetSlotTag = WeaponData->SlotTag.IsValid()
		? WeaponData->SlotTag
		: SDSGameplayTags::Weapon_Slot_MainArm;

	// Enforce 2-slot limit (MainArm and SideArm only).
	if (TargetSlotTag != SDSGameplayTags::Weapon_Slot_MainArm && TargetSlotTag != SDSGameplayTags::Weapon_Slot_SideArm)
	{
		TargetSlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
	}

	const bool bReplacingActiveSlot = (ActiveSlotTag == TargetSlotTag);
	if (bReplacingActiveSlot)
	{
		StopFire();
		CancelReload();
	}

	FSDSWeaponSlotState& SlotState = WeaponSlots.FindOrAdd(TargetSlotTag);
	SlotState.WeaponData = WeaponData;
	SlotState.CurrentClipAmmo = FMath::Max(0, WeaponData->ClipSize);
	SlotState.CurrentReserveAmmo = FMath::Max(0, WeaponData->AmmoCapacity);

	if (bSwitchToSlot || !ActiveSlotTag.IsValid())
	{
		if (bReplacingActiveSlot)
		{
			OnActiveWeaponChanged.Broadcast(ActiveSlotTag, WeaponData);
			OnAmmoChanged.Broadcast(
				ActiveSlotTag,
				SlotState.CurrentClipAmmo,
				SlotState.CurrentReserveAmmo,
				WeaponData->ClipSize);
		}
		else
		{
			SwitchToSlot(TargetSlotTag);
		}
	}
	else
	{
		OnAmmoChanged.Broadcast(
			TargetSlotTag,
			SlotState.CurrentClipAmmo,
			SlotState.CurrentReserveAmmo,
			WeaponData->ClipSize);
	}
}

bool USDSWeaponEquipmentComponent::SwitchToSlot(FGameplayTag SlotTag)
{
	const FSDSWeaponSlotState* TargetSlot = WeaponSlots.Find(SlotTag);
	if (!TargetSlot || !TargetSlot->WeaponData)
	{
		return false;
	}

	if (ActiveSlotTag == SlotTag)
	{
		return true;
	}

	StopFire();
	CancelReload();

	ActiveSlotTag = SlotTag;
	OnActiveWeaponChanged.Broadcast(ActiveSlotTag, TargetSlot->WeaponData);
	OnAmmoChanged.Broadcast(
		ActiveSlotTag,
		TargetSlot->CurrentClipAmmo,
		TargetSlot->CurrentReserveAmmo,
		TargetSlot->WeaponData->ClipSize);

	if (HasBegunPlay())
	{
		if (USoundBase* EquipSfx = TargetSlot->WeaponData->EquipSound ? TargetSlot->WeaponData->EquipSound.Get() : DefaultEquipSound.Get())
		{
			if (const AActor* OwnerActor = GetOwner())
			{
				UGameplayStatics::PlaySoundAtLocation(this, EquipSfx, OwnerActor->GetActorLocation());
			}
		}
	}

	return true;
}

void USDSWeaponEquipmentComponent::StartFire()
{
	bWantsToFire = true;
	TryFireOnce();

	const FSDSWeaponSlotState* SlotState = GetActiveSlotState();
	if (!bWantsToFire || bIsReloading || !SlotState || !SlotState->WeaponData)
	{
		return;
	}

	if (SlotState->WeaponData->bAutomaticFire)
	{
		if (UWorld* World = GetWorld())
		{
			const float FireInterval = 1.f / FMath::Max(SlotState->WeaponData->FireRate, 0.1f);
			World->GetTimerManager().SetTimer(
				AutoFireTimerHandle,
				this,
				&USDSWeaponEquipmentComponent::TryFireOnce,
				FireInterval,
				true);
		}
	}
}

void USDSWeaponEquipmentComponent::StopFire()
{
	bWantsToFire = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoFireTimerHandle);
	}
}

void USDSWeaponEquipmentComponent::TryFireOnce()
{
	if (bIsReloading)
	{
		return;
	}

	FSDSWeaponSlotState* SlotState = GetActiveSlotState();
	if (!SlotState || !SlotState->WeaponData)
	{
		return;
	}

	USDSWeaponDataAsset* WeaponData = SlotState->WeaponData;

	if (SlotState->CurrentClipAmmo <= 0)
	{
		if (WeaponData->bAutoReloadOnEmpty && SlotState->CurrentReserveAmmo > 0)
		{
			StartReload();
		}
		else if (UWorld* World = GetWorld())
		{
			const double Now = World->GetTimeSeconds();
			if ((Now - LastFireTimeSeconds) >= 0.25)
			{
				LastFireTimeSeconds = Now;
				if (USoundBase* EmptySfx = WeaponData->EmptySound ? WeaponData->EmptySound.Get() : DefaultEmptySound.Get())
				{
					if (const AActor* OwnerActor = GetOwner())
					{
						UGameplayStatics::PlaySoundAtLocation(this, EmptySfx, OwnerActor->GetActorLocation());
					}
				}
			}
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double CurrentTime = World->GetTimeSeconds();
	const double FireCooldown = 1.0 / static_cast<double>(FMath::Max(WeaponData->FireRate, 0.1f));
	if ((CurrentTime - LastFireTimeSeconds) < (FireCooldown - KINDA_SMALL_NUMBER))
	{
		return;
	}

	if (!WeaponData->FireBehavior)
	{
		SDS_LOG(Warning, TEXT("Weapon '%s' has no FireBehavior assigned."), *WeaponData->WeaponName.ToString());
		return;
	}

	AActor* OwnerActor = GetOwner();
	APawn* OwnerPawn = Cast<APawn>(OwnerActor);
	AController* OwnerController = OwnerPawn ? OwnerPawn->GetController() : nullptr;

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	if (OwnerController)
	{
		OwnerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else if (OwnerActor)
	{
		OwnerActor->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	FVector PlayerEyesLocation = ViewLocation;
	FRotator PlayerEyesRotation = ViewRotation;
	if (OwnerActor)
	{
		OwnerActor->GetActorEyesViewPoint(PlayerEyesLocation, PlayerEyesRotation);
	}

	float ShoulderSign = 1.f;
	if (OwnerActor)
	{
		if (const USDSCameraComponent* CameraComp = OwnerActor->FindComponentByClass<USDSCameraComponent>())
		{
			ShoulderSign = CameraComp->GetShoulderSign();
		}
	}

	const FVector ViewDir = ViewRotation.Vector();
	const FRotationMatrix AimMatrix(ViewRotation);
	const FVector RightDir = AimMatrix.GetUnitAxis(EAxis::Y);
	const FVector UpDir = AimMatrix.GetUnitAxis(EAxis::Z);
	const FVector MuzzleLocation = PlayerEyesLocation + (ViewDir * 40.f) + (RightDir * (14.f * ShoulderSign)) - (UpDir * 10.f);

	const float StartOffset = FMath::Max(0.f, FVector::DotProduct(PlayerEyesLocation - ViewLocation, ViewDir));
	const FVector CamTraceStart = ViewLocation + (ViewDir * StartOffset);
	const FVector CamTraceEnd = CamTraceStart + (ViewDir * 10000.f);

	FCollisionQueryParams AimQueryParams(SCENE_QUERY_STAT(SDSWeaponAimTrace), false);
	if (OwnerActor)
	{
		AimQueryParams.AddIgnoredActor(OwnerActor);
	}

	FHitResult AimHit;
	const bool bAimHit = World->LineTraceSingleByChannel(AimHit, CamTraceStart, CamTraceEnd, ECC_WeaponTrace, AimQueryParams);
	const FVector AimPoint = bAimHit ? AimHit.ImpactPoint : CamTraceEnd;
	const FVector ToAim = AimPoint - MuzzleLocation;
	const FVector AimDirection = (FVector::DotProduct(ToAim, ViewDir) <= 25.f)
		? ViewDir
		: ToAim.GetSafeNormal();

	UAbilitySystemComponent* ASC = ResolveOwnerAbilitySystemComponent();

	FSDSWeaponFireContext FireContext;
	FireContext.World = World;
	FireContext.InstigatorActor = OwnerActor;
	FireContext.InstigatorController = OwnerController;
	FireContext.WeaponData = WeaponData;
	FireContext.MuzzleLocation = MuzzleLocation;
	FireContext.AimOrigin = CamTraceStart;
	FireContext.AimDirection = ViewDir;
	FireContext.bIsAiming = ASC && ASC->HasMatchingGameplayTag(SDSGameplayTags::State_Aiming);

	FSDSWeaponFireResult FireResult;
	WeaponData->FireBehavior->ExecuteFire(FireContext, FireResult);

	if (MuzzleFlashVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			MuzzleFlashVFX,
			MuzzleLocation,
			FireContext.AimDirection.Rotation(),
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::AutoRelease);
	}

	USoundBase* FireSfx = WeaponData->FireSound.Get();
	if (!FireSfx)
	{
		if (WeaponData->DamageTypeTag == SDSGameplayTags::Damage_Type_Ranged_Projectile)
		{
			FireSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Launcher_Fire.SC_Weapon_Launcher_Fire"));
		}
		else if (WeaponData->SlotTag == SDSGameplayTags::Weapon_Slot_SideArm)
		{
			FireSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Pistol_Fire.SC_Weapon_Pistol_Fire"));
		}
		else if (WeaponData->WeaponName.ToString().Contains(TEXT("Shotgun"), ESearchCase::IgnoreCase))
		{
			FireSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Shotgun_Fire.SC_Weapon_Shotgun_Fire"));
		}
		else
		{
			FireSfx = DefaultFireSound.Get();
		}
	}
	if (FireSfx)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSfx, MuzzleLocation);
	}

	LastFireTimeSeconds = CurrentTime;
	SlotState->CurrentClipAmmo = FMath::Max(0, SlotState->CurrentClipAmmo - 1);

	OnWeaponFired.Broadcast(WeaponData, FireResult);
	OnAmmoChanged.Broadcast(
		ActiveSlotTag,
		SlotState->CurrentClipAmmo,
		SlotState->CurrentReserveAmmo,
		WeaponData->ClipSize);

	if (SlotState->CurrentClipAmmo == 0 && WeaponData->bAutoReloadOnEmpty && SlotState->CurrentReserveAmmo > 0)
	{
		StartReload();
	}
}

void USDSWeaponEquipmentComponent::StartReload()
{
	if (bIsReloading)
	{
		return;
	}

	FSDSWeaponSlotState* SlotState = GetActiveSlotState();
	if (!SlotState || !SlotState->WeaponData)
	{
		return;
	}

	const USDSWeaponDataAsset* WeaponData = SlotState->WeaponData;
	if (SlotState->CurrentClipAmmo >= WeaponData->ClipSize || SlotState->CurrentReserveAmmo <= 0)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoFireTimerHandle);
	}

	bIsReloading = true;

	if (UAbilitySystemComponent* ASC = ResolveOwnerAbilitySystemComponent())
	{
		ASC->AddLooseGameplayTag(SDSGameplayTags::State_Reloading);
	}

	const float ReloadDuration = FMath::Max(0.f, WeaponData->ReloadDuration);
	OnReloadStateChanged.Broadcast(true, ReloadDuration);

	if (USoundBase* ReloadSfx = WeaponData->ReloadSound ? WeaponData->ReloadSound.Get() : DefaultReloadSound.Get())
	{
		if (const AActor* OwnerActor = GetOwner())
		{
			UGameplayStatics::PlaySoundAtLocation(this, ReloadSfx, OwnerActor->GetActorLocation());
		}
	}

	if (ReloadDuration <= KINDA_SMALL_NUMBER)
	{
		FinishReload();
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			ReloadTimerHandle,
			this,
			&USDSWeaponEquipmentComponent::FinishReload,
			ReloadDuration,
			false);
	}
}

void USDSWeaponEquipmentComponent::FinishReload()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}

	if (!bIsReloading)
	{
		return;
	}

	bIsReloading = false;

	if (UAbilitySystemComponent* ASC = ResolveOwnerAbilitySystemComponent())
	{
		ASC->RemoveLooseGameplayTag(SDSGameplayTags::State_Reloading);
	}

	if (FSDSWeaponSlotState* SlotState = GetActiveSlotState(); SlotState && SlotState->WeaponData)
	{
		const int32 NeededAmmo = FMath::Max(0, SlotState->WeaponData->ClipSize - SlotState->CurrentClipAmmo);
		const int32 TransferredAmmo = FMath::Min(NeededAmmo, SlotState->CurrentReserveAmmo);
		SlotState->CurrentClipAmmo += TransferredAmmo;
		SlotState->CurrentReserveAmmo -= TransferredAmmo;

		OnReloadStateChanged.Broadcast(false, 0.f);
		OnAmmoChanged.Broadcast(
			ActiveSlotTag,
			SlotState->CurrentClipAmmo,
			SlotState->CurrentReserveAmmo,
			SlotState->WeaponData->ClipSize);
	}
	else
	{
		OnReloadStateChanged.Broadcast(false, 0.f);
	}
}

void USDSWeaponEquipmentComponent::CancelReload()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}

	if (!bIsReloading)
	{
		return;
	}

	bIsReloading = false;

	if (UAbilitySystemComponent* ASC = ResolveOwnerAbilitySystemComponent())
	{
		ASC->RemoveLooseGameplayTag(SDSGameplayTags::State_Reloading);
	}

	OnReloadStateChanged.Broadcast(false, 0.f);
}

int32 USDSWeaponEquipmentComponent::AddReserveAmmo(FGameplayTag SlotTag, int32 Amount)
{
	if (Amount <= 0)
	{
		return 0;
	}

	FSDSWeaponSlotState* SlotState = WeaponSlots.Find(SlotTag);
	if (!SlotState || !SlotState->WeaponData)
	{
		return 0;
	}

	const int32 MaxCapacity = FMath::Max(0, SlotState->WeaponData->AmmoCapacity);
	const int32 OldReserve = SlotState->CurrentReserveAmmo;
	const int32 NewReserve = FMath::Clamp(OldReserve + Amount, 0, MaxCapacity);
	const int32 ActualAdded = NewReserve - OldReserve;

	if (ActualAdded > 0)
	{
		SlotState->CurrentReserveAmmo = NewReserve;
		OnAmmoChanged.Broadcast(
			SlotTag,
			SlotState->CurrentClipAmmo,
			SlotState->CurrentReserveAmmo,
			SlotState->WeaponData->ClipSize);
	}

	return ActualAdded;
}

USDSWeaponDataAsset* USDSWeaponEquipmentComponent::GetActiveWeaponData() const
{
	const FSDSWeaponSlotState* SlotState = GetActiveSlotState();
	return SlotState ? SlotState->WeaponData.Get() : nullptr;
}

int32 USDSWeaponEquipmentComponent::GetCurrentClipAmmo() const
{
	const FSDSWeaponSlotState* SlotState = GetActiveSlotState();
	return SlotState ? SlotState->CurrentClipAmmo : 0;
}

int32 USDSWeaponEquipmentComponent::GetCurrentReserveAmmo() const
{
	const FSDSWeaponSlotState* SlotState = GetActiveSlotState();
	return SlotState ? SlotState->CurrentReserveAmmo : 0;
}

int32 USDSWeaponEquipmentComponent::GetActiveClipSize() const
{
	const USDSWeaponDataAsset* WeaponData = GetActiveWeaponData();
	return WeaponData ? WeaponData->ClipSize : 0;
}

UAbilitySystemComponent* USDSWeaponEquipmentComponent::ResolveOwnerAbilitySystemComponent() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(OwnerActor))
	{
		if (UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent())
		{
			return ASC;
		}
	}

	return OwnerActor->FindComponentByClass<UAbilitySystemComponent>();
}

FSDSWeaponSlotState* USDSWeaponEquipmentComponent::GetActiveSlotState()
{
	return ActiveSlotTag.IsValid() ? WeaponSlots.Find(ActiveSlotTag) : nullptr;
}

const FSDSWeaponSlotState* USDSWeaponEquipmentComponent::GetActiveSlotState() const
{
	return ActiveSlotTag.IsValid() ? WeaponSlots.Find(ActiveSlotTag) : nullptr;
}

bool USDSWeaponEquipmentComponent::GetSlotState(FGameplayTag SlotTag, FSDSWeaponSlotState& OutState) const
{
	if (const FSDSWeaponSlotState* Found = WeaponSlots.Find(SlotTag))
	{
		OutState = *Found;
		return Found->WeaponData != nullptr;
	}
	return false;
}

USDSWeaponDataAsset* USDSWeaponEquipmentComponent::GetWeaponInSlot(FGameplayTag SlotTag) const
{
	const FSDSWeaponSlotState* Found = WeaponSlots.Find(SlotTag);
	return Found ? Found->WeaponData.Get() : nullptr;
}
