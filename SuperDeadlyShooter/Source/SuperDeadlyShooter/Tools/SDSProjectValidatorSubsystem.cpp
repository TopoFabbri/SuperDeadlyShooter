#include "Tools/SDSProjectValidatorSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Core/SDSDeveloperSettings.h"
#include "Engine/DataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "PhysicsEngine/BodySetup.h"
#include "Player/SDSPlayerCharacter.h"
#include "Player/SDSPlayerController.h"
#include "SuperDeadlyShooterGameModeBase.h"

FSDSProjectAuditReport USDSProjectValidatorSubsystem::RunProjectAudit(UWorld* OptionalWorld)
{
	FSDSProjectAuditReport Report;

	CheckCoreScopeClasses(Report);
	CheckMapsAndFolders(Report);
	CheckStaticMeshColliders(Report, OptionalWorld);
	CheckDataAssets(Report);

	Report.TotalChecks = Report.PassedItems.Num() + Report.FailedItems.Num();
	Report.PassedChecks = Report.PassedItems.Num();
	Report.bAllPassed = (Report.FailedItems.Num() == 0 && Report.TotalChecks > 0);

	const int32 PassPct = Report.TotalChecks > 0
		? FMath::RoundToInt((static_cast<float>(Report.PassedChecks) / static_cast<float>(Report.TotalChecks)) * 100.0f)
		: 0;

	Report.SummaryText = FString::Printf(
		TEXT("Rubric Audit: %d%% %s (%d/%d)"),
		PassPct,
		Report.bAllPassed ? TEXT("PASS") : TEXT("FAIL"),
		Report.PassedChecks,
		Report.TotalChecks);

	LastReport = Report;
	return LastReport;
}

void USDSProjectValidatorSubsystem::CheckCoreScopeClasses(FSDSProjectAuditReport& OutReport) const
{
	if (ASuperDeadlyShooterGameModeBase::StaticClass() != nullptr)
	{
		OutReport.PassedItems.Add(TEXT("Core: ASuperDeadlyShooterGameModeBase"));
	}
	else
	{
		OutReport.FailedItems.Add(TEXT("Core: ASuperDeadlyShooterGameModeBase missing"));
	}

	if (ASDSPlayerCharacter::StaticClass() != nullptr && ASDSPlayerController::StaticClass() != nullptr)
	{
		OutReport.PassedItems.Add(TEXT("Core: PlayerCharacter & PlayerController"));
	}
	else
	{
		OutReport.FailedItems.Add(TEXT("Core: PlayerCharacter or PlayerController missing"));
	}

	if (USDSDeveloperSettings::Get() != nullptr)
	{
		OutReport.PassedItems.Add(TEXT("Core: USDSDeveloperSettings"));
	}
	else
	{
		OutReport.FailedItems.Add(TEXT("Core: USDSDeveloperSettings missing"));
	}
}

void USDSProjectValidatorSubsystem::CheckMapsAndFolders(FSDSProjectAuditReport& OutReport) const
{
	const FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	const IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> MapAssets;
	FARFilter Filter;
	Filter.PackagePaths.Add(FName(TEXT("/Game")));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UWorld::StaticClass()->GetClassPathName());
	AssetRegistry.GetAssets(Filter, MapAssets);

	if (MapAssets.Num() > 0)
	{
		OutReport.PassedItems.Add(FString::Printf(TEXT("Maps: %d level(s) found under /Game/"), MapAssets.Num()));
	}
	else
	{
		OutReport.FailedItems.Add(TEXT("Maps: No levels found under /Game/"));
	}
}

void USDSProjectValidatorSubsystem::CheckStaticMeshColliders(FSDSProjectAuditReport& OutReport, UWorld* OptionalWorld) const
{
	const FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	const IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> MeshAssets;
	FARFilter Filter;
	Filter.PackagePaths.Add(FName(TEXT("/Game")));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());
	AssetRegistry.GetAssets(Filter, MeshAssets);

	int32 MissingColliderCount = 0;
	for (const FAssetData& AssetData : MeshAssets)
	{
		if (const UStaticMesh* Mesh = Cast<UStaticMesh>(AssetData.GetAsset()))
		{
			const UBodySetup* BodySetup = Mesh->GetBodySetup();
			const bool bHasSimple = BodySetup && (BodySetup->AggGeom.GetElementCount() > 0);
			const bool bHasComplex = BodySetup && (BodySetup->CollisionTraceFlag == CTF_UseComplexAsSimple);
			if (!bHasSimple && !bHasComplex)
			{
				++MissingColliderCount;
				OutReport.FailedItems.Add(FString::Printf(TEXT("MeshCollider: %s has no collision"), *AssetData.AssetName.ToString()));
			}
		}
	}

	if (MissingColliderCount == 0)
	{
		OutReport.PassedItems.Add(FString::Printf(TEXT("MeshColliders: %d /Game/ static meshes OK"), MeshAssets.Num()));
	}

	if (OptionalWorld)
	{
		int32 WorldMissingCount = 0;
		int32 CheckedWorldActors = 0;
		for (TActorIterator<AStaticMeshActor> It(OptionalWorld); It; ++It)
		{
			const AStaticMeshActor* MeshActor = *It;
			if (!MeshActor)
			{
				continue;
			}
			const UStaticMeshComponent* MeshComp = MeshActor->GetStaticMeshComponent();
			if (!MeshComp || MeshComp->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
			{
				continue;
			}
			++CheckedWorldActors;
			const UStaticMesh* Mesh = MeshComp->GetStaticMesh();
			const UBodySetup* BodySetup = Mesh ? Mesh->GetBodySetup() : nullptr;
			const bool bHasSimple = BodySetup && (BodySetup->AggGeom.GetElementCount() > 0);
			const bool bHasComplex = BodySetup && (BodySetup->CollisionTraceFlag == CTF_UseComplexAsSimple);
			if (Mesh && !bHasSimple && !bHasComplex)
			{
				++WorldMissingCount;
				OutReport.FailedItems.Add(FString::Printf(TEXT("WorldActorCollider: %s"), *MeshActor->GetName()));
			}
		}

		if (WorldMissingCount == 0)
		{
			OutReport.PassedItems.Add(FString::Printf(TEXT("WorldColliders: %d active world mesh actors OK"), CheckedWorldActors));
		}
	}
}

void USDSProjectValidatorSubsystem::CheckDataAssets(FSDSProjectAuditReport& OutReport) const
{
	const FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	const IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

	TArray<FAssetData> DataAssets;
	FARFilter Filter;
	Filter.PackagePaths.Add(FName(TEXT("/Game")));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UDataAsset::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;
	AssetRegistry.GetAssets(Filter, DataAssets);

	int32 InvalidCount = 0;
	for (const FAssetData& AssetData : DataAssets)
	{
		if (!AssetData.GetAsset())
		{
			++InvalidCount;
			OutReport.FailedItems.Add(FString::Printf(TEXT("DataAsset: Failed to load %s"), *AssetData.AssetName.ToString()));
		}
	}

	if (InvalidCount == 0)
	{
		OutReport.PassedItems.Add(FString::Printf(TEXT("DataAssets: %d /Game/ DataAssets valid"), DataAssets.Num()));
	}
}
