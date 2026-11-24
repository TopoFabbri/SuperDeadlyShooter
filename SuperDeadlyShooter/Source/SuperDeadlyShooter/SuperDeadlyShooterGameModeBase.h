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

	UPROPERTY(BlueprintAssignable, Category = "Combat|Death")
	FSDSGameModeCharacterDiedSignature OnCharacterDied;
};
