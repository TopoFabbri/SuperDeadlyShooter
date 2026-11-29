// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSBuildAudioAssetsCommandlet.generated.h"

/**
 * Editor-only commandlet that synthesizes procedural retro SFX WAVs,
 * imports them as USoundWave assets under /Game/Audio/SFX,
 * wraps each in a pitch/volume-modulated USoundCue under /Game/Audio/Cues,
 * and wires them into the existing Weapon and Pickup DataAssets.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSBuildAudioAssetsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSBuildAudioAssetsCommandlet();

	virtual int32 Main(const FString& Params) override;
};
