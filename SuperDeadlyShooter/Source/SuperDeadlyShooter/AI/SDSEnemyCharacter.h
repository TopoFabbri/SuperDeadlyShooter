#pragma once

#include "CoreMinimal.h"
#include "Character/SDSBaseCharacter.h"
#include "SDSEnemyCharacter.generated.h"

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

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|AI")
	TObjectPtr<USDSEnemyAIComponent> EnemyAIComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Loot")
	TObjectPtr<USDSLootDropComponent> LootDropComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visuals")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Visuals")
	TObjectPtr<UTextRenderComponent> OverheadLabel;
};
