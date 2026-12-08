// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/SDSCollisionChannels.h"
#include "Engine/EngineTypes.h"
#include "Weapons/SDSWeaponFireBehavior.h"
#include "SDSHitscanFireBehavior.generated.h"

/**
 * Instant line-trace hitscan weapon fire behavior with probability roll, cone spread,
 * interface/component damage routing, and debug tracer visualization.
 */
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class SUPERDEADLYSHOOTER_API USDSHitscanFireBehavior : public USDSWeaponFireBehavior
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float MaxRange = 10000.f;

	/** Max range multiplier applied while aiming down sights (ADS). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FireBehavior|Hitscan", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float ADSMaxRangeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_WeaponTrace;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float BaseHitProbability = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float SpreadAngleDegrees = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float MissDeflectionDegrees = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan", meta = (ClampMin = "1"))
	int32 PelletCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	FColor TracerColor = FColor(255, 200, 40);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float TracerDuration = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float TracerThickness = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	FColor ImpactSparkColor = FColor(255, 110, 20);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float ImpactSparkRadius = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Hitscan")
	float ImpactSparkDuration = 0.2f;

	virtual bool ExecuteFire(const FSDSWeaponFireContext& Context, FSDSWeaponFireResult& OutResult) override;
};
