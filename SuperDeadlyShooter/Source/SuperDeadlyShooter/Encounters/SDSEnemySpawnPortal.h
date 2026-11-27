#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSEnemySpawnPortal.generated.h"

class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Reusable enemy spawn portal actor used by ASDSEncounterDirector to place enemies
 * at safe distances from the player with visual pulse feedback.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSEnemySpawnPortal : public AActor
{
	GENERATED_BODY()

public:
	ASDSEnemySpawnPortal();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PortalBaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PortalFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> PortalLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> PortalLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Portal")
	FName PortalTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Portal")
	bool bPortalEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Portal", meta = (ClampMin = "0.0"))
	float SpawnRadius = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Portal")
	FLinearColor PortalColor = FLinearColor(0.95f, 0.12f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter|Portal")
	bool bShowLabelInGame = false;

	/** Returns a randomized spawn transform within SpawnRadius on the XY plane and +95cm Z offset. */
	UFUNCTION(BlueprintCallable, Category = "Encounter|Portal")
	FTransform GetSpawnTransform() const;

	/** Briefly boosts portal light intensity on enemy spawn and restores baseline after 0.35s. */
	UFUNCTION(BlueprintCallable, Category = "Encounter|Portal")
	void PlaySpawnPulse();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void RestoreBaseLightIntensity();

	FTimerHandle PulseTimerHandle;
};
