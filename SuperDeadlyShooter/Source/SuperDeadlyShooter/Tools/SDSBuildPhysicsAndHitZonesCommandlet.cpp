// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSBuildPhysicsAndHitZonesCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyCharacter.h"
#include "Combat/SDSHitZoneDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/SDSCollisionChannels.h"
#include "Encounters/SDSEnemyPoolSubsystem.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Weapons/SDSHitscanFireBehavior.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "ReferenceSkeleton.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

USDSBuildPhysicsAndHitZonesCommandlet::USDSBuildPhysicsAndHitZonesCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

#if WITH_EDITOR
namespace
{
	static float GetDesiredWorldRadiusForBone(const FString& LowerBoneName, float MeshScaleMultiplier)
	{
		if (LowerBoneName.Contains(TEXT("head")))
		{
			return 14.0f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("neck")))
		{
			return 8.0f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("pelvis")))
		{
			return 14.0f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("spine")))
		{
			return 14.0f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("clavicle")))
		{
			return 9.0f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("upperarm")) || LowerBoneName.Contains(TEXT("thigh")))
		{
			return 9.0f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("lowerarm")) || LowerBoneName.Contains(TEXT("calf")))
		{
			return 7.5f * MeshScaleMultiplier;
		}
		if (LowerBoneName.Contains(TEXT("hand")) || LowerBoneName.Contains(TEXT("foot")))
		{
			return 6.5f * MeshScaleMultiplier;
		}
		return 8.0f * MeshScaleMultiplier;
	}

	static bool ShouldCreateBodyForBone(const FString& LowerBoneName)
	{
		if (LowerBoneName == TEXT("root") || LowerBoneName.Contains(TEXT("toe")))
		{
			return false;
		}
		return true;
	}

	static bool SaveAssetPackage(UObject* Asset)
	{
		if (!Asset)
		{
			return false;
		}
		UPackage* Pkg = Asset->GetOutermost();
		Pkg->MarkPackageDirty();
		const FString Filename = FPackageName::LongPackageNameToFilename(Pkg->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Pkg, Asset, *Filename, SaveArgs);
	}

	static UPhysicsAsset* RebuildPhysicsAssetForMesh(const TCHAR* MeshPath, const TCHAR* PhysAssetPath, float RadiusScale = 1.0f)
	{
		USkeletalMesh* SkelMesh = LoadObject<USkeletalMesh>(nullptr, MeshPath);
		UPhysicsAsset* PhysAsset = LoadObject<UPhysicsAsset>(nullptr, PhysAssetPath);
		if (!SkelMesh || !PhysAsset)
		{
			UE_LOG(LogTemp, Error, TEXT("RebuildPhysicsAssetForMesh: Failed to load %s or %s"), MeshPath, PhysAssetPath);
			return nullptr;
		}

		const FReferenceSkeleton& RefSkel = SkelMesh->GetRefSkeleton();
		const int32 NumBones = RefSkel.GetNum();
		if (NumBones <= 0)
		{
			return nullptr;
		}

		TArray<FTransform> CompSpaceTMs;
		CompSpaceTMs.SetNum(NumBones);
		TArray<TArray<int32>> Children;
		Children.SetNum(NumBones);

		for (int32 i = 0; i < NumBones; ++i)
		{
			const FTransform& LocalTM = RefSkel.GetRefBonePose()[i];
			const int32 ParentIdx = RefSkel.GetParentIndex(i);
			CompSpaceTMs[i] = (ParentIdx != INDEX_NONE) ? (LocalTM * CompSpaceTMs[ParentIdx]) : LocalTM;
			if (ParentIdx != INDEX_NONE)
			{
				Children[ParentIdx].Add(i);
			}
		}

		PhysAsset->Modify();
		PhysAsset->SkeletalBodySetups.Reset();
		PhysAsset->ConstraintSetup.Reset();
		PhysAsset->PreviewSkeletalMesh = SkelMesh;

		TMap<int32, FName> BoneIdxToBodyName;

		for (int32 BoneIdx = 0; BoneIdx < NumBones; ++BoneIdx)
		{
			const FName BoneName = RefSkel.GetBoneName(BoneIdx);
			const FString Lower = BoneName.ToString().ToLower();
			if (!ShouldCreateBodyForBone(Lower))
			{
				continue;
			}

			const FTransform& BoneTM = CompSpaceTMs[BoneIdx];
			const float WorldRadius = GetDesiredWorldRadiusForBone(Lower, RadiusScale);
			const float LocalRadius = WorldRadius;

			USkeletalBodySetup* BodySetup = NewObject<USkeletalBodySetup>(PhysAsset, NAME_None, RF_Transactional);
			BodySetup->BoneName = BoneName;
			BodySetup->PhysicsType = PhysType_Default;
			BodySetup->CollisionReponse = EBodyCollisionResponse::BodyCollision_Enabled;
			BodySetup->DefaultInstance.LinearDamping = 0.5f;
			BodySetup->DefaultInstance.AngularDamping = 1.5f;

			if (Lower.Contains(TEXT("head")))
			{
				FKSphereElem Sphere(LocalRadius);
				const FVector LocalUp = BoneTM.InverseTransformVectorNoScale(FVector::UpVector).GetSafeNormal();
				Sphere.Center = LocalUp * (10.0f * RadiusScale);
				BodySetup->AggGeom.SphereElems.Add(Sphere);
			}
			else if (Children[BoneIdx].Num() > 0)
			{
				// Aim capsule toward the first child bone in component space.
				const int32 ChildIdx = Children[BoneIdx][0];
				const FVector StartWorld = BoneTM.GetLocation();
				const FVector EndWorld = CompSpaceTMs[ChildIdx].GetLocation();
				const FVector DeltaWorld = EndWorld - StartWorld;
				const float DistWorld = DeltaWorld.Size();

				if (DistWorld > 2.0f)
				{
					const FVector MidWorld = (StartWorld + EndWorld) * 0.5f;
					const FVector LocalCenter = BoneTM.InverseTransformVectorNoScale(MidWorld - StartWorld);
					const FVector LocalDir = BoneTM.InverseTransformVectorNoScale(DeltaWorld.GetSafeNormal()).GetSafeNormal();
					const FRotator LocalRot = FRotationMatrix::MakeFromZ(LocalDir).Rotator();
					const float WorldLen = FMath::Max(2.0f, DistWorld - WorldRadius * 0.5f);

					FKSphylElem Sphyl(LocalRadius, WorldLen);
					Sphyl.Center = LocalCenter;
					Sphyl.Rotation = LocalRot;
					BodySetup->AggGeom.SphylElems.Add(Sphyl);
				}
				else
				{
					FKSphereElem Sphere(LocalRadius);
					BodySetup->AggGeom.SphereElems.Add(Sphere);
				}
			}
			else
			{
				FKSphereElem Sphere(LocalRadius);
				BodySetup->AggGeom.SphereElems.Add(Sphere);
			}

			PhysAsset->SkeletalBodySetups.Add(BodySetup);
			BoneIdxToBodyName.Add(BoneIdx, BoneName);
		}

		// Create ragdoll constraints between each body and its nearest ancestor with a body.
		for (const auto& Pair : BoneIdxToBodyName)
		{
			const int32 ChildIdx = Pair.Key;
			int32 AncestorIdx = RefSkel.GetParentIndex(ChildIdx);
			while (AncestorIdx != INDEX_NONE && !BoneIdxToBodyName.Contains(AncestorIdx))
			{
				AncestorIdx = RefSkel.GetParentIndex(AncestorIdx);
			}
			if (AncestorIdx == INDEX_NONE)
			{
				continue;
			}

			const FName ChildName = Pair.Value;
			const FName ParentName = BoneIdxToBodyName[AncestorIdx];

			UPhysicsConstraintTemplate* Constraint = NewObject<UPhysicsConstraintTemplate>(PhysAsset, NAME_None, RF_Transactional);
			Constraint->DefaultInstance.JointName = ChildName;
			Constraint->DefaultInstance.ConstraintBone1 = ChildName;
			Constraint->DefaultInstance.ConstraintBone2 = ParentName;
			Constraint->DefaultInstance.SetDisableCollision(true);

			const FTransform ParentNoScale(CompSpaceTMs[AncestorIdx].GetRotation(), CompSpaceTMs[AncestorIdx].GetLocation(), FVector::OneVector);
			const FTransform ChildNoScale(CompSpaceTMs[ChildIdx].GetRotation(), CompSpaceTMs[ChildIdx].GetLocation(), FVector::OneVector);
			const FTransform ChildRelToParent = ChildNoScale.GetRelativeTransform(ParentNoScale);
			Constraint->DefaultInstance.SetRefFrame(EConstraintFrame::Frame1, FTransform::Identity);
			Constraint->DefaultInstance.SetRefFrame(EConstraintFrame::Frame2, ChildRelToParent);

			Constraint->DefaultInstance.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
			Constraint->DefaultInstance.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
			Constraint->DefaultInstance.SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
			Constraint->DefaultInstance.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, 40.0f);
			Constraint->DefaultInstance.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Limited, 30.0f);
			Constraint->DefaultInstance.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Limited, 25.0f);
			Constraint->DefaultInstance.ProfileInstance.bEnableProjection = true;
			Constraint->DefaultInstance.ProfileInstance.ProjectionLinearTolerance = 2.0f;
			Constraint->DefaultInstance.ProfileInstance.ProjectionAngularTolerance = 10.0f;

			PhysAsset->ConstraintSetup.Add(Constraint);
		}

		PhysAsset->UpdateBodySetupIndexMap();
		PhysAsset->UpdateBoundsBodiesArray();
		SkelMesh->SetPhysicsAsset(PhysAsset);
		SaveAssetPackage(PhysAsset);
		SaveAssetPackage(SkelMesh);

		UE_LOG(LogTemp, Log, TEXT("Rebuilt %s: %d bodies, %d constraints."),
			*PhysAsset->GetName(), PhysAsset->SkeletalBodySetups.Num(), PhysAsset->ConstraintSetup.Num());
		return PhysAsset;
	}
}
#endif

