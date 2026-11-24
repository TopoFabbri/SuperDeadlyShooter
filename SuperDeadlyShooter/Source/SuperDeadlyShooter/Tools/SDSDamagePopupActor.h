#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSDamagePopupActor.generated.h"

class UTextRenderComponent;

/**
 * Lightweight 3D floating damage number popup spawned on hit.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSDamagePopupActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSDamagePopupActor();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Verification Arena|Combat")
	void InitDamagePopup(float DamageAmount, FLinearColor Color = FLinearColor::Red);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> PopupText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Popup")
	float FloatSpeed = 65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Popup")
	float LifetimeSeconds = 0.9f;
};
