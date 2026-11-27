// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayTagContainer.h"
#include "SuperDeadlyShooterGameModeBase.generated.h"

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
};
