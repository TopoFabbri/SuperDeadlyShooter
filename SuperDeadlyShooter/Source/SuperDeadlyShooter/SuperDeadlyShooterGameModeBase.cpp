#include "SuperDeadlyShooterGameModeBase.h"

#include "AI/SDSEnemyCharacter.h"
#include "Core/SDSDeveloperSettings.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SDSPlayerCharacter.h"
#include "Player/SDSPlayerController.h"
#include "Sound/SoundBase.h"

ASuperDeadlyShooterGameModeBase::ASuperDeadlyShooterGameModeBase()
{
	DefaultPawnClass = ASDSPlayerCharacter::StaticClass();
	PlayerControllerClass = ASDSPlayerController::StaticClass();
}

void ASuperDeadlyShooterGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	if (!BackgroundMusic)
	{
		BackgroundMusic = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Music/SC_Music_PurgatoryCombat.SC_Music_PurgatoryCombat"));
	}
	if (!AmbientDrone)
	{
		AmbientDrone = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Music/SC_Amb_PurgatoryDrone.SC_Amb_PurgatoryDrone"));
	}

	if (BackgroundMusic)
	{
		UGameplayStatics::SpawnSound2D(this, BackgroundMusic, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	}
	if (AmbientDrone)
	{
		UGameplayStatics::SpawnSound2D(this, AmbientDrone, 1.0f, 1.0f, 0.0f, nullptr, false, false);
	}
}

void ASuperDeadlyShooterGameModeBase::NotifyActorDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	OnCharacterDied.Broadcast(Victim, Killer, DamageTypeTag);

	if (Victim && Victim->IsA<ASDSEnemyCharacter>())
	{
		SetEnemyKillCount(EnemyKillCount + 1);
	}
	else if (Victim && Victim->IsA<ASDSPlayerCharacter>())
	{
		EvaluateGameOverEnding();
	}
}

void ASuperDeadlyShooterGameModeBase::NotifyPlayerEscapedPurgatory(AActor* EscapingPlayer)
{
	OnPlayerEscapedPurgatory.Broadcast(EscapingPlayer);
	EvaluateEscapeEnding();
}

void ASuperDeadlyShooterGameModeBase::SetEnemyKillCount(int32 NewKillCount)
{
	EnemyKillCount = FMath::Max(0, NewKillCount);
	OnKillCountChanged.Broadcast(EnemyKillCount);
}

FSDSEndingTier ASuperDeadlyShooterGameModeBase::EvaluateEscapeEnding()
{
	USDSEndingConfigurationDataAsset* Config = GetEndingConfig();
	const FSDSEndingTier Evaluated = Config
		? Config->EvaluateEndingForKills(EnemyKillCount)
		: FSDSEndingTier();
	CommitEvaluatedEnding(Evaluated);
	return Evaluated;
}

FSDSEndingTier ASuperDeadlyShooterGameModeBase::EvaluateGameOverEnding()
{
	USDSEndingConfigurationDataAsset* Config = GetEndingConfig();
	const FSDSEndingTier Evaluated = Config
		? Config->GameOverEnding
		: FSDSEndingTier();
	CommitEvaluatedEnding(Evaluated);
	return Evaluated;
}

USDSEndingConfigurationDataAsset* ASuperDeadlyShooterGameModeBase::GetEndingConfig()
{
	if (!EndingConfig)
	{
		if (const USDSDeveloperSettings* Settings = USDSDeveloperSettings::Get())
		{
			if (!Settings->DefaultEndingConfig.IsNull())
			{
				EndingConfig = Settings->DefaultEndingConfig.LoadSynchronous();
			}
		}
	}

	if (!EndingConfig)
	{
		EndingConfig = USDSEndingConfigurationDataAsset::CreateDefaultRuntimeConfig(this);
	}

	return EndingConfig;
}

void ASuperDeadlyShooterGameModeBase::CommitEvaluatedEnding(const FSDSEndingTier& EvaluatedTier)
{
	LastEvaluatedEnding = EvaluatedTier;
	bHasEvaluatedEnding = true;

	OnEndingEvaluated.Broadcast(LastEvaluatedEnding, EnemyKillCount);

	const FString Banner = FString::Printf(
		TEXT("%s (Kills: %d)"),
		*LastEvaluatedEnding.EndingTitle.ToString(),
		EnemyKillCount
	);

	UE_LOG(LogTemp, Log, TEXT("[SDS Ending] %s | %s"), *Banner, *LastEvaluatedEnding.AgentPoolRoleSubtitle.ToString());

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			7711,
			8.0f,
			LastEvaluatedEnding.ThemeColor.ToFColor(true),
			Banner
		);
	}
}
