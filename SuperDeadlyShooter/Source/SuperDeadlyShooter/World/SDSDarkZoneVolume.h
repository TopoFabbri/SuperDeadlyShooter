#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSDarkZoneVolume.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
struct FHitResult;

/**
 * Trigger volume that notifies overlapping actors' weapon flashlight components when entering or exiting a dark zone.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSDarkZoneVolume : public AActor
{
	GENERATED_BODY()

public:
	ASDSDarkZoneVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DarkZone")
	TObjectPtr<UBoxComponent> ZoneBounds;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleZoneBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void HandleZoneEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);
};
