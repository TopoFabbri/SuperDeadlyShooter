#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSSurvivalTimerTestPadActor.generated.h"

class ASDSDestinyDoor;
class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Verification Arena floor trigger pad that fast-forwards ASDSDestinyDoor's survival timer to 10s.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSSurvivalTimerTestPadActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSSurvivalTimerTestPadActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Quest")
	TObjectPtr<ASDSDestinyDoor> TargetDoor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Quest", meta = (ClampMin = "0.0"))
	float TargetRemainingSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Quest")
	float TriggerCooldownSeconds = 1.0f;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> LabelText;

private:
	float LastTriggerTime = -100.0f;
};
