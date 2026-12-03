// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SDSHitZoneDataAsset.generated.h"

class UPhysicsAsset;
class USkeletalMesh;

/** Defines a hit-zone group (e.g. Head, Torso, Limb) with damage multiplier and popup color. */
USTRUCT(BlueprintType)
struct SUPERDEADLYSHOOTER_API FSDSHitZoneDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitZone")
	FName ZoneName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitZone", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitZone")
	FLinearColor PopupColor = FLinearColor::Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitZone")
	bool bIsCriticalZone = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HitZone")
	TArray<FName> BoneNames;
};

/** Result of resolving a hit bone against USDSHitZoneDataAsset. */
USTRUCT(BlueprintType)
struct SUPERDEADLYSHOOTER_API FSDSHitZoneResolveResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HitZone")
	FName ZoneName = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "HitZone")
	float DamageMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "HitZone")
	FLinearColor PopupColor = FLinearColor::Red;

	UPROPERTY(BlueprintReadOnly, Category = "HitZone")
	bool bIsCriticalZone = false;
};

/**
 * Configurable hit-zone damage multiplier asset mapping skeleton bones to damage zones.
 * Includes CallInEditor tools to auto-populate from a SkeletalMesh and validate PhysicsAssets.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSHitZoneDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitZones")
	TArray<FSDSHitZoneDefinition> HitZones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitZones", meta = (ClampMin = "0.0"))
	float DefaultMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitZones")
	FLinearColor DefaultPopupColor = FLinearColor::Red;

	/** Resolves a bone name to its configured hit-zone multiplier and feedback color. */
	UFUNCTION(BlueprintPure, Category = "HitZones")
	FSDSHitZoneResolveResult ResolveBone(FName BoneName) const;

	/** Rebuilds transient bone lookup cache from HitZones. */
	void RebuildCache();

	virtual void PostLoad() override;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category = "HitZones|Tools")
	TObjectPtr<USkeletalMesh> PreviewSkeletalMesh;

	UPROPERTY(EditAnywhere, Category = "HitZones|Tools")
	TArray<TObjectPtr<UPhysicsAsset>> PhysicsAssetsToValidate;
#endif

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	/** Populates Head (2.0x), Torso (1.0x), and Limb (0.75x) zones from PreviewSkeletalMesh bones. */
	UFUNCTION(CallInEditor, Category = "HitZones|Tools")
	void AutoPopulateFromSkeleton();

	/** Validates PhysicsAssetsToValidate for unmapped physics bodies or mapped bones lacking colliders. */
	UFUNCTION(CallInEditor, Category = "HitZones|Tools")
	void ValidatePhysicsAssets();
#endif

private:
	UPROPERTY(Transient)
	TMap<FName, int32> BoneToZoneIndexCache;
};
