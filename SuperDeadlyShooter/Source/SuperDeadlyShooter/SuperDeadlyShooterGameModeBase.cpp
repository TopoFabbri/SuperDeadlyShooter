#include "SuperDeadlyShooterGameModeBase.h"

#include "Player/SDSPlayerCharacter.h"
#include "Player/SDSPlayerController.h"

ASuperDeadlyShooterGameModeBase::ASuperDeadlyShooterGameModeBase()
{
	DefaultPawnClass = ASDSPlayerCharacter::StaticClass();
	PlayerControllerClass = ASDSPlayerController::StaticClass();
}

void ASuperDeadlyShooterGameModeBase::NotifyActorDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	OnCharacterDied.Broadcast(Victim, Killer, DamageTypeTag);
}

void ASuperDeadlyShooterGameModeBase::NotifyPlayerEscapedPurgatory(AActor* EscapingPlayer)
{
	OnPlayerEscapedPurgatory.Broadcast(EscapingPlayer);
}
