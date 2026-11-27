#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Combat/SDSDamageableInterface.h"
#include "GameFramework/Character.h"
#include "GameplayEffectTypes.h"
#include "SDSBaseCharacter.generated.h"

class USDSAbilitySystemComponent;
class USDSAttributeSet;
class USDSCharacterArchetypeDataAsset;
class USDSDamageHandlerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSDSArchetypeAppliedSignature, USDSCharacterArchetypeDataAsset*, AppliedArchetype);

/**
 * Shared base character for Bob (Player) and Enemies.
 * Owns GAS AbilitySystemComponent + AttributeSet and initializes attributes from USDSCharacterArchetypeDataAsset.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSBaseCharacter : public ACharacter, public IAbilitySystemInterface, public ISDSDamageableInterface
{
	GENERATED_BODY()

public:
	ASDSBaseCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "GAS")
	USDSAbilitySystemComponent* GetSDSAbilitySystemComponent() const { return AbilitySystemComponent; }

	UFUNCTION(BlueprintPure, Category = "GAS")
	USDSAttributeSet* GetAttributeSet() const { return AttributeSet; }

	UFUNCTION(BlueprintPure, Category = "Combat|Damage")
	USDSDamageHandlerComponent* GetDamageHandlerComponent() const { return DamageHandlerComponent; }

	// ISDSDamageableInterface
	virtual void ReceiveDamage_Implementation(float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor, const FHitResult& HitResult) override;
	virtual bool IsDead_Implementation() const override;
	virtual float GetHealthNormalized_Implementation() const override;

	UFUNCTION(BlueprintPure, Category = "Archetype")
	USDSCharacterArchetypeDataAsset* GetActiveArchetype() const { return ActiveArchetype; }

	/** Applies an archetype's MaxHealth, MoveSpeed, BaseMeleeDamage, BaseRangedDamage, and syncs movement speed. */
	UFUNCTION(BlueprintCallable, Category = "Archetype")
	void SetDefaultArchetype(USDSCharacterArchetypeDataAsset* InArchetype) { DefaultArchetype = InArchetype; }

	UFUNCTION(BlueprintCallable, Category = "Archetype")
	virtual void ApplyArchetype(USDSCharacterArchetypeDataAsset* NewArchetype);

	UPROPERTY(BlueprintAssignable, Category = "Archetype")
	FSDSArchetypeAppliedSignature OnArchetypeApplied;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<USDSAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<USDSAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Damage")
	TObjectPtr<USDSDamageHandlerComponent> DamageHandlerComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Archetype")
	TObjectPtr<USDSCharacterArchetypeDataAsset> DefaultArchetype;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Archetype")
	TObjectPtr<USDSCharacterArchetypeDataAsset> ActiveArchetype;

	void OnMoveSpeedAttributeChanged(const FOnAttributeChangeData& Data);
};
