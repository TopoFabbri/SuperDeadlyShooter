#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSArchetypePadActor.generated.h"

class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class USDSCharacterArchetypeDataAsset;
struct FHitResult;

/**
 * Interactive floor pad that applies a configured USDSCharacterArchetypeDataAsset
 * to any ASDSBaseCharacter that steps onto it.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSArchetypePadActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSArchetypePadActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Assigns the archetype asset and display label, then refreshes pad visuals. */
	UFUNCTION(BlueprintCallable, Category = "Archetype Pad")
	void ConfigurePad(USDSCharacterArchetypeDataAsset* InArchetype, const FText& InPadLabel);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Archetype Pad")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Archetype Pad")
	TObjectPtr<UStaticMeshComponent> PadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Archetype Pad")
	TObjectPtr<UBoxComponent> OverlapBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Archetype Pad")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype Pad")
	TObjectPtr<USDSCharacterArchetypeDataAsset> ArchetypeToApply;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Archetype Pad")
	FText PadLabel;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnPadBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

private:
	void RefreshPadVisuals();
};
