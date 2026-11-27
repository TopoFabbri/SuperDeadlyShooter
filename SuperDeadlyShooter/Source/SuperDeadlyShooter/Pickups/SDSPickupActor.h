#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SDSPickupActor.generated.h"

class USDSPickupDataAsset;
class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FSDSOnPickupCollectedSignature,
	AActor*, Collector,
	USDSPickupDataAsset*, PickupData,
	float, AppliedAmount
);

/**
 * Proximity auto-pickup actor driven by USDSPickupDataAsset.
 * Bobs and rotates visually, and automatically applies Health or Ammo when a player pawn enters ProximitySphere.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSPickupActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSPickupActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Configures mesh, tint, proximity radius, and floating label from a DataAsset. */
	UFUNCTION(BlueprintCallable, Category = "Pickup")
	void InitializeFromData(USDSPickupDataAsset* InPickupData);

	UFUNCTION(BlueprintPure, Category = "Pickup")
	USDSPickupDataAsset* GetPickupData() const { return PickupData; }

	UPROPERTY(BlueprintAssignable, Category = "Pickup|Events")
	FSDSOnPickupCollectedSignature OnPickupCollected;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnProximityBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	bool TryConsumeByActor(AActor* Consumer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> ProximitySphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PickupMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> FloatingLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<USDSPickupDataAsset> PickupData;

	FVector BaseMeshRelativeLocation = FVector(0.0f, 0.0f, 35.0f);
	float BobElapsedTime = 0.0f;
	bool bConsumed = false;
};
