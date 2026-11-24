#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSStatusBoardActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * In-world 3D status board displaying core initialization state, native gameplay tag
 * registration status, and USDSDeveloperSettings summary information.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSStatusBoardActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSStatusBoardActor();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	/** Queries core gameplay tags and developer settings and updates the 3D text components. */
	UFUNCTION(BlueprintCallable, Category = "SDS|Verification")
	void RefreshStatusDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UStaticMeshComponent> BoardBackdropMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UTextRenderComponent> HeaderTextComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UTextRenderComponent> DetailsTextComponent;
};
