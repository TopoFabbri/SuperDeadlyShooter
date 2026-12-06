// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Endings/SDSEndingConfigurationDataAsset.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayTagContainer.h"
#include "SuperDeadlyShooterGameModeBase.generated.h"

class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FSDSGameModeCharacterDiedSignature,
	AActor*, Victim,
	AActor*, Killer,
	FGameplayTag, DamageTypeTag
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FSDSGameModePlayerEscapedSignature,
	AActor*, EscapingPlayer
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FSDSOnKillCountChangedSignature,
	int32, NewKillCount
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnEndingEvaluatedSignature,
	const FSDSEndingTier&, EvaluatedEnding,
	int32, FinalKillCount
);

/**
 * 
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASuperDeadlyShooterGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASuperDeadlyShooterGameModeBase();

	/** Called by USDSDamageHandlerComponent when any actor reaches zero health. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Death")
	void NotifyActorDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag);

	/** Called by ASDSDestinyDoor when the player escapes Purgatory. */
	UFUNCTION(BlueprintCallable, Category = "Quest|Escape")
	void NotifyPlayerEscapedPurgatory(AActor* EscapingPlayer);

	UPROPERTY(BlueprintAssignable, Category = "Combat|Death")
	FSDSGameModeCharacterDiedSignature OnCharacterDied;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Escape")
	FSDSGameModePlayerEscapedSignature OnPlayerEscapedPurgatory;

	UPROPERTY(BlueprintAssignable, Category = "Ending|Events")
	FSDSOnKillCountChangedSignature OnKillCountChanged;

	UPROPERTY(BlueprintAssignable, Category = "Ending|Events")
	FSDSOnEndingEvaluatedSignature OnEndingEvaluated;

	/** Optional Ending Configuration DataAsset; falls back to USDSDeveloperSettings or runtime defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending")
	TObjectPtr<USDSEndingConfigurationDataAsset> EndingConfig;

	/** Looping combat music played on BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> BackgroundMusic;

	/** Looping ambient drone played on BeginPlay. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> AmbientDrone;

protected:
	virtual void BeginPlay() override;

public:

	UFUNCTION(BlueprintCallable, Category = "Ending")
	void SetEnemyKillCount(int32 NewKillCount);

	UFUNCTION(BlueprintPure, Category = "Ending")
	int32 GetEnemyKillCount() const { return EnemyKillCount; }

	UFUNCTION(BlueprintCallable, Category = "Ending")
	FSDSEndingTier EvaluateEscapeEnding();

	UFUNCTION(BlueprintCallable, Category = "Ending")
	FSDSEndingTier EvaluateGameOverEnding();

	UFUNCTION(BlueprintPure, Category = "Ending")
	FSDSEndingTier GetLastEvaluatedEnding() const { return LastEvaluatedEnding; }

	UFUNCTION(BlueprintPure, Category = "Ending")
	bool HasEvaluatedEnding() const { return bHasEvaluatedEnding; }

	UFUNCTION(BlueprintCallable, Category = "Ending")
	USDSEndingConfigurationDataAsset* GetEndingConfig();

private:
	void CommitEvaluatedEnding(const FSDSEndingTier& EvaluatedTier);

	int32 EnemyKillCount = 0;
	bool bHasEvaluatedEnding = false;
	FSDSEndingTier LastEvaluatedEnding;
};
