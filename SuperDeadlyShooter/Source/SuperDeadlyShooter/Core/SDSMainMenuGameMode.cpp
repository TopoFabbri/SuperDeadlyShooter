#include "Core/SDSMainMenuGameMode.h"

#include "Player/SDSMainMenuPlayerController.h"

ASDSMainMenuGameMode::ASDSMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ASDSMainMenuPlayerController::StaticClass();
}
