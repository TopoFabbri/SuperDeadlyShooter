#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSInteractablePropActor.generated.h"

class USDSInteractableComponent;
class UStaticMeshComponent;

/**
 * Procedural interactable prop actor for Station 06 verification (Supply Drawer & Security Lever).
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSInteractablePropActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSInteractablePropActor();

	UFUNCTION(BlueprintCallable, Category = "Interaction|Tools")
	void ConfigureAsSupplyDrawer();

	UFUNCTION(BlueprintCallable, Category = "Interaction|Tools")
	void ConfigureAsSecurityLever();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MovingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USDSInteractableComponent> InteractableComponent;

private:
	void ApplyMeshColor(UStaticMeshComponent* MeshComp, const FLinearColor& Color);
};
