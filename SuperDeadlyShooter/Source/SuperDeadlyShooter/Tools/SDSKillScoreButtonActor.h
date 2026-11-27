// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interaction/SDSInteractableInterface.h"
#include "SDSKillScoreButtonActor.generated.h"

class ASDSDestinyDoor;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ESDSKillScoreButtonMode : uint8
{
	SetKills,
	TriggerPlayerDeath
};

/**
 * Station 11 interactive console button that sets the GameMode kill count (and optionally resets
 * a linked Destiny Door) or triggers player death for Final Z verification.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSKillScoreButtonActor : public AActor, public ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	ASDSKillScoreButtonActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Configures the button mode, target kill count, label, color, and optional linked Destiny Door. */
	UFUNCTION(BlueprintCallable, Category = "SDS|Station11")
	void ConfigureButton(
		ESDSKillScoreButtonMode InMode,
		int32 InTargetKills,
		const FText& InDisplayName,
		const FLinearColor& InColor,
		ASDSDestinyDoor* InLinkedDoor = nullptr
	);

	// ~ISDSInteractableInterface
	virtual bool CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual FText GetActionPromptText_Implementation() const override;
	virtual FText GetInteractionFailMessage_Implementation(AActor* InteractingActor, FGameplayTag FailReason) const override;
	// ~End ISDSInteractableInterface

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ButtonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Station11")
	ESDSKillScoreButtonMode ButtonMode = ESDSKillScoreButtonMode::SetKills;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Station11")
	int32 TargetKillCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Station11")
	FText ButtonDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Station11")
	FText ActionPromptText = FText::FromString(TEXT("Press"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Station11")
	FLinearColor ButtonColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Station11")
	TObjectPtr<ASDSDestinyDoor> LinkedDestinyDoor;

protected:
	virtual void BeginPlay() override;

private:
	void ApplyVisuals();
};
