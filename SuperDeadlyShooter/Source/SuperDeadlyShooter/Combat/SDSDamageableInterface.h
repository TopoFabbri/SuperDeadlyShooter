#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "SDSDamageableInterface.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class USDSDamageableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Universal damage receiver interface for characters, target dummies, and destructible props.
 */
class SUPERDEADLYSHOOTER_API ISDSDamageableInterface
{
	GENERATED_BODY()

public:
	/** Applies damage to this actor with a gameplay tag, instigator, and hit result. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat|Damage")
	void ReceiveDamage(float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor, const FHitResult& HitResult);

	/** Returns true if this actor has reached zero health and entered its death state. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat|Damage")
	bool IsDead() const;

	/** Returns normalized health in [0, 1]. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Combat|Damage")
	float GetHealthNormalized() const;
};
