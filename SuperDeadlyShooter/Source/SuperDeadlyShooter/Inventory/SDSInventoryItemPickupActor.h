// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SDSInteractableInterface.h"
#include "SDSInventoryItemPickupActor.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class USoundBase;
class USDSInventoryItemDataAsset;

/**
 * Interactive world pickup for quest/puzzle inventory items.
 * Adds ItemData to the interacting actor's USDSInventoryComponent on [E] and destroys itself.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSInventoryItemPickupActor : public AActor, public ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	ASDSInventoryItemPickupActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	// ~ISDSInteractableInterface
	virtual bool CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual FText GetActionPromptText_Implementation() const override;
	// ~End ISDSInteractableInterface

	UFUNCTION(BlueprintCallable, Category = "Inventory|Pickup")
	void ConfigureItemPickup(USDSInventoryItemDataAsset* InItemData);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> DisplayMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Pickup")
	TObjectPtr<USDSInventoryItemDataAsset> ItemData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Audio")
	TObjectPtr<USoundBase> PickupSound;
};
