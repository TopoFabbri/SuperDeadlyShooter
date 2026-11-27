#include "Quest/SDSKeySpawnManager.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Quest/SDSKeyPickupActor.h"
#include "Quest/SDSKeySpawnPoint.h"
#include "SuperDeadlyShooter.h"

ASDSKeySpawnManager::ASDSKeySpawnManager()
{
	PrimaryActorTick.bCanEverTick = false;
	KeyActorClass = ASDSKeyPickupActor::StaticClass();
}

void ASDSKeySpawnManager::BeginPlay()
{
	Super::BeginPlay();

	if (CandidateSpawnPoints.IsEmpty())
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ASDSKeySpawnPoint> It(World); It; ++It)
			{
				if (ASDSKeySpawnPoint* Point = *It)
				{
					CandidateSpawnPoints.Add(Point);
				}
			}
		}
	}

	if (bSpawnOnBeginPlay)
	{
		SpawnKey();
	}
}

ASDSKeyPickupActor* ASDSKeySpawnManager::SpawnKey()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// Reuse existing key if a designer explicitly placed one in the level
	for (TActorIterator<ASDSKeyPickupActor> It(World); It; ++It)
	{
		if (ASDSKeyPickupActor* ExistingKey = *It)
		{
			SpawnedKeyActor = ExistingKey;
			SDS_LOG(Log, TEXT("KeySpawnManager reused existing Key_asset_0001 at %s"), *ExistingKey->GetActorLocation().ToString());
			return ExistingKey;
		}
	}

	ASDSKeySpawnPoint* ChosenPoint = ChooseSpawnPoint();
	if (!ChosenPoint)
	{
		SDS_LOG(Warning, TEXT("KeySpawnManager found no ASDSKeySpawnPoint candidates; spawning Key_asset_0001 at manager location."));
	}

	UClass* SpawnClass = KeyActorClass ? KeyActorClass.Get() : ASDSKeyPickupActor::StaticClass();
	const FVector SpawnLoc = ChosenPoint
		? ChosenPoint->GetActorLocation() + FVector(0.0f, 0.0f, 10.0f)
		: GetActorLocation();
	const FRotator SpawnRot = ChosenPoint ? ChosenPoint->GetActorRotation() : GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASDSKeyPickupActor* SpawnedKey = World->SpawnActor<ASDSKeyPickupActor>(SpawnClass, SpawnLoc, SpawnRot, SpawnParams);
	if (SpawnedKey)
	{
		SpawnedKeyActor = SpawnedKey;
		SelectedSpawnPoint = ChosenPoint;
		OnKeySpawned.Broadcast(SpawnedKey, ChosenPoint);

		SDS_LOG(Log, TEXT("KeySpawnManager spawned Key_asset_0001 at '%s' (%s) from %d candidate points"),
			ChosenPoint ? *ChosenPoint->ZoneName.ToString() : TEXT("ManagerOrigin"),
			*SpawnLoc.ToString(),
			CandidateSpawnPoints.Num());
	}

	return SpawnedKey;
}

ASDSKeySpawnPoint* ASDSKeySpawnManager::ChooseSpawnPoint() const
{
	if (SpawnMode == ESDSKeySpawnMode::FixedSpawnPoint)
	{
		if (FixedSpawnPoint)
		{
			return FixedSpawnPoint;
		}
		for (const TObjectPtr<ASDSKeySpawnPoint>& PointPtr : CandidateSpawnPoints)
		{
			if (PointPtr && PointPtr->bIsFixedDefaultPoint)
			{
				return PointPtr.Get();
			}
		}
	}

	TArray<ASDSKeySpawnPoint*> ValidPoints;
	float TotalWeight = 0.0f;
	for (const TObjectPtr<ASDSKeySpawnPoint>& PointPtr : CandidateSpawnPoints)
	{
		if (ASDSKeySpawnPoint* Point = PointPtr.Get())
		{
			if (Point->SelectionWeight > 0.0f)
			{
				ValidPoints.Add(Point);
				TotalWeight += Point->SelectionWeight;
			}
		}
	}

	if (ValidPoints.IsEmpty())
	{
		return nullptr;
	}

	float Roll = FMath::FRandRange(0.0f, TotalWeight);
	for (ASDSKeySpawnPoint* Point : ValidPoints)
	{
		Roll -= Point->SelectionWeight;
		if (Roll <= 0.0f)
		{
			return Point;
		}
	}

	return ValidPoints.Last();
}
