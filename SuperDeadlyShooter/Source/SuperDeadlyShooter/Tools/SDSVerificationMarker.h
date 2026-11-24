#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSVerificationMarker.generated.h"

class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * In-world floor marker actor used to highlight verification stations and display
 * station labels and instructions in the Verification Arena.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSVerificationMarker : public AActor
{
	GENERATED_BODY()

public:
	ASDSVerificationMarker();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;

public:
	/** Configures the marker's color, label, and instruction text and refreshes visuals. */
	UFUNCTION(BlueprintCallable, Category = "SDS|Verification")
	void ConfigureMarker(const FLinearColor& InColor, const FText& InLabel, const FText& InInstruction);

	/** Applies current property values (color, radius, labels) to the marker components. */
	void ApplyMarkerVisuals();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UStaticMeshComponent> FloorRingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UPointLightComponent> PadGlowLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UTextRenderComponent> LabelTextComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SDS|Verification")
	TObjectPtr<UTextRenderComponent> InstructionTextComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Verification")
	FLinearColor PadColor = FLinearColor::Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Verification", meta = (ClampMin = "10.0"))
	float PadRadius = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Verification")
	FText LabelText = FText::FromString(TEXT("STATION 01: FOUNDATION VERIFICATION"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SDS|Verification")
	FText InstructionText = FText::FromString(TEXT("Look ahead at the Status Board"));
};
