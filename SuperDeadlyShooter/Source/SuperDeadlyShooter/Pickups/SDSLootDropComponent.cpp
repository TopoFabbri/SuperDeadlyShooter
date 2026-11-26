#include "Pickups/SDSLootDropComponent.h"

#include "Combat/SDSDamageHandlerComponent.h"
#include "Engine/World.h"
#include "Pickups/SDSLootTableDataAsset.h"
#include "Pickups/SDSPickupActor.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "SuperDeadlyShooter.h"

USDSLootDropComponent::USDSLootDropComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PickupActorClass = ASDSPickupActor::StaticClass();
}

void USDSLootDropComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		if (USDSDamageHandlerComponent* DamageHandler = Owner->FindComponentByClass<USDSDamageHandlerComponent>())
		{
			DamageHandler->OnCharacterDied.AddDynamic(this, &USDSLootDropComponent::HandleOwnerDied);
		}
	}
}

void USDSLootDropComponent::HandleOwnerDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	if (!LootTable)
	{
		return;
	}

	USDSPickupDataAsset* RolledPickup = LootTable->RollLoot();
	if (!RolledPickup)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UClass* ClassToSpawn = PickupActorClass ? PickupActorClass.Get() : ASDSPickupActor::StaticClass();
	const FVector SpawnLoc = (Victim ? Victim->GetActorLocation() : GetOwner()->GetActorLocation()) + SpawnOffset;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ASDSPickupActor* SpawnedPickup = World->SpawnActor<ASDSPickupActor>(
		ClassToSpawn,
		SpawnLoc,
		FRotator::ZeroRotator,
		SpawnParams))
	{
		SpawnedPickup->InitializeFromData(RolledPickup);
		SDS_LOG(Log, TEXT("LootDropComponent spawned %s from %s"),
			*RolledPickup->PickupName.ToString(),
			Victim ? *Victim->GetName() : TEXT("Unknown"));
	}
}
