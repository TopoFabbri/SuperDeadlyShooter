#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SDSVerificationArenaSubsystem.generated.h"

/**
 * Automatically populates the Verification Arena (Station 01) on world begin play
 * so designers and testers can verify core systems in PIE with zero manual wiring.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSVerificationArenaSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	/** Finds the player's spawn transform from PlayerStart or defaults to origin. */
	FTransform ResolveSpawnTransform(UWorld& InWorld) const;
};
