// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SDSInteractableInterface.h"
#include "SDSWeaponPickupActor.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class USoundBase;
class USDSWeaponDataAsset;

/**
 * Interactive Weapon Rack pedestal allowing the player to equip a weapon via [E].
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSWeaponPickupActor : public AActor, public ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	ASDSWeaponPickupActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	// ~ISDSInteractableInterface
	virtual bool CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual FText GetActionPromptText_Implementation() const override;
	// ~End ISDSInteractableInterface

	/** Configures the pedestal's weapon data, accent color, and overhead label. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Pickup")
	void ConfigureWeaponPickup(USDSWeaponDataAsset* InWeaponData, const FLinearColor& AccentColor);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PedestalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WeaponDisplayMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Pickup")
	TObjectPtr<USDSWeaponDataAsset> WeaponData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Pickup")
	FLinearColor AccentColor = FLinearColor(0.2f, 0.8f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Pickup")
	bool bSwapWithEquippedWeapon = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> PickupSound;
};
