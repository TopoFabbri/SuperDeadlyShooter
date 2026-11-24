#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "SDSAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSDSSimpleHealthChangedSignature, float, OldValue, float, NewValue, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSDSSimpleAttributeChangedSignature, float, OldValue, float, NewValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSDSOutOfHealthSignature, AActor*, Victim, AActor*, Instigator);

/**
 * Core GAS AttributeSet for SuperDeadlyShooter characters (Player & Enemies).
 * Holds Health, MaxHealth, MoveSpeed, BaseMeleeDamage, and BaseRangedDamage.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	USDSAttributeSet();

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(USDSAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Health")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(USDSAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Movement")
	FGameplayAttributeData MoveSpeed;
	ATTRIBUTE_ACCESSORS(USDSAttributeSet, MoveSpeed)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData BaseMeleeDamage;
	ATTRIBUTE_ACCESSORS(USDSAttributeSet, BaseMeleeDamage)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Combat")
	FGameplayAttributeData BaseRangedDamage;
	ATTRIBUTE_ACCESSORS(USDSAttributeSet, BaseRangedDamage)

	UPROPERTY(BlueprintAssignable, Category = "Attributes|Events")
	FSDSSimpleHealthChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Attributes|Events")
	FSDSSimpleAttributeChangedSignature OnMaxHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Attributes|Events")
	FSDSSimpleAttributeChangedSignature OnMoveSpeedChanged;

	UPROPERTY(BlueprintAssignable, Category = "Attributes|Events")
	FSDSOutOfHealthSignature OnOutOfHealth;

private:
	bool bOutOfHealthBroadcasted = false;
};
