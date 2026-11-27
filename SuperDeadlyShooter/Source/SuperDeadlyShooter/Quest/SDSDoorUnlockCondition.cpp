#include "Quest/SDSDoorUnlockCondition.h"

bool USDSDoorUnlockCondition::IsConditionMet_Implementation(const AActor* Instigator) const
{
	return false;
}

FText USDSDoorUnlockCondition::GetFailureMessage_Implementation() const
{
	return NSLOCTEXT("SDSQuest", "DefaultDoorLocked", "Locked");
}

FGameplayTag USDSDoorUnlockCondition::GetConditionTag_Implementation() const
{
	return FGameplayTag::EmptyTag;
}
