#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SDSMainMenuGameMode.generated.h"

/**
 * GameMode for L_MainMenu: spawns no pawn and assigns ASDSMainMenuPlayerController.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASDSMainMenuGameMode();
};
