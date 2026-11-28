#include "Pickups/SDSLootDropComponent.h"

#include "Combat/SDSDamageHandlerComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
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
	AActor* SourceActor = Victim ? Victim : GetOwner();
	FVector BaseLoc = SourceActor->GetActorLocation();

	FHitResult GroundHit;
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(LootDropGroundTrace), false, SourceActor);
	if (World->LineTraceSingleByChannel(
		GroundHit,
		BaseLoc,
		BaseLoc - FVector(0.0f, 0.0f, 500.0f),
		ECC_WorldStatic,
		TraceParams))
	{
		BaseLoc = GroundHit.ImpactPoint;
	}
	else if (const ACharacter* SourceChar = Cast<ACharacter>(SourceActor))
	{
		if (const UCapsuleComponent* Capsule = SourceChar->GetCapsuleComponent())
		{
			BaseLoc.Z -= Capsule->GetScaledCapsuleHalfHeight();
		}
	}

	const FVector SpawnLoc = BaseLoc + SpawnOffset;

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
