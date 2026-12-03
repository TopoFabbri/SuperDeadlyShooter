// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/SDSHitZoneDataAsset.h"

#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "ReferenceSkeleton.h"

FSDSHitZoneResolveResult USDSHitZoneDataAsset::ResolveBone(FName BoneName) const
{
	FSDSHitZoneResolveResult Result;
	Result.DamageMultiplier = DefaultMultiplier;
	Result.PopupColor = DefaultPopupColor;

	if (BoneName != NAME_None)
	{
		if (const int32* ZoneIdx = BoneToZoneIndexCache.Find(BoneName))
		{
			if (HitZones.IsValidIndex(*ZoneIdx))
			{
				const FSDSHitZoneDefinition& Def = HitZones[*ZoneIdx];
				Result.ZoneName = Def.ZoneName;
				Result.DamageMultiplier = Def.DamageMultiplier;
				Result.PopupColor = Def.PopupColor;
				Result.bIsCriticalZone = Def.bIsCriticalZone;
			}
		}
	}

	return Result;
}

void USDSHitZoneDataAsset::RebuildCache()
{
	BoneToZoneIndexCache.Reset();
	for (int32 ZoneIdx = 0; ZoneIdx < HitZones.Num(); ++ZoneIdx)
	{
		for (const FName& BoneName : HitZones[ZoneIdx].BoneNames)
		{
			if (BoneName != NAME_None)
			{
				BoneToZoneIndexCache.Add(BoneName, ZoneIdx);
			}
		}
	}
}

void USDSHitZoneDataAsset::PostLoad()
{
	Super::PostLoad();
	RebuildCache();
}

#if WITH_EDITOR
void USDSHitZoneDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RebuildCache();
}

void USDSHitZoneDataAsset::AutoPopulateFromSkeleton()
{
	if (!PreviewSkeletalMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("USDSHitZoneDataAsset::AutoPopulateFromSkeleton: PreviewSkeletalMesh is null."));
		return;
	}

	Modify();

	FSDSHitZoneDefinition HeadZone;
	HeadZone.ZoneName = FName(TEXT("Head"));
	HeadZone.DamageMultiplier = 2.0f;
	HeadZone.PopupColor = FLinearColor(1.0f, 0.85f, 0.1f, 1.0f);
	HeadZone.bIsCriticalZone = true;

	FSDSHitZoneDefinition TorsoZone;
	TorsoZone.ZoneName = FName(TEXT("Torso"));
	TorsoZone.DamageMultiplier = 1.0f;
	TorsoZone.PopupColor = FLinearColor::Red;

	FSDSHitZoneDefinition LimbZone;
	LimbZone.ZoneName = FName(TEXT("Limb"));
	LimbZone.DamageMultiplier = 0.75f;
	LimbZone.PopupColor = FLinearColor(0.72f, 0.72f, 0.72f, 1.0f);

	const FReferenceSkeleton& RefSkel = PreviewSkeletalMesh->GetRefSkeleton();
	const int32 NumBones = RefSkel.GetNum();
	for (int32 BoneIdx = 0; BoneIdx < NumBones; ++BoneIdx)
	{
		const FName BoneName = RefSkel.GetBoneName(BoneIdx);
		const FString Lower = BoneName.ToString().ToLower();

		if (Lower == TEXT("root"))
		{
			continue;
		}
		if (Lower.Contains(TEXT("head")) || Lower.Contains(TEXT("neck")))
		{
			HeadZone.BoneNames.Add(BoneName);
		}
		else if (Lower.Contains(TEXT("arm")) || Lower.Contains(TEXT("hand")) ||
			Lower.Contains(TEXT("thigh")) || Lower.Contains(TEXT("calf")) ||
			Lower.Contains(TEXT("leg")) || Lower.Contains(TEXT("foot")) || Lower.Contains(TEXT("toe")))
		{
			LimbZone.BoneNames.Add(BoneName);
		}
		else if (Lower.Contains(TEXT("spine")) || Lower.Contains(TEXT("pelvis")) || Lower.Contains(TEXT("clavicle")))
		{
			TorsoZone.BoneNames.Add(BoneName);
		}
	}

	HitZones.Reset();
	HitZones.Add(MoveTemp(HeadZone));
	HitZones.Add(MoveTemp(TorsoZone));
	HitZones.Add(MoveTemp(LimbZone));
	RebuildCache();
	MarkPackageDirty();

	UE_LOG(LogTemp, Log, TEXT("USDSHitZoneDataAsset::AutoPopulateFromSkeleton populated %d bones from %s."),
		BoneToZoneIndexCache.Num(), *PreviewSkeletalMesh->GetName());
}

void USDSHitZoneDataAsset::ValidatePhysicsAssets()
{
	RebuildCache();

	for (const UPhysicsAsset* PhysAsset : PhysicsAssetsToValidate)
	{
		if (!PhysAsset)
		{
			continue;
		}

		TSet<FName> PhysBones;
		for (const USkeletalBodySetup* BodySetup : PhysAsset->SkeletalBodySetups)
		{
			if (!BodySetup)
			{
				continue;
			}
			const FName BoneName = BodySetup->BoneName;
			PhysBones.Add(BoneName);

			if (!BoneToZoneIndexCache.Contains(BoneName))
			{
				UE_LOG(LogTemp, Warning, TEXT("[HitZone Validate] %s has physics body '%s' not mapped in HitZones."),
					*PhysAsset->GetName(), *BoneName.ToString());
			}
		}

		for (const auto& Pair : BoneToZoneIndexCache)
		{
			if (!PhysBones.Contains(Pair.Key))
			{
				UE_LOG(LogTemp, Warning, TEXT("[HitZone Validate] %s is missing a physics body for mapped bone '%s'."),
					*PhysAsset->GetName(), *Pair.Key.ToString());
			}
		}
	}
}
#endif
