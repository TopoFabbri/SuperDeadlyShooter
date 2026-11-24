#include "AbilitySystem/SDSAttributeSet.h"

#include "GameplayEffectExtension.h"

USDSAttributeSet::USDSAttributeSet()
{
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitMoveSpeed(600.f);
	InitBaseMeleeDamage(25.f);
	InitBaseRangedDamage(15.f);
}

void USDSAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Max(1.f, NewValue);
	}
	else if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetMoveSpeedAttribute())
	{
		NewValue = FMath::Max(0.f, NewValue);
	}
}

void USDSAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const float OldHealth = GetHealth();
		const float ClampedHealth = FMath::Clamp(OldHealth, 0.f, GetMaxHealth());
		SetHealth(ClampedHealth);

		OnHealthChanged.Broadcast(OldHealth, ClampedHealth, GetMaxHealth());

		if (ClampedHealth <= 0.f && !bOutOfHealthBroadcasted)
		{
			bOutOfHealthBroadcasted = true;
			AActor* Victim = GetOwningActor();
			AActor* Instigator = Data.EffectSpec.GetContext().GetInstigator();
			OnOutOfHealth.Broadcast(Victim, Instigator);
		}
		else if (ClampedHealth > 0.f)
		{
			bOutOfHealthBroadcasted = false;
		}
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute())
	{
		const float ClampedMax = FMath::Max(1.f, GetMaxHealth());
		SetMaxHealth(ClampedMax);
		OnMaxHealthChanged.Broadcast(ClampedMax, ClampedMax);
	}
	else if (Data.EvaluatedData.Attribute == GetMoveSpeedAttribute())
	{
		const float ClampedSpeed = FMath::Max(0.f, GetMoveSpeed());
		SetMoveSpeed(ClampedSpeed);
		OnMoveSpeedChanged.Broadcast(ClampedSpeed, ClampedSpeed);
	}
}
