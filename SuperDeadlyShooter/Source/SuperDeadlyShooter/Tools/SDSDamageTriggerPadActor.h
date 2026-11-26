#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SDSDamageTriggerPadActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Station 04 orange floor trigger pad that deals configurable damage to a linked ISDSDamageableInterface target.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSDamageTriggerPadActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSDamageTriggerPadActor();

	UFUNCTION(BlueprintCallable, Category = "Verification Arena|Combat")
	void SetTargetActor(AActor* NewTarget) { TargetActor = NewTarget; }

	UFUNCTION(BlueprintCallable, Category = "Verification Arena|Combat")
	void ConfigurePad(float InDamageAmount, const FString& InLabel, bool bInDamageOverlappingActor = false);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat")
	TObjectPtr<AActor> TargetActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat")
	bool bDamageOverlappingActor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat", meta = (ClampMin = "1.0"))
	float DamageAmount = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat")
	float TriggerCooldownSeconds = 0.4f;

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

	double LastTriggerTimeSeconds = -10.0;
};
