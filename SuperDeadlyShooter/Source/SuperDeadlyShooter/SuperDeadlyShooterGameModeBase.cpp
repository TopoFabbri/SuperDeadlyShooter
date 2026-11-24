#include "SuperDeadlyShooterGameModeBase.h"

#include "Player/SDSPlayerCharacter.h"
#include "Player/SDSPlayerController.h"

ASuperDeadlyShooterGameModeBase::ASuperDeadlyShooterGameModeBase()
{
	DefaultPawnClass = ASDSPlayerCharacter::StaticClass();
	PlayerControllerClass = ASDSPlayerController::StaticClass();
}
