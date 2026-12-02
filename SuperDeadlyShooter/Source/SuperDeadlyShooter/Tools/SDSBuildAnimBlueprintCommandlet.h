// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSBuildAnimBlueprintCommandlet.generated.h"

/**
 * Editor commandlet that creates and compiles:
 * - /Game/Art/Characters/Animations/BS_SDS_Locomotion (1D BlendSpace: Idle -> Walk -> Run)
 * - /Game/Art/Characters/Animations/ABP_SDS_Character (Shared AnimBP with Speed locomotion + UpperBody + DefaultSlot)
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSBuildAnimBlueprintCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSBuildAnimBlueprintCommandlet();

	virtual int32 Main(const FString& Params) override;
};
