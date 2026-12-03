#include "Character/SDSBaseCharacter.h"

#include "AbilitySystem/SDSAbilitySystemComponent.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Combat/SDSDamageHandlerComponent.h"
#include "Combat/SDSHitZoneDataAsset.h"
#include "Core/SDSGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"

ASDSBaseCharacter::ASDSBaseCharacter()
{
	AbilitySystemComponent = CreateDefaultSubobject<USDSAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<USDSAttributeSet>(TEXT("AttributeSet"));
	DamageHandlerComponent = CreateDefaultSubobject<USDSDamageHandlerComponent>(TEXT("DamageHandlerComponent"));
}

UAbilitySystemComponent* ASDSBaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ASDSBaseCharacter::ReceiveDamage_Implementation(
	float DamageAmount,
	FGameplayTag DamageTypeTag,
	AActor* InstigatorActor,
	const FHitResult& HitResult)
{
	if (DamageHandlerComponent)
	{
		DamageHandlerComponent->ApplyDamage(DamageAmount, DamageTypeTag, InstigatorActor, HitResult);
	}
}

bool ASDSBaseCharacter::IsDead_Implementation() const
{
	return DamageHandlerComponent ? DamageHandlerComponent->IsDead() : false;
}

float ASDSBaseCharacter::GetHealthNormalized_Implementation() const
{
	return DamageHandlerComponent ? DamageHandlerComponent->GetHealthNormalized() : 1.0f;
}

void ASDSBaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		AbilitySystemComponent->AddLooseGameplayTag(SDSGameplayTags::State_Alive);

		if (AttributeSet)
		{
			AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(USDSAttributeSet::GetMoveSpeedAttribute())
				.AddUObject(this, &ASDSBaseCharacter::OnMoveSpeedAttributeChanged);
		}
	}

	if (DefaultArchetype)
	{
		ApplyArchetype(DefaultArchetype);
	}
	else if (AttributeSet)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->MaxWalkSpeed = AttributeSet->GetMoveSpeed();
		}
	}
}

void ASDSBaseCharacter::ApplyArchetype(USDSCharacterArchetypeDataAsset* NewArchetype)
{
	if (!NewArchetype || !AttributeSet)
	{
		return;
	}

	ActiveArchetype = NewArchetype;

	if (DamageHandlerComponent && NewArchetype->HitZoneConfigOverride)
	{
		DamageHandlerComponent->HitZoneConfig = NewArchetype->HitZoneConfigOverride;
	}

	const float OldHealth = AttributeSet->GetHealth();
	const float OldMaxHealth = AttributeSet->GetMaxHealth();
	const float OldSpeed = AttributeSet->GetMoveSpeed();

	AttributeSet->SetMaxHealth(NewArchetype->MaxHealth);
	AttributeSet->SetHealth(NewArchetype->MaxHealth);
	AttributeSet->SetMoveSpeed(NewArchetype->MoveSpeed);
	AttributeSet->SetBaseMeleeDamage(NewArchetype->BaseMeleeDamage);
	AttributeSet->SetBaseRangedDamage(NewArchetype->BaseRangedDamage);

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = NewArchetype->MoveSpeed;
	}

	AttributeSet->OnMaxHealthChanged.Broadcast(OldMaxHealth, NewArchetype->MaxHealth);
	AttributeSet->OnHealthChanged.Broadcast(OldHealth, NewArchetype->MaxHealth, NewArchetype->MaxHealth);
	AttributeSet->OnMoveSpeedChanged.Broadcast(OldSpeed, NewArchetype->MoveSpeed);
	OnArchetypeApplied.Broadcast(NewArchetype);
}

void ASDSBaseCharacter::OnMoveSpeedAttributeChanged(const FOnAttributeChangeData& Data)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = Data.NewValue;
	}

	if (AttributeSet)
	{
		AttributeSet->OnMoveSpeedChanged.Broadcast(Data.OldValue, Data.NewValue);
	}
}
