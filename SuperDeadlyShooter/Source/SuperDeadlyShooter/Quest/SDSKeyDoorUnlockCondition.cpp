#include "Quest/SDSKeyDoorUnlockCondition.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Core/SDSGameplayTags.h"

USDSKeyDoorUnlockCondition::USDSKeyDoorUnlockCondition()
{
	RequiredKeyTag = SDSGameplayTags::Item_Key_0001;
	MissingKeyMessage = NSLOCTEXT("SDSQuest", "MissingKey0001", "Locked - Requires Key_asset_0001");
}

bool USDSKeyDoorUnlockCondition::IsConditionMet_Implementation(const AActor* Instigator) const
{
	if (!Instigator || !RequiredKeyTag.IsValid())
	{
		return false;
	}

	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Instigator))
	{
		if (const UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent())
		{
			return ASC->HasMatchingGameplayTag(RequiredKeyTag);
		}
	}

	return false;
}

FText USDSKeyDoorUnlockCondition::GetFailureMessage_Implementation() const
{
	return MissingKeyMessage;
}

FGameplayTag USDSKeyDoorUnlockCondition::GetConditionTag_Implementation() const
{
	return SDSGameplayTags::Quest_Door_Key;
}
