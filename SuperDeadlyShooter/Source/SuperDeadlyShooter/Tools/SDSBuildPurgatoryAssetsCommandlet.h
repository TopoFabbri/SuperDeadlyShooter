#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSBuildPurgatoryAssetsCommandlet.generated.h"

/**
 * Editor-only commandlet that deterministically generates and saves all
 * rubric-compliant DataAssets, MaterialInstances, /Game/Maps/L_Purgatory_Main,
 * and /Game/Maps/L_VerificationArena for Milestone 13.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSBuildPurgatoryAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSBuildPurgatoryAssetsCommandlet();

	virtual int32 Main(const FString& Params) override;
};
