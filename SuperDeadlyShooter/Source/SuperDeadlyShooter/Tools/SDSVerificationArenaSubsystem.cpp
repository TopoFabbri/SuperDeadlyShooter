#include "Tools/SDSVerificationArenaSubsystem.h"

#include "Core/SDSDeveloperSettings.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "SuperDeadlyShooter.h"
#include "Tools/SDSStatusBoardActor.h"
#include "Tools/SDSVerificationMarker.h"

bool USDSVerificationArenaSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void USDSVerificationArenaSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	const USDSDeveloperSettings* Settings = USDSDeveloperSettings::Get();
	if (!Settings || !Settings->bAutoBuildVerificationArena)
	{
		return;
	}

	if (!Settings->bBuildInAnyMap)
	{
		const FString CurrentMapName = UGameplayStatics::GetCurrentLevelName(&InWorld, true);
		if (CurrentMapName != Settings->VerificationArenaMapName.ToString())
		{
			return;
		}
	}

	const FTransform SpawnTransform = ResolveSpawnTransform(InWorld);
	const FVector SpawnLocation = SpawnTransform.GetLocation();
	const FRotator SpawnRotation = SpawnTransform.GetRotation().Rotator();
	const FVector ForwardDir = FRotator(0.f, SpawnRotation.Yaw, 0.f).Vector();

	// Spawn Station 01 Verification Marker directly under the player spawn if none exists
	bool bHasMarker = false;
	for (TActorIterator<ASDSVerificationMarker> It(&InWorld); It; ++It)
	{
		bHasMarker = true;
		break;
	}

	if (!bHasMarker)
	{
		// Offset Z slightly below PlayerStart center so the floor pad rests near ground level
		const FVector MarkerLocation(SpawnLocation.X, SpawnLocation.Y, FMath::Max(0.f, SpawnLocation.Z - 90.f));
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (ASDSVerificationMarker* Marker = InWorld.SpawnActor<ASDSVerificationMarker>(MarkerLocation, FRotator::ZeroRotator, SpawnParams))
		{
			Marker->ConfigureMarker(
				Settings->DefaultPadColor,
				FText::FromString(TEXT("STATION 01: FOUNDATION VERIFICATION")),
				FText::FromString(TEXT("Look ahead at the 3D Status Board"))
			);
		}
	}

	// Spawn Status Board 400 units in front of the player, facing back toward the player
	bool bHasStatusBoard = false;
	for (TActorIterator<ASDSStatusBoardActor> It(&InWorld); It; ++It)
	{
		bHasStatusBoard = true;
		break;
	}

	if (!bHasStatusBoard)
	{
		const FVector BoardLocation = FVector(SpawnLocation.X, SpawnLocation.Y, FMath::Max(0.f, SpawnLocation.Z - 90.f)) + ForwardDir * 400.f;
		const FRotator BoardRotation = (-ForwardDir).Rotation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (ASDSStatusBoardActor* Board = InWorld.SpawnActor<ASDSStatusBoardActor>(BoardLocation, BoardRotation, SpawnParams))
		{
			Board->RefreshStatusDisplay();
		}
	}

	SDS_LOG(Log, TEXT("VerificationArenaSubsystem initialized Station 01 (NativeTagsLoaded=%s, Count=%d)"),
		SDSGameplayTags::AreNativeTagsLoaded() ? TEXT("OK") : TEXT("FAILED"),
		SDSGameplayTags::GetRegisteredTagCount());
}

FTransform USDSVerificationArenaSubsystem::ResolveSpawnTransform(UWorld& InWorld) const
{
	for (TActorIterator<APlayerStart> It(&InWorld); It; ++It)
	{
		if (const APlayerStart* PlayerStart = *It)
		{
			return PlayerStart->GetActorTransform();
		}
	}

	return FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 100.f));
}
