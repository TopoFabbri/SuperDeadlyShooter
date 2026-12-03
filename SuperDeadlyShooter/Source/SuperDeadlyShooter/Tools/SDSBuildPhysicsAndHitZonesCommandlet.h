// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSBuildPhysicsAndHitZonesCommandlet.generated.h"

/**
 * Rebuilds clean per-bone PhysicsAssets (capsules/spheres + ragdoll constraints) for all
 * enemy and hero SkeletalMeshes and creates/validates /Game/Data/Combat/DA_DefaultEnemyHitZones.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSBuildPhysicsAndHitZonesCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSBuildPhysicsAndHitZonesCommandlet();

	virtual int32 Main(const FString& Params) override;
};
