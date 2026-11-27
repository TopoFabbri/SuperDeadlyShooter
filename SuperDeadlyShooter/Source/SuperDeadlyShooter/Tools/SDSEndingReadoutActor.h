// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Endings/SDSEndingConfigurationDataAsset.h"
#include "GameFramework/Actor.h"
#include "SDSEndingReadoutActor.generated.h"

class ASuperDeadlyShooterGameModeBase;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Station 11 in-world wall readout that listens to GameMode kill count and ending evaluation
 * events and displays either the projected tier or the final evaluated ending details.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSEndingReadoutActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSEndingReadoutActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Queries the GameMode for current kills and ending evaluation state and updates the wall text. */
	UFUNCTION(BlueprintCallable, Category = "SDS|Station11")
	void RefreshDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BoardMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> HeaderText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> BodyText;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplyBoardVisuals();

	UFUNCTION()
	void HandleKillCountChanged(int32 NewKillCount);

	UFUNCTION()
	void HandleEndingEvaluated(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount);

	TWeakObjectPtr<ASuperDeadlyShooterGameModeBase> BoundGameMode;
};
