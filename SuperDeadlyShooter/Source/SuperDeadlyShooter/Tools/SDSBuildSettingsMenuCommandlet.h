#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSBuildSettingsMenuCommandlet.generated.h"

/**
 * Editor-only commandlet that creates and saves /Game/UI/WBP_SettingsMenu
 * with parent USDSSettingsMenuWidget and embeds it into /Game/UI/WBP_MainMenu View 2.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSBuildSettingsMenuCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSBuildSettingsMenuCommandlet();

	virtual int32 Main(const FString& Params) override;
};
