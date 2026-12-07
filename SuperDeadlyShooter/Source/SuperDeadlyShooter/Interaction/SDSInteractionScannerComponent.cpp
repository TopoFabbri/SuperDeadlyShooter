#include "Interaction/SDSInteractionScannerComponent.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/SDSInteractableComponent.h"
#include "Interaction/SDSInteractableInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

USDSInteractionScannerComponent::USDSInteractionScannerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;

	static ConstructorHelpers::FObjectFinder<USoundBase> FailSoundFinder(TEXT("/Game/Audio/Cues/SC_Interact_Fail.SC_Interact_Fail"));
	if (FailSoundFinder.Succeeded())
	{
		DefaultInteractFailSound = FailSoundFinder.Object;
	}
}

void USDSInteractionScannerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocusFromTrace();
}

void USDSInteractionScannerComponent::UpdateFocusFromTrace()
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	FVector ViewLocation = OwnerActor->GetActorLocation();
	FRotator ViewRotation = OwnerActor->GetActorRotation();

	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		if (const APlayerController* PC = Cast<APlayerController>(OwnerPawn->GetController()))
		{
			PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		}
	}

	const FVector ViewDir = ViewRotation.Vector();
	const float StartOffset = FMath::Max(0.f, FVector::DotProduct(OwnerActor->GetActorLocation() - ViewLocation, ViewDir));
	const FVector TraceStart = ViewLocation + ViewDir * StartOffset;
	const FVector TraceEnd = TraceStart + ViewDir * InteractionDistance;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SDSInteractionTrace), false, OwnerActor);

	FHitResult HitResult;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, TraceChannel, QueryParams);

	UObject* NewTarget = bHit ? ResolveInteractableFromActor(HitResult.GetActor()) : nullptr;

	if (NewTarget)
	{
		const FText DisplayName = ISDSInteractableInterface::Execute_GetInteractableDisplayName(NewTarget);
		const FText ActionPrompt = ISDSInteractableInterface::Execute_GetActionPromptText(NewTarget);

		if (FocusedInteractable.Get() != NewTarget || !bHadFocusedTarget ||
			!LastDisplayName.EqualTo(DisplayName) || !LastActionPrompt.EqualTo(ActionPrompt))
		{
			FocusedInteractable = NewTarget;
			BroadcastFocusState(true, DisplayName, ActionPrompt);
		}
	}
	else if (bHadFocusedTarget)
	{
		FocusedInteractable.Reset();
		BroadcastFocusState(false, FText::GetEmpty(), FText::GetEmpty());
	}
}

bool USDSInteractionScannerComponent::TryInteract()
{
	UObject* Target = FocusedInteractable.Get();
	if (!Target)
	{
		return false;
	}

	FGameplayTag FailReason;
	if (!ISDSInteractableInterface::Execute_CanInteract(Target, GetOwner(), FailReason))
	{
		const FText FailMsg = ISDSInteractableInterface::Execute_GetInteractionFailMessage(Target, GetOwner(), FailReason);
		if (!FailMsg.IsEmpty())
		{
			OnInteractionFeedback.Broadcast(FailMsg);
		}
		USoundBase* FailSound = ISDSInteractableInterface::Execute_GetInteractionFailSound(Target, GetOwner(), FailReason);
		if (!FailSound)
		{
			FailSound = DefaultInteractFailSound.Get();
		}
		if (FailSound)
		{
			FVector SoundLoc = FVector::ZeroVector;
			if (const AActor* TargetActor = Cast<AActor>(Target))
			{
				SoundLoc = TargetActor->GetActorLocation();
			}
			else if (const UActorComponent* TargetComp = Cast<UActorComponent>(Target))
			{
				if (const AActor* CompOwner = TargetComp->GetOwner())
				{
					SoundLoc = CompOwner->GetActorLocation();
				}
			}
			else if (const AActor* OwnerActor = GetOwner())
			{
				SoundLoc = OwnerActor->GetActorLocation();
			}
			UGameplayStatics::PlaySoundAtLocation(this, FailSound, SoundLoc);
		}
		return false;
	}

	ISDSInteractableInterface::Execute_Interact(Target, GetOwner());

	// Refresh prompt immediately so toggle actions (e.g. Open -> Close) update without looking away.
	const FText DisplayName = ISDSInteractableInterface::Execute_GetInteractableDisplayName(Target);
	const FText ActionPrompt = ISDSInteractableInterface::Execute_GetActionPromptText(Target);
	BroadcastFocusState(true, DisplayName, ActionPrompt);

	return true;
}

UObject* USDSInteractionScannerComponent::ResolveInteractableFromActor(AActor* HitActor) const
{
	if (!HitActor)
	{
		return nullptr;
	}

	if (HitActor->GetClass()->ImplementsInterface(USDSInteractableInterface::StaticClass()))
	{
		return HitActor;
	}

	return HitActor->FindComponentByInterface(USDSInteractableInterface::StaticClass());
}

void USDSInteractionScannerComponent::BroadcastFocusState(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt)
{
	bHadFocusedTarget = bHasTarget;
	LastDisplayName = DisplayName;
	LastActionPrompt = ActionPrompt;
	OnFocusedInteractableChanged.Broadcast(bHasTarget, DisplayName, ActionPrompt);
}
