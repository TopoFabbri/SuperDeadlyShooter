#include "World/SDSDarkZoneVolume.h"

#include "Components/BoxComponent.h"
#include "Weapons/SDSWeaponFlashlightComponent.h"

ASDSDarkZoneVolume::ASDSDarkZoneVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	ZoneBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneBounds"));
	RootComponent = ZoneBounds;
	ZoneBounds->SetCollisionProfileName(TEXT("Trigger"));
	ZoneBounds->SetGenerateOverlapEvents(true);
	ZoneBounds->SetHiddenInGame(true);
}

void ASDSDarkZoneVolume::BeginPlay()
{
	Super::BeginPlay();

	if (ZoneBounds)
	{
		ZoneBounds->OnComponentBeginOverlap.AddDynamic(this, &ASDSDarkZoneVolume::HandleZoneBeginOverlap);
		ZoneBounds->OnComponentEndOverlap.AddDynamic(this, &ASDSDarkZoneVolume::HandleZoneEndOverlap);

		TArray<AActor*> OverlappingActors;
		ZoneBounds->GetOverlappingActors(OverlappingActors);
		for (AActor* OverlappingActor : OverlappingActors)
		{
			if (OverlappingActor && OverlappingActor != this)
			{
				if (USDSWeaponFlashlightComponent* FlashlightComp = OverlappingActor->FindComponentByClass<USDSWeaponFlashlightComponent>())
				{
					FlashlightComp->NotifyEnteredDarkZone(this);
				}
			}
		}
	}
}

void ASDSDarkZoneVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ZoneBounds)
	{
		ZoneBounds->OnComponentBeginOverlap.RemoveDynamic(this, &ASDSDarkZoneVolume::HandleZoneBeginOverlap);
		ZoneBounds->OnComponentEndOverlap.RemoveDynamic(this, &ASDSDarkZoneVolume::HandleZoneEndOverlap);
	}

	Super::EndPlay(EndPlayReason);
}

void ASDSDarkZoneVolume::HandleZoneBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		if (USDSWeaponFlashlightComponent* FlashlightComp = OtherActor->FindComponentByClass<USDSWeaponFlashlightComponent>())
		{
			FlashlightComp->NotifyEnteredDarkZone(this);
		}
	}
}

void ASDSDarkZoneVolume::HandleZoneEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (OtherActor && OtherActor != this)
	{
		if (USDSWeaponFlashlightComponent* FlashlightComp = OtherActor->FindComponentByClass<USDSWeaponFlashlightComponent>())
		{
			FlashlightComp->NotifyExitedDarkZone(this);
		}
	}
}
