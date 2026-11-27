#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSInteractablePropActor.generated.h"

class USDSInteractableComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ESDSInteractablePropPreset : uint8
{
	SupplyDrawer,
	SecurityLever,
	PowerBox,
	GlassCage
};

/**
 * Procedural interactable prop actor for Station 06 verification (Supply Drawer & Security Lever).
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSInteractablePropActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSInteractablePropActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable, Category = "Interaction|Tools")
	void ConfigureAsSupplyDrawer();

	UFUNCTION(BlueprintCallable, Category = "Interaction|Tools")
	void ConfigureAsSecurityLever();

	UFUNCTION(BlueprintCallable, Category = "Interaction|Tools")
	void ConfigureAsPowerBox();

	UFUNCTION(BlueprintCallable, Category = "Interaction|Tools")
	void ConfigureAsGlassCage();

	UFUNCTION(BlueprintPure, Category = "Interaction|Tools")
	USDSInteractableComponent* GetInteractableComponent() const { return InteractableComponent; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MovingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USDSInteractableComponent> InteractableComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction|Tools")
	ESDSInteractablePropPreset PropPreset = ESDSInteractablePropPreset::SupplyDrawer;

private:
	void ApplyMeshColor(UStaticMeshComponent* MeshComp, const FLinearColor& Color);
};
