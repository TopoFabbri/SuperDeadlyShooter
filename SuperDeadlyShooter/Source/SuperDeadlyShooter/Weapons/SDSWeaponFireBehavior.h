// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "UObject/Object.h"
#include "SDSWeaponFireBehavior.generated.h"

class AActor;
class AController;
class USDSWeaponDataAsset;
class UWorld;

/**
 * Runtime context passed to a weapon fire behavior when executing a shot.
 */
USTRUCT(BlueprintType)
struct SUPERDEADLYSHOOTER_API FSDSWeaponFireContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	TObjectPtr<UWorld> World = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	TObjectPtr<AActor> InstigatorActor = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	TObjectPtr<AController> InstigatorController = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	TObjectPtr<const USDSWeaponDataAsset> WeaponData = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	FVector MuzzleLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	FVector AimOrigin = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	FVector AimDirection = FVector::ForwardVector;

	UPROPERTY(BlueprintReadWrite, Category = "Weapon|Fire")
	bool bIsAiming = false;
};

/**
 * Output summary produced by executing a weapon fire behavior.
 */
USTRUCT(BlueprintType)
struct SUPERDEADLYSHOOTER_API FSDSWeaponFireResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Fire")
	bool bHit = false;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Fire")
	bool bRolledHit = true;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Fire")
	FVector TraceStart = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Fire")
	FVector TraceEnd = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Fire")
	FHitResult HitResult;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|Fire")
	float DamageDealt = 0.f;
};

/**
 * Abstract base class for modular weapon firing behaviors.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSWeaponFireBehavior : public UObject
{
	GENERATED_BODY()

public:
	/** Executes the firing behavior for the provided context and populates OutResult. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Fire")
	virtual bool ExecuteFire(const FSDSWeaponFireContext& Context, FSDSWeaponFireResult& OutResult);
};
