#pragma once

#include "CoreMinimal.h"
#include "Character/SDSBaseCharacter.h"
#include "SDSEnemyCharacter.generated.h"

class UAnimInstance;
class UAnimMontage;
class USDSEnemyAIComponent;
class USDSLootDropComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Enemy character using USDSCharacterArchetypeDataAsset / USDSEnemyArchetypeDataAsset,
 * USDSEnemyAIComponent, ASDSEnemyAIController, and USDSLootDropComponent.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSEnemyCharacter : public ASDSBaseCharacter
{
	GENERATED_BODY()

public:
	ASDSEnemyCharacter();

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	USDSEnemyAIComponent* GetEnemyAIComponent() const { return EnemyAIComponent; }

	UFUNCTION(BlueprintPure, Category = "Enemy|Loot")
	USDSLootDropComponent* GetLootDropComponent() const { return LootDropComponent; }

	virtual void ApplyArchetype(USDSCharacterArchetypeDataAsset* NewArchetype) override;

	UFUNCTION(BlueprintCallable, Category = "Enemy|Visuals")
	void PlayMeleeTelegraph();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Visuals")
	void PlayMeleeStrikeFeedback();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Visuals")
	void PlayRangedFireFeedback();

	UFUNCTION(BlueprintCallable, Category = "Enemy|Visuals")
	void ResetBodyVisuals();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleEnemyHealthChanged(float OldHealth, float NewHealth, float MaxHealth);

	UFUNCTION()
	void HandleEnemyDamageTaken(AActor* Victim, float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor);

	UFUNCTION()
	void HandleEnemyDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> SharedAnimBPClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> MeleeMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> RangedFireMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	FVector BaseBodyScale = FVector(0.7f, 0.7f, 1.5f);
	FLinearColor BaseBodyColor = FLinearColor::Red;
	FText CachedArchetypeName = FText::FromString(TEXT("ENEMY"));
	FTimerHandle StrikeFeedbackTimerHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	TObjectPtr<USDSEnemyAIComponent> EnemyAIComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Loot")
	TObjectPtr<USDSLootDropComponent> LootDropComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visuals")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visuals")
	TObjectPtr<UTextRenderComponent> OverheadLabel;
};