int32 USDSBuildPhysicsAndHitZonesCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	struct FMeshPair
	{
		const TCHAR* MeshPath;
		const TCHAR* PhysAssetPath;
		float RadiusScale;
	};

	const FMeshPair Pairs[] = {
		{ TEXT("/Game/Art/Characters/SK_Enemy_Scout.SK_Enemy_Scout"), TEXT("/Game/Art/Characters/SK_Enemy_Scout_PhysicsAsset.SK_Enemy_Scout_PhysicsAsset"), 1.0f },
		{ TEXT("/Game/Art/Characters/SK_Enemy_Heavy.SK_Enemy_Heavy"), TEXT("/Game/Art/Characters/SK_Enemy_Heavy_PhysicsAsset.SK_Enemy_Heavy_PhysicsAsset"), 1.25f },
		{ TEXT("/Game/Art/Characters/SK_Enemy_Sentinel.SK_Enemy_Sentinel"), TEXT("/Game/Art/Characters/SK_Enemy_Sentinel_PhysicsAsset.SK_Enemy_Sentinel_PhysicsAsset"), 1.0f },
		{ TEXT("/Game/Art/Characters/SK_Enemy_Bombardier.SK_Enemy_Bombardier"), TEXT("/Game/Art/Characters/SK_Enemy_Bombardier_PhysicsAsset.SK_Enemy_Bombardier_PhysicsAsset"), 1.15f },
		{ TEXT("/Game/Art/Characters/SK_Hero_Bob.SK_Hero_Bob"), TEXT("/Game/Art/Characters/SK_Hero_Bob_PhysicsAsset.SK_Hero_Bob_PhysicsAsset"), 1.0f },
	};

	TArray<TObjectPtr<UPhysicsAsset>> EnemyPhysAssets;
	for (int32 i = 0; i < UE_ARRAY_COUNT(Pairs); ++i)
	{
		if (UPhysicsAsset* Rebuilt = RebuildPhysicsAssetForMesh(Pairs[i].MeshPath, Pairs[i].PhysAssetPath, Pairs[i].RadiusScale))
		{
			if (i < 4)
			{
				EnemyPhysAssets.Add(Rebuilt);
			}
		}
	}

	const TCHAR* HitZonePkgPath = TEXT("/Game/Data/Combat/DA_DefaultEnemyHitZones");
	UPackage* Pkg = CreatePackage(HitZonePkgPath);
	USDSHitZoneDataAsset* HitZoneDA = FindObject<USDSHitZoneDataAsset>(Pkg, TEXT("DA_DefaultEnemyHitZones"));
	if (!HitZoneDA)
	{
		HitZoneDA = NewObject<USDSHitZoneDataAsset>(Pkg, TEXT("DA_DefaultEnemyHitZones"), RF_Public | RF_Standalone);
		FAssetRegistryModule::AssetCreated(HitZoneDA);
	}

	HitZoneDA->PreviewSkeletalMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Art/Characters/SK_Enemy_Scout.SK_Enemy_Scout"));
	HitZoneDA->PhysicsAssetsToValidate = EnemyPhysAssets;
	HitZoneDA->AutoPopulateFromSkeleton();
	HitZoneDA->ValidatePhysicsAssets();
	SaveAssetPackage(HitZoneDA);

	UE_LOG(LogTemp, Log, TEXT("USDSBuildPhysicsAndHitZonesCommandlet finished successfully."));

	if (Params.Contains(TEXT("VerifyTrace")))
	{
		const TCHAR* WeaponPaths[] = {
			TEXT("/Game/Weapons/DA_Weapon_MainRifle.DA_Weapon_MainRifle"),
			TEXT("/Game/Weapons/DA_Weapon_Shotgun.DA_Weapon_Shotgun"),
			TEXT("/Game/Weapons/DA_Weapon_SideArmPistol.DA_Weapon_SideArmPistol"),
		};
		for (const TCHAR* WPath : WeaponPaths)
		{
			if (USDSWeaponDataAsset* WDA = LoadObject<USDSWeaponDataAsset>(nullptr, WPath))
			{
				if (USDSHitscanFireBehavior* Hitscan = Cast<USDSHitscanFireBehavior>(WDA->FireBehavior))
				{
					UE_LOG(LogTemp, Warning, TEXT("[VerifyTrace] Weapon %s TraceChannel=%d (ECC_WeaponTrace=%d, ECC_Visibility=%d)"),
						*WDA->GetName(), (int32)Hitscan->TraceChannel.GetValue(), (int32)ECC_WeaponTrace, (int32)ECC_Visibility);
				}
			}
		}

		UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
		if (TestWorld)
		{
			TestWorld->InitializeActorsForPlay(FURL());
			const TCHAR* ArchPaths[] = {
				TEXT("/Game/Characters/Enemies/DA_Enemy_FastGhoul.DA_Enemy_FastGhoul"),
				TEXT("/Game/Characters/Enemies/DA_Enemy_SlowBrute.DA_Enemy_SlowBrute"),
				TEXT("/Game/Characters/Enemies/DA_Enemy_MeleeStalker.DA_Enemy_MeleeStalker"),
				TEXT("/Game/Characters/Enemies/DA_EnemyArchetype_PurgatorySentinel.DA_EnemyArchetype_PurgatorySentinel"),
				TEXT("/Game/Characters/Enemies/DA_EnemyArchetype_PurgatoryBombardier.DA_EnemyArchetype_PurgatoryBombardier"),
			};
			USDSEnemyPoolSubsystem* Pool = TestWorld->GetSubsystem<USDSEnemyPoolSubsystem>();
			if (Pool)
			{
				Pool->PrewarmPool(2);
			}
			for (const TCHAR* ArchPath : ArchPaths)
			{
				USDSEnemyArchetypeDataAsset* Arch = LoadObject<USDSEnemyArchetypeDataAsset>(nullptr, ArchPath);
				const FTransform SpawnTM(FRotator::ZeroRotator, FVector(1000.f, 0.f, 100.f));
				ASDSEnemyCharacter* Enemy = Pool ? Pool->AcquireEnemy(SpawnTM, Arch) : nullptr;
				if (Enemy && Arch)
				{
					for (int32 TickIdx = 0; TickIdx < 5; ++TickIdx)
					{
						TestWorld->Tick(LEVELTICK_All, 0.016f);
					}
					const FTransform HeadTM = Enemy->GetMesh()->GetBoneTransform(TEXT("head"));
					const FVector HeadLoc = HeadTM.GetLocation();
					const FVector SpineLoc = Enemy->GetMesh()->GetBoneLocation(TEXT("spine_01"));
					FVector BodyHeadLoc = FVector::ZeroVector;
					for (const FBodyInstance* BI : Enemy->GetMesh()->Bodies)
					{
						if (BI && BI->GetBodySetup() && BI->GetBodySetup()->BoneName == TEXT("head"))
						{
							BodyHeadLoc = BI->GetUnrealWorldTransform().GetLocation();
							break;
						}
					}
					FCollisionQueryParams QP(SCENE_QUERY_STAT(VerifyTrace), false);
					FHitResult HeadHit, HeadOffHit, SpineHit;
					const FVector HeadCenter = HeadLoc + FVector(0.f, 0.f, 10.f);
					const bool bHead = TestWorld->LineTraceSingleByChannel(HeadHit, HeadCenter + FVector(200, 0, 0), HeadCenter - FVector(200, 0, 0), ECC_WeaponTrace, QP);
					const FVector HeadOffLoc = HeadCenter + FVector(0.f, 8.f, 0.f);
					const bool bHeadOff = TestWorld->LineTraceSingleByChannel(HeadOffHit, HeadOffLoc + FVector(200, 0, 0), HeadOffLoc - FVector(200, 0, 0), ECC_WeaponTrace, QP);
					const bool bSpine = TestWorld->LineTraceSingleByChannel(SpineHit, SpineLoc + FVector(200, 0, 0), SpineLoc - FVector(200, 0, 0), ECC_WeaponTrace, QP);
					UE_LOG(LogTemp, Warning, TEXT("[VerifyTrace-Pool] %s | Bodies=%d HeadLoc=%s BodyHeadLoc=%s | bHead=%d (%s) bHeadOff=%d (%s) | bSpine=%d (%s)"),
						*Arch->GetName(),
						Enemy->GetMesh()->Bodies.Num(),
						*HeadLoc.ToString(),
						*BodyHeadLoc.ToString(),
						bHead ? 1 : 0, *HeadHit.BoneName.ToString(),
						bHeadOff ? 1 : 0, *HeadOffHit.BoneName.ToString(),
						bSpine ? 1 : 0, *SpineHit.BoneName.ToString());
					if (Arch->GetName().Contains(TEXT("Sentinel")))
					{
						Enemy->PlayRangedFireFeedback();
						Enemy->GetMesh()->TickAnimation(0.1f, false);
						Enemy->GetMesh()->RefreshBoneTransforms();
						const FTransform FireHeadTM = Enemy->GetMesh()->GetBoneTransform(TEXT("head"));
						FHitResult FireHit;
						const bool bFireHead = TestWorld->LineTraceSingleByChannel(FireHit, FireHeadTM.GetLocation() + FVector(200, 0, 0), FireHeadTM.GetLocation() - FVector(200, 0, 0), ECC_WeaponTrace, QP);
						UE_LOG(LogTemp, Warning, TEXT("[VerifyTrace-Fire] Sentinel HeadLoc=%s HeadScale=%s bFireHead=%d (%s)"),
							*FireHeadTM.GetLocation().ToString(), *FireHeadTM.GetScale3D().ToString(), bFireHead ? 1 : 0, *FireHit.BoneName.ToString());
					}
					if (Pool)
					{
						Pool->ReleaseEnemy(Enemy);
						ASDSEnemyCharacter* Reused = Pool->AcquireEnemy(SpawnTM, Arch);
						if (Reused)
						{
							Reused->GetMesh()->TickAnimation(0.05f, false);
							Reused->GetMesh()->RefreshBoneTransforms();
							FHitResult ReusedHit;
							const FVector RHead = Reused->GetMesh()->GetBoneLocation(TEXT("head")) + FVector(0.f, 0.f, 10.f);
							const bool bRHead = TestWorld->LineTraceSingleByChannel(ReusedHit, RHead + FVector(200, 0, 0), RHead - FVector(200, 0, 0), ECC_WeaponTrace, QP);
							UE_LOG(LogTemp, Warning, TEXT("[VerifyTrace-Reuse] %s | bRHead=%d (%s) | CapWT=%d MeshWT=%d"),
								*Arch->GetName(), bRHead ? 1 : 0, *ReusedHit.BoneName.ToString(),
								(int32)Reused->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_WeaponTrace),
								(int32)Reused->GetMesh()->GetCollisionResponseToChannel(ECC_WeaponTrace));
							Pool->ReleaseEnemy(Reused);
						}
					}
					else
					{
						Enemy->Destroy();
					}
				}
			}
			TestWorld->DestroyWorld(false);
		}
	}
#endif
	return 0;
}
