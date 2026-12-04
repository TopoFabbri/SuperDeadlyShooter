// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSBuildPhysicsAndHitZonesCommandlet.h"

#if WITH_EDITOR
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/Skeleton.h"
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
			BodySetup->DefaultInstance.LinearDamping = 1.5f;
			BodySetup->DefaultInstance.AngularDamping = 4.0f;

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
			Constraint->DefaultInstance.ProfileInstance.bDisableCollision = true;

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
		const int32 NumBodies = PhysAsset->SkeletalBodySetups.Num();
		for (int32 a = 0; a < NumBodies; ++a)
		{
			for (int32 b = a + 1; b < NumBodies; ++b)
			{
				PhysAsset->DisableCollision(a, b);
			}
		}
		PhysAsset->UpdateBoundsBodiesArray();
		SkelMesh->SetPhysicsAsset(PhysAsset);
		SaveAssetPackage(PhysAsset);
		SaveAssetPackage(SkelMesh);

		UE_LOG(LogTemp, Log, TEXT("Rebuilt %s: %d bodies, %d constraints."),
			*PhysAsset->GetName(), PhysAsset->SkeletalBodySetups.Num(), PhysAsset->ConstraintSetup.Num());
		return PhysAsset;
	}

	static float MaxScaleDeviation(const FVector& Scale)
	{
		return FMath::Max3(
			FMath::Abs(Scale.X - 1.0f),
			FMath::Abs(Scale.Y - 1.0f),
			FMath::Abs(Scale.Z - 1.0f));
	}

	static int32 RunRigAudit()
	{
		int32 TotalFails = 0;

		const TCHAR* MeshPaths[] = {
			TEXT("/Game/Art/Characters/SK_Hero_Bob.SK_Hero_Bob"),
			TEXT("/Game/Art/Characters/SK_Enemy_Scout.SK_Enemy_Scout"),
			TEXT("/Game/Art/Characters/SK_Enemy_Heavy.SK_Enemy_Heavy"),
			TEXT("/Game/Art/Characters/SK_Enemy_Sentinel.SK_Enemy_Sentinel"),
			TEXT("/Game/Art/Characters/SK_Enemy_Bombardier.SK_Enemy_Bombardier"),
		};

		TArray<UPhysicsAsset*> UniquePhysAssets;
		for (const TCHAR* MeshPath : MeshPaths)
		{
			USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, MeshPath);
			if (!Mesh)
			{
				UE_LOG(LogTemp, Error, TEXT("[AUDIT_RIG] [FAIL] Missing SkeletalMesh: %s"), MeshPath);
				++TotalFails;
				continue;
			}

			USkeleton* Skel = Mesh->GetSkeleton();
			UPhysicsAsset* PA = Mesh->GetPhysicsAsset();
			if (PA)
			{
				UniquePhysAssets.AddUnique(PA);
			}

			const FReferenceSkeleton& RefSkel = Mesh->GetRefSkeleton();
			const TArray<FTransform>& RefPose = RefSkel.GetRefBonePose();
			const int32 NumBones = RefSkel.GetNum();
			TArray<FTransform> CompTransforms;
			CompTransforms.SetNum(NumBones);

			int32 MeshBoneFails = 0;
			float MaxDist = 0.0f;
			float MaxScaleDev = 0.0f;
			for (int32 BoneIdx = 0; BoneIdx < NumBones; ++BoneIdx)
			{
				const int32 ParentIdx = RefSkel.GetParentIndex(BoneIdx);
				CompTransforms[BoneIdx] = (ParentIdx >= 0) ? (RefPose[BoneIdx] * CompTransforms[ParentIdx]) : RefPose[BoneIdx];

				const float Dist = CompTransforms[BoneIdx].GetLocation().Size();
				const float LocalDev = MaxScaleDeviation(RefPose[BoneIdx].GetScale3D());
				const float CompDev = MaxScaleDeviation(CompTransforms[BoneIdx].GetScale3D());
				const float WorstDev = FMath::Max(LocalDev, CompDev);
				MaxDist = FMath::Max(MaxDist, Dist);
				MaxScaleDev = FMath::Max(MaxScaleDev, WorstDev);

				if (Dist > 250.0f || WorstDev > 0.01f)
				{
					++MeshBoneFails;
					++TotalFails;
					const FVector Loc = CompTransforms[BoneIdx].GetLocation();
					const FVector LS = RefPose[BoneIdx].GetScale3D();
					const FVector CS = CompTransforms[BoneIdx].GetScale3D();
					UE_LOG(LogTemp, Warning, TEXT("[AUDIT_RIG] [FAIL] Mesh=%s Bone=%s Dist=%.2f CompLoc=(%.2f,%.2f,%.2f) LocalScale=(%.3f,%.3f,%.3f) CompScale=(%.3f,%.3f,%.3f)"),
						*Mesh->GetName(), *RefSkel.GetBoneName(BoneIdx).ToString(), Dist, Loc.X, Loc.Y, Loc.Z, LS.X, LS.Y, LS.Z, CS.X, CS.Y, CS.Z);
				}
			}

			UE_LOG(LogTemp, Log, TEXT("[AUDIT_RIG] %s Mesh=%s Skel=%s PA=%s Bones=%d MaxDist=%.2f MaxScaleDev=%.3f Fails=%d"),
				MeshBoneFails > 0 ? TEXT("[FAIL]") : TEXT("[OK]"),
				*Mesh->GetName(),
				Skel ? *Skel->GetPathName() : TEXT("None"),
				PA ? *PA->GetPathName() : TEXT("None"),
				NumBones, MaxDist, MaxScaleDev, MeshBoneFails);

			if (Skel)
			{
				const FReferenceSkeleton& SkelRefSkel = Skel->GetReferenceSkeleton();
				const TArray<FTransform>& SkelRefPose = SkelRefSkel.GetRefBonePose();
				const int32 SkelNumBones = SkelRefSkel.GetNum();
				TArray<FTransform> SkelCompTMs;
				SkelCompTMs.SetNum(SkelNumBones);

				float SkelMaxDist = 0.0f;
				float SkelMaxScaleDev = 0.0f;
				for (int32 BoneIdx = 0; BoneIdx < SkelNumBones; ++BoneIdx)
				{
					const int32 ParentIdx = SkelRefSkel.GetParentIndex(BoneIdx);
					SkelCompTMs[BoneIdx] = (ParentIdx >= 0) ? (SkelRefPose[BoneIdx] * SkelCompTMs[ParentIdx]) : SkelRefPose[BoneIdx];
					SkelMaxDist = FMath::Max(SkelMaxDist, SkelCompTMs[BoneIdx].GetLocation().Size());
					const float Dev = FMath::Max(
						MaxScaleDeviation(SkelRefPose[BoneIdx].GetScale3D()),
						MaxScaleDeviation(SkelCompTMs[BoneIdx].GetScale3D()));
					SkelMaxScaleDev = FMath::Max(SkelMaxScaleDev, Dev);
				}

				const bool bSkelFail = (SkelMaxDist < 100.0f || SkelMaxDist > 250.0f || SkelMaxScaleDev > 0.01f);
				if (bSkelFail)
				{
					++TotalFails;
				}
				UE_LOG(LogTemp, Log, TEXT("[AUDIT_RIG] %s Skel=%s SkelBones=%d SkelMaxDist=%.2f SkelMaxScaleDev=%.3f"),
					bSkelFail ? TEXT("[FAIL]") : TEXT("[OK]"),
					*Skel->GetName(), SkelNumBones, SkelMaxDist, SkelMaxScaleDev);
			}
		}

		const TCHAR* AnimPaths[] = {
			TEXT("/Game/Art/Characters/Animations/A_Idle.A_Idle"),
			TEXT("/Game/Art/Characters/Animations/A_Walk.A_Walk"),
			TEXT("/Game/Art/Characters/Animations/A_Run.A_Run"),
			TEXT("/Game/Art/Characters/Animations/A_Fire_Rifle.A_Fire_Rifle"),
			TEXT("/Game/Art/Characters/Animations/A_Fire_Pistol.A_Fire_Pistol"),
			TEXT("/Game/Art/Characters/Animations/A_Melee.A_Melee"),
			TEXT("/Game/Art/Characters/Animations/A_HitReact.A_HitReact"),
			TEXT("/Game/Art/Characters/Animations/A_Death.A_Death"),
		};

		for (const TCHAR* AnimPath : AnimPaths)
		{
			UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr, AnimPath);
			if (!Anim)
			{
				UE_LOG(LogTemp, Error, TEXT("[AUDIT_RIG] [FAIL] Missing Anim: %s"), AnimPath);
				++TotalFails;
				continue;
			}

			const IAnimationDataModel* DataModel = Anim->GetDataModel();
			if (!DataModel)
			{
				UE_LOG(LogTemp, Error, TEXT("[AUDIT_RIG] [FAIL] Anim=%s missing DataModel"), *Anim->GetName());
				++TotalFails;
				continue;
			}

			TArray<FName> TrackNames;
			DataModel->GetBoneTrackNames(TrackNames);

			struct FOffendingKey
			{
				float Severity;
				FName BoneName;
				int32 KeyIdx;
				FVector Pos;
				FVector Scale;
			};
			struct FRotWarn
			{
				float Severity;
				FName BoneName;
				int32 KeyIdx;
				float JumpDeg;
				float RefDevDeg;
			};
			TArray<FOffendingKey> Offending;
			TArray<FRotWarn> RotWarns;
			float MaxPos = 0.0f;
			float MaxSDev = 0.0f;

			USkeleton* AnimSkel = Anim->GetSkeleton();
			const FReferenceSkeleton* AnimRefSkel = AnimSkel ? &AnimSkel->GetReferenceSkeleton() : nullptr;

			TArray<FTransform> Transforms;
			for (const FName& BoneName : TrackNames)
			{
				Transforms.Reset();
				DataModel->GetBoneTrackTransforms(BoneName, Transforms);
				const int32 RefBoneIdx = AnimRefSkel ? AnimRefSkel->FindBoneIndex(BoneName) : INDEX_NONE;
				const FQuat RestRot = (AnimRefSkel && RefBoneIdx != INDEX_NONE) ? AnimRefSkel->GetRefBonePose()[RefBoneIdx].GetRotation() : FQuat::Identity;

				for (int32 KeyIdx = 0; KeyIdx < Transforms.Num(); ++KeyIdx)
				{
					const FVector Pos = Transforms[KeyIdx].GetLocation();
					const FVector Scale = Transforms[KeyIdx].GetScale3D();
					const float PosMag = Pos.Size();
					const float SDev = MaxScaleDeviation(Scale);
					MaxPos = FMath::Max(MaxPos, PosMag);
					MaxSDev = FMath::Max(MaxSDev, SDev);
					if (PosMag > 150.0f || SDev > 0.05f)
					{
						Offending.Add({ FMath::Max(PosMag / 150.0f, SDev / 0.05f), BoneName, KeyIdx, Pos, Scale });
					}

					const FQuat Rot = Transforms[KeyIdx].GetRotation();
					const float JumpDeg = (KeyIdx > 0) ? FMath::RadiansToDegrees(Rot.AngularDistance(Transforms[KeyIdx - 1].GetRotation())) : 0.0f;
					const float RefDevDeg = FMath::RadiansToDegrees(Rot.AngularDistance(RestRot));
					if (JumpDeg > 60.0f || RefDevDeg > 140.0f)
					{
						RotWarns.Add({ FMath::Max(JumpDeg / 60.0f, RefDevDeg / 140.0f), BoneName, KeyIdx, JumpDeg, RefDevDeg });
					}
				}
			}

			Offending.Sort([](const FOffendingKey& A, const FOffendingKey& B) { return A.Severity > B.Severity; });
			RotWarns.Sort([](const FRotWarn& A, const FRotWarn& B) { return A.Severity > B.Severity; });
			if (Offending.Num() > 0)
			{
				++TotalFails;
			}

			UE_LOG(LogTemp, Log, TEXT("[AUDIT_RIG] %s Anim=%s Skel=%s Tracks=%d MaxPos=%.2f MaxScaleDev=%.3f BadKeys=%d RotWarns=%d"),
				Offending.Num() > 0 ? TEXT("[FAIL]") : TEXT("[OK]"),
				*Anim->GetName(),
				Anim->GetSkeleton() ? *Anim->GetSkeleton()->GetPathName() : TEXT("None"),
				TrackNames.Num(), MaxPos, MaxSDev, Offending.Num(), RotWarns.Num());

			const int32 LogCount = FMath::Min(5, Offending.Num());
			for (int32 i = 0; i < LogCount; ++i)
			{
				const FOffendingKey& K = Offending[i];
				UE_LOG(LogTemp, Warning, TEXT("[AUDIT_RIG]   Anim=%s Bone=%s Key=%d Pos=(%.2f,%.2f,%.2f) Scale=(%.3f,%.3f,%.3f)"),
					*Anim->GetName(), *K.BoneName.ToString(), K.KeyIdx,
					K.Pos.X, K.Pos.Y, K.Pos.Z, K.Scale.X, K.Scale.Y, K.Scale.Z);
			}

			const int32 RotLogCount = FMath::Min(5, RotWarns.Num());
			for (int32 i = 0; i < RotLogCount; ++i)
			{
				const FRotWarn& R = RotWarns[i];
				UE_LOG(LogTemp, Warning, TEXT("[AUDIT_RIG] [ROT_WARN] Anim=%s Bone=%s Key=%d JumpDeg=%.1f RefDevDeg=%.1f"),
					*Anim->GetName(), *R.BoneName.ToString(), R.KeyIdx, R.JumpDeg, R.RefDevDeg);
			}
		}

		for (UPhysicsAsset* PA : UniquePhysAssets)
		{
			if (!PA)
			{
				continue;
			}
			int32 PAFails = 0;
			for (const USkeletalBodySetup* BS : PA->SkeletalBodySetups)
			{
				if (!BS)
				{
					continue;
				}
				const FString BoneStr = BS->BoneName.ToString();
				for (int32 i = 0; i < BS->AggGeom.SphereElems.Num(); ++i)
				{
					const FKSphereElem& Sp = BS->AggGeom.SphereElems[i];
					if (Sp.Radius > 100.0f || Sp.Radius < 0.5f || Sp.Center.Size() > 100.0f)
					{
						++PAFails;
						++TotalFails;
						UE_LOG(LogTemp, Warning, TEXT("[AUDIT_RIG] [FAIL] PA=%s Bone=%s Sphere[%d] R=%.2f Center=(%.2f,%.2f,%.2f)"),
							*PA->GetName(), *BoneStr, i, Sp.Radius, Sp.Center.X, Sp.Center.Y, Sp.Center.Z);
					}
				}
				for (int32 i = 0; i < BS->AggGeom.BoxElems.Num(); ++i)
				{
					const FKBoxElem& Bx = BS->AggGeom.BoxElems[i];
					const float MaxDim = FMath::Max3(Bx.X, Bx.Y, Bx.Z);
					const float MinDim = FMath::Min3(Bx.X, Bx.Y, Bx.Z);
					if (MaxDim > 100.0f || MinDim < 0.5f || Bx.Center.Size() > 100.0f)
					{
						++PAFails;
						++TotalFails;
						UE_LOG(LogTemp, Warning, TEXT("[AUDIT_RIG] [FAIL] PA=%s Bone=%s Box[%d] XYZ=(%.2f,%.2f,%.2f) Center=(%.2f,%.2f,%.2f)"),
							*PA->GetName(), *BoneStr, i, Bx.X, Bx.Y, Bx.Z, Bx.Center.X, Bx.Center.Y, Bx.Center.Z);
					}
				}
				for (int32 i = 0; i < BS->AggGeom.SphylElems.Num(); ++i)
				{
					const FKSphylElem& Cap = BS->AggGeom.SphylElems[i];
					if (Cap.Radius > 100.0f || Cap.Length > 100.0f || Cap.Radius < 0.5f || Cap.Length < 0.5f || Cap.Center.Size() > 100.0f)
					{
						++PAFails;
						++TotalFails;
						UE_LOG(LogTemp, Warning, TEXT("[AUDIT_RIG] [FAIL] PA=%s Bone=%s Capsule[%d] R=%.2f L=%.2f Center=(%.2f,%.2f,%.2f)"),
							*PA->GetName(), *BoneStr, i, Cap.Radius, Cap.Length, Cap.Center.X, Cap.Center.Y, Cap.Center.Z);
					}
				}
			}
			UE_LOG(LogTemp, Log, TEXT("[AUDIT_RIG] %s PA=%s Bodies=%d Constraints=%d Fails=%d"),
				PAFails > 0 ? TEXT("[FAIL]") : TEXT("[OK]"),
				*PA->GetName(), PA->SkeletalBodySetups.Num(), PA->ConstraintSetup.Num(), PAFails);
		}

		UE_LOG(LogTemp, Log, TEXT("[AUDIT_RIG] SUMMARY: TotalFails=%d"), TotalFails);
		return TotalFails;
	}

	static void RunFixAnimsAndSkeletons()
	{
		const TCHAR* MeshPaths[] = {
			TEXT("/Game/Art/Characters/SK_Hero_Bob.SK_Hero_Bob"),
			TEXT("/Game/Art/Characters/SK_Enemy_Scout.SK_Enemy_Scout"),
			TEXT("/Game/Art/Characters/SK_Enemy_Heavy.SK_Enemy_Heavy"),
			TEXT("/Game/Art/Characters/SK_Enemy_Sentinel.SK_Enemy_Sentinel"),
			TEXT("/Game/Art/Characters/SK_Enemy_Bombardier.SK_Enemy_Bombardier"),
		};

		for (const TCHAR* MeshPath : MeshPaths)
		{
			USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, MeshPath);
			USkeleton* Skel = Mesh ? Mesh->GetSkeleton() : nullptr;
			if (!Mesh || !Skel)
			{
				UE_LOG(LogTemp, Error, TEXT("[FIX_ANIMS] Missing Mesh or Skeleton: %s"), MeshPath);
				continue;
			}
			Skel->UpdateReferencePoseFromMesh(Mesh);

			const FReferenceSkeleton& RefSkel = Skel->GetReferenceSkeleton();
			const int32 NumBones = RefSkel.GetNum();
			for (int32 BoneIdx = 0; BoneIdx < NumBones; ++BoneIdx)
			{
				const FName BoneName = RefSkel.GetBoneName(BoneIdx);
				EBoneTranslationRetargetingMode::Type Mode = EBoneTranslationRetargetingMode::Skeleton;
				if (BoneName == TEXT("root"))
				{
					Mode = EBoneTranslationRetargetingMode::Animation;
				}
				else if (BoneName == TEXT("pelvis"))
				{
					Mode = EBoneTranslationRetargetingMode::AnimationScaled;
				}
				Skel->SetBoneTranslationRetargetingMode(BoneIdx, Mode, false);
			}
			Skel->MarkPackageDirty();
			SaveAssetPackage(Skel);
			UE_LOG(LogTemp, Log, TEXT("[FIX_ANIMS] Updated RefPose + retargeting & saved Skeleton: %s (%d bones)"), *Skel->GetName(), NumBones);
		}

		const TCHAR* AnimPaths[] = {
			TEXT("/Game/Art/Characters/Animations/A_Idle.A_Idle"),
			TEXT("/Game/Art/Characters/Animations/A_Walk.A_Walk"),
			TEXT("/Game/Art/Characters/Animations/A_Run.A_Run"),
			TEXT("/Game/Art/Characters/Animations/A_Fire_Rifle.A_Fire_Rifle"),
			TEXT("/Game/Art/Characters/Animations/A_Fire_Pistol.A_Fire_Pistol"),
			TEXT("/Game/Art/Characters/Animations/A_Melee.A_Melee"),
			TEXT("/Game/Art/Characters/Animations/A_HitReact.A_HitReact"),
			TEXT("/Game/Art/Characters/Animations/A_Death.A_Death"),
		};

		for (const TCHAR* AnimPath : AnimPaths)
		{
			UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr, AnimPath);
			if (!Anim)
			{
				UE_LOG(LogTemp, Error, TEXT("[FIX_ANIMS] Missing Anim: %s"), AnimPath);
				continue;
			}
			USkeleton* Skel = Anim->GetSkeleton();
			const IAnimationDataModel* DataModel = Anim->GetDataModel();
			if (!Skel || !DataModel)
			{
				UE_LOG(LogTemp, Error, TEXT("[FIX_ANIMS] Missing Skeleton/DataModel on %s"), *Anim->GetName());
				continue;
			}

			const FReferenceSkeleton& RefSkel = Skel->GetReferenceSkeleton();
			const TArray<FTransform>& RefPose = RefSkel.GetRefBonePose();
			TArray<FName> TrackNames;
			DataModel->GetBoneTrackNames(TrackNames);

			IAnimationDataController& Controller = Anim->GetController();
			Controller.OpenBracket(FText::FromString(TEXT("FixAnims")), false);

			TArray<FTransform> Transforms;
			TArray<FVector> PosKeys;
			TArray<FQuat> RotKeys;
			TArray<FVector> ScaleKeys;

			for (const FName& BoneName : TrackNames)
			{
				Transforms.Reset();
				DataModel->GetBoneTrackTransforms(BoneName, Transforms);
				const int32 NumKeys = Transforms.Num();
				if (NumKeys <= 0)
				{
					continue;
				}

				const int32 BoneIdx = RefSkel.FindBoneIndex(BoneName);
				const FVector RestPos = (BoneIdx != INDEX_NONE) ? RefPose[BoneIdx].GetLocation() : FVector::ZeroVector;
				const FQuat RestRot = (BoneIdx != INDEX_NONE) ? RefPose[BoneIdx].GetRotation() : FQuat::Identity;
				const bool bIsRootOrPelvis = (BoneName == TEXT("root") || BoneName == TEXT("pelvis"));

				bool bApplyRotFix = false;
				FQuat RotCorrection = FQuat::Identity;
				if (!bIsRootOrPelvis)
				{
					const float Frame0DevDeg = FMath::RadiansToDegrees(Transforms[0].GetRotation().AngularDistance(RestRot));
					if (Frame0DevDeg > 135.0f)
					{
						bApplyRotFix = true;
						RotCorrection = (RestRot * Transforms[0].GetRotation().Inverse()).GetNormalized();
						UE_LOG(LogTemp, Log, TEXT("[FIX_ANIMS] Aligned 180-deg bone: Anim=%s Bone=%s OrigFrame0Dev=%.1f"),
							*Anim->GetName(), *BoneName.ToString(), Frame0DevDeg);
					}
				}

				PosKeys.SetNumUninitialized(NumKeys);
				RotKeys.SetNumUninitialized(NumKeys);
				ScaleKeys.SetNumUninitialized(NumKeys);

				for (int32 k = 0; k < NumKeys; ++k)
				{
					RotKeys[k] = bApplyRotFix
						? (RotCorrection * Transforms[k].GetRotation()).GetNormalized()
						: Transforms[k].GetRotation();
					ScaleKeys[k] = FVector::OneVector;
					if (!bIsRootOrPelvis)
					{
						PosKeys[k] = RestPos;
					}
					else
					{
						const FVector OrigPos = Transforms[k].GetLocation();
						PosKeys[k] = (OrigPos.Size() <= 150.0f) ? OrigPos : RestPos;
					}
				}

				Controller.SetBoneTrackKeys(BoneName, PosKeys, RotKeys, ScaleKeys, false);
			}

			Controller.CloseBracket(false);
			Anim->MarkPackageDirty();
			SaveAssetPackage(Anim);
			UE_LOG(LogTemp, Log, TEXT("[FIX_ANIMS] Fixed & saved Anim: %s (%d tracks)"), *Anim->GetName(), TrackNames.Num());
		}
	}

	static void RunRebuildSymmetricAnims()
	{
		const TCHAR* MeshPaths[] = {
			TEXT("/Game/Art/Characters/SK_Hero_Bob.SK_Hero_Bob"),
			TEXT("/Game/Art/Characters/SK_Enemy_Scout.SK_Enemy_Scout"),
			TEXT("/Game/Art/Characters/SK_Enemy_Heavy.SK_Enemy_Heavy"),
			TEXT("/Game/Art/Characters/SK_Enemy_Sentinel.SK_Enemy_Sentinel"),
			TEXT("/Game/Art/Characters/SK_Enemy_Bombardier.SK_Enemy_Bombardier"),
		};

		for (const TCHAR* MeshPath : MeshPaths)
		{
			USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, MeshPath);
			USkeleton* Skel = Mesh ? Mesh->GetSkeleton() : nullptr;
			if (!Mesh || !Skel)
			{
				continue;
			}
			Skel->UpdateReferencePoseFromMesh(Mesh);

			const FReferenceSkeleton& RefSkel = Skel->GetReferenceSkeleton();
			for (int32 BoneIdx = 0; BoneIdx < RefSkel.GetNum(); ++BoneIdx)
			{
				const FName BoneName = RefSkel.GetBoneName(BoneIdx);
				EBoneTranslationRetargetingMode::Type Mode = EBoneTranslationRetargetingMode::Skeleton;
				if (BoneName == TEXT("root"))
				{
					Mode = EBoneTranslationRetargetingMode::Animation;
				}
				else if (BoneName == TEXT("pelvis"))
				{
					Mode = EBoneTranslationRetargetingMode::AnimationScaled;
				}
				Skel->SetBoneTranslationRetargetingMode(BoneIdx, Mode, false);
			}
			Skel->MarkPackageDirty();
			SaveAssetPackage(Skel);
		}

		USkeleton* BaseSkel = LoadObject<USkeleton>(nullptr, TEXT("/Game/Art/Characters/SK_Hero_Bob_Skeleton.SK_Hero_Bob_Skeleton"));
		if (!BaseSkel)
		{
			UE_LOG(LogTemp, Error, TEXT("[REBUILD_ANIMS] Failed to load SK_Hero_Bob_Skeleton"));
			return;
		}

		const FReferenceSkeleton& RefSkel = BaseSkel->GetReferenceSkeleton();
		const TArray<FTransform>& RefPose = RefSkel.GetRefBonePose();
		const int32 NumBones = RefSkel.GetNum();
		TArray<FTransform> CompRef;
		CompRef.SetNum(NumBones);
		for (int32 i = 0; i < NumBones; ++i)
		{
			const int32 ParentIdx = RefSkel.GetParentIndex(i);
			CompRef[i] = (ParentIdx >= 0) ? (RefPose[i] * CompRef[ParentIdx]) : RefPose[i];
		}

		auto GetCompLoc = [&](FName Name, const FVector& Fallback) -> FVector
		{
			const int32 Idx = RefSkel.FindBoneIndex(Name);
			return (Idx != INDEX_NONE) ? CompRef[Idx].GetLocation() : Fallback;
		};

		const FVector UpAxis = FVector::UpVector;
		FVector RightAxis = (GetCompLoc(TEXT("upperarm_r"), FVector(20, 0, 140)) - GetCompLoc(TEXT("upperarm_l"), FVector(-20, 0, 140)));
		RightAxis.Z = 0.0f;
		RightAxis = RightAxis.GetSafeNormal();
		if (RightAxis.IsNearlyZero())
		{
			RightAxis = FVector::RightVector;
		}
		const FVector FwdAxis = FVector::CrossProduct(RightAxis, UpAxis).GetSafeNormal();

		const FVector ArmDirL = (GetCompLoc(TEXT("hand_l"), GetCompLoc(TEXT("upperarm_l"), FVector(-20, 0, 140)) - RightAxis * 30.f)
			- GetCompLoc(TEXT("upperarm_l"), FVector(-20, 0, 140))).GetSafeNormal();
		const FVector ArmDirR = (GetCompLoc(TEXT("hand_r"), GetCompLoc(TEXT("upperarm_r"), FVector(20, 0, 140)) + RightAxis * 30.f)
			- GetCompLoc(TEXT("upperarm_r"), FVector(20, 0, 140))).GetSafeNormal();

		const float LowerSignL = (FQuat(FwdAxis, +0.1f).RotateVector(ArmDirL).Z < ArmDirL.Z) ? +1.0f : -1.0f;
		const float LowerSignR = (FQuat(FwdAxis, +0.1f).RotateVector(ArmDirR).Z < ArmDirR.Z) ? +1.0f : -1.0f;
		const float SwingFwdSign = ((FQuat(RightAxis, +0.1f).RotateVector(-UpAxis) | FwdAxis) > 0.0f) ? +1.0f : -1.0f;
		const float LeanFwdSign = -SwingFwdSign;

		const float CurDropDegL = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(-ArmDirL.Z, -1.0f, 1.0f)));
		const float CurDropDegR = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(-ArmDirR.Z, -1.0f, 1.0f)));

		UE_LOG(LogTemp, Log, TEXT("[REBUILD_ANIMS] Axes Right=(%.2f,%.2f,%.2f) Fwd=(%.2f,%.2f,%.2f) Signs LowerL=%.0f LowerR=%.0f SwingFwd=%.0f CurDrop=(%.1f,%.1f)"),
			RightAxis.X, RightAxis.Y, RightAxis.Z, FwdAxis.X, FwdAxis.Y, FwdAxis.Z,
			LowerSignL, LowerSignR, SwingFwdSign, CurDropDegL, CurDropDegR);

		const TCHAR* AnimPaths[] = {
			TEXT("/Game/Art/Characters/Animations/A_Idle.A_Idle"),
			TEXT("/Game/Art/Characters/Animations/A_Walk.A_Walk"),
			TEXT("/Game/Art/Characters/Animations/A_Run.A_Run"),
			TEXT("/Game/Art/Characters/Animations/A_Fire_Rifle.A_Fire_Rifle"),
			TEXT("/Game/Art/Characters/Animations/A_Fire_Pistol.A_Fire_Pistol"),
			TEXT("/Game/Art/Characters/Animations/A_Melee.A_Melee"),
			TEXT("/Game/Art/Characters/Animations/A_HitReact.A_HitReact"),
			TEXT("/Game/Art/Characters/Animations/A_Death.A_Death"),
		};

		for (const TCHAR* AnimPath : AnimPaths)
		{
			UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr, AnimPath);
			if (!Anim || !Anim->GetDataModel())
			{
				continue;
			}
			const FString AnimName = Anim->GetName();
			const IAnimationDataModel* DataModel = Anim->GetDataModel();
			const int32 NumKeys = DataModel->GetNumberOfKeys();
			if (NumKeys <= 0)
			{
				continue;
			}

			TArray<FName> TrackNames;
			DataModel->GetBoneTrackNames(TrackNames);

			IAnimationDataController& Controller = Anim->GetController();
			Controller.OpenBracket(FText::FromString(TEXT("RebuildAnims")), false);

			TArray<TArray<FVector>> AllPosKeys;
			TArray<TArray<FQuat>> AllRotKeys;
			TArray<TArray<FVector>> AllScaleKeys;
			AllPosKeys.SetNum(NumBones);
			AllRotKeys.SetNum(NumBones);
			AllScaleKeys.SetNum(NumBones);
			for (int32 b = 0; b < NumBones; ++b)
			{
				AllPosKeys[b].Init(RefPose[b].GetLocation(), NumKeys);
				AllRotKeys[b].Init(RefPose[b].GetRotation(), NumKeys);
				AllScaleKeys[b].Init(FVector::OneVector, NumKeys);
			}

			for (int32 k = 0; k < NumKeys; ++k)
			{
				const float t = (NumKeys > 1) ? (static_cast<float>(k) / static_cast<float>(NumKeys - 1)) : 0.0f;
				const float Cycle = FMath::Sin(2.0f * PI * t);

				float PelvisPitchDeg = 0.0f;
				float PelvisZOffset = 0.0f;
				float Spine1PitchDeg = 0.0f;
				float Spine2PitchDeg = 0.0f;
				float HeadPitchDeg = 0.0f;
				float ArmTargetDropL = 55.0f;
				float ArmTargetDropR = 55.0f;
				float ArmSwingL = 0.0f;
				float ArmSwingR = 0.0f;
				float ElbowBendL = 20.0f;
				float ElbowBendR = 20.0f;
				float ThighSwingL = 0.0f;
				float ThighSwingR = 0.0f;
				float KneeBendL = 0.0f;
				float KneeBendR = 0.0f;

				if (AnimName == TEXT("A_Idle"))
				{
					Spine1PitchDeg = 2.0f * Cycle;
					PelvisZOffset = 1.0f * Cycle;
				}
				else if (AnimName == TEXT("A_Walk"))
				{
					ArmTargetDropL = 60.0f;
					ArmTargetDropR = 60.0f;
					ThighSwingL = 25.0f * Cycle;
					ThighSwingR = -25.0f * Cycle;
					KneeBendL = 30.0f * FMath::Max(0.0f, -Cycle);
					KneeBendR = 30.0f * FMath::Max(0.0f, Cycle);
					ArmSwingL = -20.0f * Cycle;
					ArmSwingR = 20.0f * Cycle;
					ElbowBendL = 25.0f;
					ElbowBendR = 25.0f;
					PelvisZOffset = 2.5f * FMath::Abs(FMath::Cos(2.0f * PI * t));
				}
				else if (AnimName == TEXT("A_Run"))
				{
					Spine1PitchDeg = 12.0f;
					ArmTargetDropL = 55.0f;
					ArmTargetDropR = 55.0f;
					ThighSwingL = 42.0f * Cycle;
					ThighSwingR = -42.0f * Cycle;
					KneeBendL = 55.0f * FMath::Max(0.0f, -Cycle);
					KneeBendR = 55.0f * FMath::Max(0.0f, Cycle);
					ArmSwingL = -38.0f * Cycle;
					ArmSwingR = 38.0f * Cycle;
					ElbowBendL = 55.0f;
					ElbowBendR = 55.0f;
					PelvisZOffset = 4.0f * FMath::Abs(FMath::Cos(2.0f * PI * t));
				}
				else if (AnimName == TEXT("A_Fire_Rifle"))
				{
					const float Recoil = FMath::Exp(-FMath::Square((t - 0.2f) / 0.12f));
					ArmTargetDropL = 50.0f;
					ArmTargetDropR = 50.0f;
					ArmSwingL = 65.0f;
					ArmSwingR = 65.0f - 10.0f * Recoil;
					ElbowBendL = 30.0f;
					ElbowBendR = 30.0f;
					Spine2PitchDeg = -6.0f * Recoil;
				}
				else if (AnimName == TEXT("A_Fire_Pistol"))
				{
					const float Recoil = FMath::Exp(-FMath::Square((t - 0.2f) / 0.12f));
					ArmTargetDropL = 60.0f;
					ArmTargetDropR = 50.0f;
					ArmSwingL = 10.0f;
					ArmSwingR = 75.0f - 12.0f * Recoil;
					ElbowBendL = 30.0f;
					ElbowBendR = 15.0f;
				}
				else if (AnimName == TEXT("A_Melee"))
				{
					ArmTargetDropL = 55.0f;
					ArmTargetDropR = 45.0f;
					ElbowBendL = 35.0f;
					ElbowBendR = 35.0f;
					if (t < 0.35f)
					{
						ArmSwingR = FMath::Lerp(10.0f, -35.0f, t / 0.35f);
					}
					else if (t <= 0.55f)
					{
						ArmSwingR = FMath::Lerp(-35.0f, 85.0f, (t - 0.35f) / 0.20f);
					}
					else
					{
						ArmSwingR = FMath::Lerp(85.0f, 10.0f, (t - 0.55f) / 0.45f);
					}
					Spine2PitchDeg = 10.0f * FMath::Exp(-FMath::Square((t - 0.50f) / 0.18f));
				}
				else if (AnimName == TEXT("A_HitReact"))
				{
					const float Flinch = FMath::Exp(-FMath::Square((t - 0.3f) / 0.18f));
					Spine1PitchDeg = -15.0f * Flinch;
					HeadPitchDeg = -10.0f * Flinch;
					ArmTargetDropL = 55.0f;
					ArmTargetDropR = 55.0f;
				}
				else if (AnimName == TEXT("A_Death"))
				{
					const float Alpha = FMath::SmoothStep(0.0f, 0.85f, t);
					PelvisPitchDeg = -85.0f * Alpha;
					const int32 PelvisIdx = RefSkel.FindBoneIndex(TEXT("pelvis"));
					const float StartZ = (PelvisIdx != INDEX_NONE) ? RefPose[PelvisIdx].GetLocation().Z : 90.0f;
					PelvisZOffset = (15.0f - StartZ) * Alpha;
					ArmTargetDropL = 45.0f;
					ArmTargetDropR = 45.0f;
				}

				TArray<FQuat> CompNew;
				TArray<FQuat> DeltaWorld;
				CompNew.SetNum(NumBones);
				DeltaWorld.Init(FQuat::Identity, NumBones);

				for (int32 b = 0; b < NumBones; ++b)
				{
					const FName BName = RefSkel.GetBoneName(b);
					const int32 ParentIdx = RefSkel.GetParentIndex(b);
					const FQuat ParentNewComp = (ParentIdx >= 0) ? CompNew[ParentIdx] : FQuat::Identity;
					const FQuat ParentDelta = (ParentIdx >= 0) ? DeltaWorld[ParentIdx] : FQuat::Identity;

					FQuat LocalDelta = FQuat::Identity;
					if (BName == TEXT("pelvis"))
					{
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(LeanFwdSign * PelvisPitchDeg));
						AllPosKeys[b][k] = RefPose[b].GetLocation() + FVector(0.0f, 0.0f, PelvisZOffset);
					}
					else if (BName == TEXT("spine_01"))
					{
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(LeanFwdSign * Spine1PitchDeg));
					}
					else if (BName == TEXT("spine_02") || BName == TEXT("spine_03"))
					{
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(LeanFwdSign * Spine2PitchDeg * 0.5f));
					}
					else if (BName == TEXT("head"))
					{
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(LeanFwdSign * HeadPitchDeg));
					}
					else if (BName == TEXT("upperarm_l"))
					{
						const float DropDeg = FMath::Max(0.0f, ArmTargetDropL - CurDropDegL);
						const FQuat LowerQ(FwdAxis, FMath::DegreesToRadians(LowerSignL * DropDeg));
						const FQuat SwingQ(RightAxis, FMath::DegreesToRadians(SwingFwdSign * ArmSwingL));
						LocalDelta = SwingQ * LowerQ;
					}
					else if (BName == TEXT("upperarm_r"))
					{
						const float DropDeg = FMath::Max(0.0f, ArmTargetDropR - CurDropDegR);
						const FQuat LowerQ(FwdAxis, FMath::DegreesToRadians(LowerSignR * DropDeg));
						const FQuat SwingQ(RightAxis, FMath::DegreesToRadians(SwingFwdSign * ArmSwingR));
						LocalDelta = SwingQ * LowerQ;
					}
					else if (BName == TEXT("lowerarm_l") || BName == TEXT("lowerarm_r"))
					{
						const FVector& BaseArmDir = (BName == TEXT("lowerarm_l")) ? ArmDirL : ArmDirR;
						const float BendDeg = (BName == TEXT("lowerarm_l")) ? ElbowBendL : ElbowBendR;
						const FVector CurDir = ParentDelta.RotateVector(BaseArmDir).GetSafeNormal();
						FVector HingeAxis = FVector::CrossProduct(CurDir, FwdAxis).GetSafeNormal();
						if (HingeAxis.IsNearlyZero())
						{
							HingeAxis = RightAxis;
						}
						const float Sign = ((FQuat(HingeAxis, +0.1f).RotateVector(CurDir) | FwdAxis) > (CurDir | FwdAxis)) ? +1.0f : -1.0f;
						LocalDelta = FQuat(HingeAxis, FMath::DegreesToRadians(Sign * BendDeg));
					}
					else if (BName == TEXT("thigh_l"))
					{
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(SwingFwdSign * ThighSwingL));
					}
					else if (BName == TEXT("thigh_r"))
					{
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(SwingFwdSign * ThighSwingR));
					}
					else if (BName == TEXT("calf_l") || BName == TEXT("calf_r"))
					{
						const float BendDeg = (BName == TEXT("calf_l")) ? KneeBendL : KneeBendR;
						const FVector CurDir = ParentDelta.RotateVector(-UpAxis).GetSafeNormal();
						const float Sign = ((FQuat(RightAxis, +0.1f).RotateVector(CurDir) | -FwdAxis) > (CurDir | -FwdAxis)) ? +1.0f : -1.0f;
						LocalDelta = FQuat(RightAxis, FMath::DegreesToRadians(Sign * BendDeg));
					}

					DeltaWorld[b] = (LocalDelta * ParentDelta).GetNormalized();
					CompNew[b] = (DeltaWorld[b] * CompRef[b].GetRotation()).GetNormalized();
					AllRotKeys[b][k] = (ParentNewComp.Inverse() * CompNew[b]).GetNormalized();
				}
			}

			for (const FName& TrackName : TrackNames)
			{
				const int32 b = RefSkel.FindBoneIndex(TrackName);
				if (b != INDEX_NONE)
				{
					Controller.SetBoneTrackKeys(TrackName, AllPosKeys[b], AllRotKeys[b], AllScaleKeys[b], false);
				}
			}

			Controller.CloseBracket(false);
			Anim->MarkPackageDirty();
			SaveAssetPackage(Anim);
			UE_LOG(LogTemp, Log, TEXT("[REBUILD_ANIMS] Rebuilt & saved Anim: %s (%d keys, %d tracks)"), *AnimName, NumKeys, TrackNames.Num());
		}
	}
}
#endif

int32 USDSBuildPhysicsAndHitZonesCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const bool bRebuildAnims = FParse::Param(*Params, TEXT("RebuildAnims"));
	if (bRebuildAnims)
	{
		RunRebuildSymmetricAnims();
		RunRigAudit();
		return 0;
	}
	const bool bFixAnims = FParse::Param(*Params, TEXT("FixAnims"));
	if (bFixAnims)
	{
		RunFixAnimsAndSkeletons();
		RunRigAudit();
		return 0;
	}
	const bool bAuditRig = FParse::Param(*Params, TEXT("AuditRig"));
	if (bAuditRig)
	{
		RunRigAudit();
		return 0;
	}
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
