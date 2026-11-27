#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "SDSProjectValidatorSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FSDSProjectAuditReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Audit")
	bool bAllPassed = false;

	UPROPERTY(BlueprintReadOnly, Category = "Audit")
	int32 PassedChecks = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Audit")
	int32 TotalChecks = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Audit")
	FString SummaryText;

	UPROPERTY(BlueprintReadOnly, Category = "Audit")
	TArray<FString> PassedItems;

	UPROPERTY(BlueprintReadOnly, Category = "Audit")
	TArray<FString> FailedItems;
};

/**
 * USDSProjectValidatorSubsystem
 *
 * Scans /Game/ directories for rubric compliance (folder structure,
 * colliders on static meshes & world actors, DataAsset validity, and
 * Core Scope requirements) and produces a pass/fail report.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSProjectValidatorSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Validation")
	FSDSProjectAuditReport RunProjectAudit(UWorld* OptionalWorld = nullptr);

	UFUNCTION(BlueprintPure, Category = "Validation")
	const FSDSProjectAuditReport& GetLastAuditReport() const { return LastReport; }

private:
	void CheckCoreScopeClasses(FSDSProjectAuditReport& OutReport) const;
	void CheckMapsAndFolders(FSDSProjectAuditReport& OutReport) const;
	void CheckStaticMeshColliders(FSDSProjectAuditReport& OutReport, UWorld* OptionalWorld) const;
	void CheckDataAssets(FSDSProjectAuditReport& OutReport) const;

	UPROPERTY()
	FSDSProjectAuditReport LastReport;
};
