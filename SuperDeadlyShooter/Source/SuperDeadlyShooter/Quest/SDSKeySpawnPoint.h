#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSKeySpawnPoint.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Designated exploration alcove spawn candidate used by ASDSKeySpawnManager
 * to place Key_asset_0001.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API ASDSKeySpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ASDSKeySpawnPoint();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> AlcovePadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> EditorZoneLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	FText ZoneName = FText::FromString(TEXT("Key Alcove"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key", meta = (ClampMin = "0.01"))
	float SelectionWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Key")
	bool bIsFixedDefaultPoint = false;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
};
