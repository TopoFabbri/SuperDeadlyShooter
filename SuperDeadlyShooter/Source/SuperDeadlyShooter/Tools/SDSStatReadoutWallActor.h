#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSStatReadoutWallActor.generated.h"

class ASDSBaseCharacter;
class USDSCharacterArchetypeDataAsset;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * In-world 3D stat readout wall that binds to the local player's GAS AttributeSet
 * and displays live archetype, health, speed, and base damage values.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSStatReadoutWallActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSStatReadoutWallActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Queries the bound character's active archetype and GAS attributes and updates StatText. */
	UFUNCTION(BlueprintCallable, Category = "Stat Readout Wall")
	void RefreshDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stat Readout Wall")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stat Readout Wall")
	TObjectPtr<UStaticMeshComponent> WallMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stat Readout Wall")
	TObjectPtr<UTextRenderComponent> StatText;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplyWallVisuals();
	void TryBindToPlayer();

	UFUNCTION()
	void HandleArchetypeApplied(USDSCharacterArchetypeDataAsset* AppliedArchetype);

	UFUNCTION()
	void HandleHealthChanged(float OldValue, float NewValue, float MaxHealth);

	UFUNCTION()
	void HandleMoveSpeedChanged(float OldValue, float NewValue);

	TWeakObjectPtr<ASDSBaseCharacter> BoundCharacter;
	FTimerHandle BindRetryTimerHandle;
};
