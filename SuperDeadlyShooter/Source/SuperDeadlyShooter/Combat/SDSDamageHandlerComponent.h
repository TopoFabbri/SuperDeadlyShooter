#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "SDSDamageHandlerComponent.generated.h"

class UAbilitySystemComponent;
class UMaterialInstanceDynamic;
class UNiagaraSystem;
class USDSAttributeSet;
class USDSHitZoneDataAsset;
class USoundBase;

UENUM(BlueprintType)
enum class ESDSDeathBehavior : uint8
{
	Ragdoll UMETA(DisplayName = "Ragdoll"),
	DestroyAfterSeconds UMETA(DisplayName = "Destroy After Seconds"),
	NotifyGameMode UMETA(DisplayName = "Notify GameMode")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FSDSOnDamageTakenSignature,
	AActor*, Victim,
	float, DamageAmount,
	FGameplayTag, DamageTypeTag,
	AActor*, InstigatorActor
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FSDSOnCharacterDiedSignature,
	AActor*, Victim,
	AActor*, Killer,
	FGameplayTag, DamageTypeTag
);

/**
 * Unified damage receiver, hit-flash feedback, 3D damage popup spawner, and death handler.
 * Supports both GAS USDSAttributeSet::Health and fallback local health for non-GAS actors (e.g. Target Dummies).
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSDamageHandlerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSDamageHandlerComponent();

	/** Applies damage, triggers hit flash + optional popup, and handles zero-health death. Returns true if damage was applied. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	bool ApplyDamage(float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor, const FHitResult& HitResult);

	/** Restores health up to MaxHealth (no-op when dead). Returns the actual amount of health restored. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	float ApplyHealing(float HealAmount);

	UFUNCTION(BlueprintPure, Category = "Combat|Damage")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Combat|Damage")
	float GetCurrentHealth() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Damage")
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Combat|Damage")
	float GetHealthNormalized() const;

	/** Resets health to max and clears dead state (useful for testing/respawn). */
	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	void ResetHealth();

	/** Clears active hit-flash/ragdoll/destroy timers and cached dynamic materials before pooling. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Damage")
	void PrepareForPool();

	UPROPERTY(BlueprintAssignable, Category = "Combat|Damage")
	FSDSOnDamageTakenSignature OnDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Damage")
	FSDSOnCharacterDiedSignature OnCharacterDied;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Death")
	ESDSDeathBehavior DeathBehavior = ESDSDeathBehavior::Ragdoll;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Death", meta = (ClampMin = "0.0"))
	float DestroyDelaySeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Death", meta = (ClampMin = "0.0"))
	float RagdollDeathImpulse = 120.0f;

	/** Optional hit-zone multiplier config mapping skeleton bones to damage multipliers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|HitZones")
	TObjectPtr<USDSHitZoneDataAsset> HitZoneConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback", meta = (ClampMin = "0.01"))
	float HitFlashDuration = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback")
	FLinearColor HitFlashColor = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback")
	FName HitFlashMaterialParamName = FName(TEXT("Color"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback")
	bool bSpawnDamagePopups = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Feedback")
	TObjectPtr<UNiagaraSystem> BloodImpactVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> HurtSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Audio")
	TObjectPtr<USoundBase> DeathSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Health", meta = (ClampMin = "1.0"))
	float FallbackMaxHealth = 100.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void TriggerHitFlash();
	void ClearHitFlash();
	void SpawnDamagePopup(float DamageAmount, const FVector& WorldLocation, const FLinearColor& PopupColor);
	void HandleDeath(AActor* Killer, FGameplayTag DamageTypeTag, const FHitResult& HitResult);

	UAbilitySystemComponent* ResolveAbilitySystemComponent() const;
	USDSAttributeSet* ResolveAttributeSet() const;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat|Health")
	float FallbackHealth = 100.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat|Health")
	bool bIsDead = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> CachedDynamicMaterials;

	UPROPERTY(Transient)
	TArray<FLinearColor> OriginalMaterialColors;

	UPROPERTY(Transient)
	TArray<FName> CachedMaterialParamNames;

	FTimerHandle HitFlashTimerHandle;
	FTimerHandle RagdollTimerHandle;
	FTimerHandle DestroyTimerHandle;
};
