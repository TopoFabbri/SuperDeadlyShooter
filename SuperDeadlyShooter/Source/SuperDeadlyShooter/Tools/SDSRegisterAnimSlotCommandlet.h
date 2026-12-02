// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSRegisterAnimSlotCommandlet.generated.h"

/**
 * Editor-only commandlet to register animation slot groups/names (e.g., UpperBody)
 * on SK_Hero_Bob_Skeleton and persist the updated skeleton asset.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSRegisterAnimSlotCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSRegisterAnimSlotCommandlet();

	virtual int32 Main(const FString& Params) override;
};
