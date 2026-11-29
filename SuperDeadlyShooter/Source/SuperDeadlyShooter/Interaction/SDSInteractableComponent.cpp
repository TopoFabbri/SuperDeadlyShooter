#include "Interaction/SDSInteractableComponent.h"

#include "Core/SDSGameplayTags.h"
#include "Inventory/SDSInventoryComponent.h"
#include "Inventory/SDSInventoryItemDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

USDSInteractableComponent::USDSInteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<USoundBase> SuccessSoundFinder(TEXT("/Game/Audio/Cues/SC_Interact_Success.SC_Interact_Success"));
	if (SuccessSoundFinder.Succeeded())
	{
		InteractSuccessSound = SuccessSoundFinder.Object;
	}
}

void USDSInteractableComponent::BeginPlay()
{
	Super::BeginPlay();
	CaptureInitialTransform();
}

void USDSInteractableComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!TargetComponentToMove)
	{
		SetComponentTickEnabled(false);
		return;
	}

	const FVector TargetLocation = bIsActivated
		? InitialRelativeLocation + ActivatedRelativeLocationOffset
		: InitialRelativeLocation;
	const FRotator TargetRotation = bIsActivated
		? InitialRelativeRotation + ActivatedRelativeRotationOffset
		: InitialRelativeRotation;

	const FVector CurrentLocation = TargetComponentToMove->GetRelativeLocation();
	const FRotator CurrentRotation = TargetComponentToMove->GetRelativeRotation();

	const FVector NewLocation = FMath::VInterpTo(CurrentLocation, TargetLocation, DeltaTime, InterpSpeed);
	const FRotator NewRotation = FMath::RInterpTo(CurrentRotation, TargetRotation, DeltaTime, InterpSpeed);

	TargetComponentToMove->SetRelativeLocationAndRotation(NewLocation, NewRotation);

	const bool bLocationDone = NewLocation.Equals(TargetLocation, 0.05f);
	const bool bRotationDone = NewRotation.Equals(TargetRotation, 0.05f);
	if (bLocationDone && bRotationDone)
	{
		TargetComponentToMove->SetRelativeLocationAndRotation(TargetLocation, TargetRotation);
		SetComponentTickEnabled(false);
	}
}

bool USDSInteractableComponent::CanInteract_Implementation(AActor* Instigator, FGameplayTag& OutFailReason) const
{
	if (bRequiresExternalActivation)
	{
		OutFailReason = SDSGameplayTags::Interaction_Fail_Locked;
		return false;
	}

	if (RequiredEquippedItemTag.IsValid())
	{
		const USDSInventoryComponent* InventoryComp = Instigator ? Instigator->FindComponentByClass<USDSInventoryComponent>() : nullptr;
		const USDSInventoryItemDataAsset* Equipped = InventoryComp ? InventoryComp->GetCurrentEquippedObject() : nullptr;
		if (!Equipped || !Equipped->ItemTag.MatchesTagExact(RequiredEquippedItemTag))
		{
			OutFailReason = SDSGameplayTags::Interaction_Fail_MissingItem;
			return false;
		}
	}

	OutFailReason = FGameplayTag::EmptyTag;
	return true;
}

void USDSInteractableComponent::Interact_Implementation(AActor* Instigator)
{
	if (!bCanToggleOnOff && bIsActivated)
	{
		return;
	}

	if (bConsumeEquippedItemOnSuccess && RequiredEquippedItemTag.IsValid())
	{
		if (USDSInventoryComponent* InventoryComp = Instigator ? Instigator->FindComponentByClass<USDSInventoryComponent>() : nullptr)
		{
			if (const USDSInventoryItemDataAsset* Equipped = InventoryComp->GetCurrentEquippedObject())
			{
				if (Equipped->bConsumeOnUse)
				{
					InventoryComp->ConsumeCurrentObject();
				}
			}
		}
	}

	ActivateFromLink(Instigator);

	for (AActor* LinkedActor : LinkedTargetActorsToActivate)
	{
		if (LinkedActor)
		{
			if (USDSInteractableComponent* LinkedComp = LinkedActor->FindComponentByClass<USDSInteractableComponent>())
			{
				LinkedComp->ActivateFromLink(Instigator);
			}
		}
	}
}

void USDSInteractableComponent::ActivateFromLink(AActor* Instigator)
{
	if (!bCanToggleOnOff && bIsActivated)
	{
		return;
	}

	if (!bHasCapturedInitialTransform)
	{
		CaptureInitialTransform();
	}

	bIsActivated = bCanToggleOnOff ? !bIsActivated : true;

	if (TargetComponentToMove)
	{
		SetComponentTickEnabled(true);
	}

	if (InteractSuccessSound)
	{
		if (const AActor* OwnerActor = GetOwner())
		{
			UGameplayStatics::PlaySoundAtLocation(this, InteractSuccessSound, OwnerActor->GetActorLocation());
		}
	}

	OnInteracted.Broadcast(Instigator, bIsActivated);
}

FText USDSInteractableComponent::GetInteractableDisplayName_Implementation() const
{
	return InteractableDisplayName;
}

FText USDSInteractableComponent::GetActionPromptText_Implementation() const
{
	if (bCanToggleOnOff && bIsActivated && !ActivatedActionPromptText.IsEmpty())
	{
		return ActivatedActionPromptText;
	}
	return ActionPromptText;
}

void USDSInteractableComponent::SetTargetComponentToMove(USceneComponent* InTarget)
{
	TargetComponentToMove = InTarget;
	bHasCapturedInitialTransform = false;
	CaptureInitialTransform();
}

void USDSInteractableComponent::CaptureInitialTransform()
{
	if (TargetComponentToMove && !bHasCapturedInitialTransform)
	{
		InitialRelativeLocation = TargetComponentToMove->GetRelativeLocation();
		InitialRelativeRotation = TargetComponentToMove->GetRelativeRotation();
		bHasCapturedInitialTransform = true;
	}
}

FText USDSInteractableComponent::GetInteractionFailMessage_Implementation(AActor* Instigator, FGameplayTag FailReason) const
{
	if (RequiredEquippedItemTag.IsValid())
	{
		const USDSInventoryComponent* InventoryComp = Instigator ? Instigator->FindComponentByClass<USDSInventoryComponent>() : nullptr;
		const USDSInventoryItemDataAsset* Equipped = InventoryComp ? InventoryComp->GetCurrentEquippedObject() : nullptr;
		if (Equipped)
		{
			return FText::Format(
				NSLOCTEXT("SDSInteraction", "IncompatibleObjectFail", "Incompatible Object: {0} cannot be used with {1}"),
				Equipped->ItemName,
				InteractableDisplayName);
		}

		return FText::Format(
			NSLOCTEXT("SDSInteraction", "NoObjectEquippedFail", "No Object Equipped: Cannot use {0}"),
			InteractableDisplayName);
	}

	return WrongCombinationText;
}
