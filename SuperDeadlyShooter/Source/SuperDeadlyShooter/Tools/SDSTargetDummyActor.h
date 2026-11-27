#pragma once

#include "CoreMinimal.h"
#include "Combat/SDSDamageableInterface.h"
#include "GameFramework/Actor.h"
#include "SDSTargetDummyActor.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class USDSDamageHandlerComponent;

/**
 * Station 04 Target Dummy (HP: 100) with overhead 3D health readout, hit-flash, and collapse-on-death.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSTargetDummyActor : public AActor, public ISDSDamageableInterface
{
	GENERATED_BODY()

public:
	ASDSTargetDummyActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	// ISDSDamageableInterface
	virtual void ReceiveDamage_Implementation(float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor, const FHitResult& HitResult) override;
	virtual bool IsDead_Implementation() const override;
	virtual float GetHealthNormalized_Implementation() const override;

	UFUNCTION(BlueprintPure, Category = "Verification Arena|Combat")
	USDSDamageHandlerComponent* GetDamageHandlerComponent() const { return DamageHandlerComponent; }

	UFUNCTION(BlueprintCallable, Category = "Verification Arena|Combat")
	void ConfigureTarget(float NewMaxHealth, const FLinearColor& BodyColor, const FString& TargetLabel);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleDamageTaken(AActor* Victim, float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor);

	UFUNCTION()
	void HandleCharacterDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag);

	void UpdateHealthDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> OverheadHealthText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USDSDamageHandlerComponent> DamageHandlerComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat")
	float InitialMaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat")
	FLinearColor BodyColor = FLinearColor(0.85f, 0.15f, 0.15f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Verification Arena|Combat")
	FString TargetLabel;
};
