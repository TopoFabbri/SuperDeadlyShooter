#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SDSDeveloperSettings.generated.h"

class USDSCameraProfileDataAsset;
class USDSCharacterArchetypeDataAsset;
class USDSEndingConfigurationDataAsset;
class USDSWaveConfigDataAsset;

/**
 * Global designer-configurable settings for SuperDeadlyShooter.
 * Accessible in Project Settings -> Game -> Super Deadly Shooter.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Super Deadly Shooter"))
class SUPERDEADLYSHOOTER_API USDSDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USDSDeveloperSettings();

	/** Returns the read-only CDO instance of USDSDeveloperSettings. */
	static const USDSDeveloperSettings* Get();

	/** Automatically spawn Station 01 verification actors on world begin play. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Verification Arena")
	bool bAutoBuildVerificationArena = false;

	/** Allow the Verification Arena subsystem to build in any loaded map (false isolates it to L_VerificationArena). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Verification Arena")
	bool bBuildInAnyMap = false;

	/** Target map name when bBuildInAnyMap is false. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Verification Arena")
	FName VerificationArenaMapName = FName(TEXT("L_VerificationArena"));

	/** Soft path to the dedicated Verification Arena map. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Verification Arena", meta = (AllowedClasses = "/Script/Engine.World"))
	FSoftObjectPath DefaultVerificationMap = FSoftObjectPath(TEXT("/Game/Maps/L_VerificationArena"));

	/** Soft path to the Main Purgatory playable level. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Maps", meta = (AllowedClasses = "/Script/Engine.World"))
	FSoftObjectPath DefaultMainMap = FSoftObjectPath(TEXT("/Game/Maps/L_Purgatory_Main"));

	/** Project milestone/version label displayed on the 3D Status Board. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Verification Arena")
	FString ProjectVersionLabel = TEXT("0.17.0-S17");

	/** Default pad color for Station 01 Verification Marker. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Verification Arena")
	FLinearColor DefaultPadColor = FLinearColor::Green;

	/** Optional Camera Profile DataAsset override (falls back to CDO defaults if unset). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TSoftObjectPtr<USDSCameraProfileDataAsset> DefaultCameraProfile;

	/** Optional Player Archetype DataAsset override (falls back to Bob defaults if unset). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Character")
	TSoftObjectPtr<USDSCharacterArchetypeDataAsset> DefaultPlayerArchetype;

	/** Optional Ending Configuration DataAsset override (falls back to runtime Final A/B/C/Z defaults if unset). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Ending")
	TSoftObjectPtr<USDSEndingConfigurationDataAsset> DefaultEndingConfig;

	/** Optional Wave Config DataAsset override for ASDSEncounterDirector. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	TSoftObjectPtr<USDSWaveConfigDataAsset> DefaultWaveConfig;
};
