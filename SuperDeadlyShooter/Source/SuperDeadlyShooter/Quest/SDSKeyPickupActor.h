#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interaction/SDSInteractableInterface.h"
#include "SDSKeyPickupActor.generated.h"

class UPointLightComponent;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSDSOnKeyCollectedSignature, AActor*, Collector, FGameplayTag, KeyTag);

/**
 * Interactable key pickup on a golden pedestal.
 * Pressing [E] grants KeyTag (Item.Key.0001) to the instigator's AbilitySystemComponent.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSKeyPickupActor : public AActor, public ISDSInteractableInterface
{
	GENERATED_BODY()

public:
	ASDSKeyPickupActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// ~ISDSInteractableInterface
	virtual bool CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const override;
	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual FText GetInteractableDisplayName_Implementation() const override;
	virtual FText GetActionPromptText_Implementation() const override;
	// ~End ISDSInteractableInterface

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PedestalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> KeyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> KeyLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	FGameplayTag KeyTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	FText ActionPromptText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	TObjectPtr<USoundBase> PickupSound;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FSDSOnKeyCollectedSignature OnKeyCollected;

private:
	bool bIsCollected = false;
	float BaseKeyZ = 115.0f;
	float BobTime = 0.0f;
};
