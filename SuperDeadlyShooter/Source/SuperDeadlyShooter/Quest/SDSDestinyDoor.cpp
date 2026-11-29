#include "Quest/SDSDestinyDoor.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSGameplayTags.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Quest/SDSDoorUnlockCondition.h"
#include "Quest/SDSKeyDoorUnlockCondition.h"
#include "Quest/SDSSurvivalTimerUnlockCondition.h"
#include "Sound/SoundBase.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UObject/ConstructorHelpers.h"

ASDSDestinyDoor::ASDSDestinyDoor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	DoorFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorFrameMesh"));
	DoorFrameMesh->SetupAttachment(RootScene);
	DoorFrameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DoorHingePivot = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHingePivot"));
	DoorHingePivot->SetupAttachment(RootScene);

	DoorPanelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorPanelMesh"));
	DoorPanelMesh->SetupAttachment(DoorHingePivot);
	DoorPanelMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DoorPanelMesh->SetCollisionResponseToAllChannels(ECR_Block);
	DoorPanelMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	LockIndicatorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockIndicatorMesh"));
	LockIndicatorMesh->SetupAttachment(RootScene);
	LockIndicatorMesh->SetRelativeLocation(FVector(-18.0f, 0.0f, 225.0f));
	LockIndicatorMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.18f));
	LockIndicatorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FrameMeshFinder(TEXT("/Game/Art/Props/SM_DestinyDoorFrame.SM_DestinyDoorFrame"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PanelMeshFinder(TEXT("/Game/Art/Props/SM_DestinyDoor.SM_DestinyDoor"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	if (FrameMeshFinder.Succeeded())
	{
		DoorFrameMesh->SetStaticMesh(FrameMeshFinder.Object);
		DoorFrameMesh->SetRelativeLocation(FVector::ZeroVector);
		DoorFrameMesh->SetRelativeScale3D(FVector::OneVector);
	}
	else if (CubeFinder.Succeeded())
	{
		DoorFrameMesh->SetStaticMesh(CubeFinder.Object);
		DoorFrameMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
		DoorFrameMesh->SetRelativeScale3D(FVector(0.25f, 1.8f, 2.6f));
	}

	if (PanelMeshFinder.Succeeded())
	{
		DoorPanelMesh->SetStaticMesh(PanelMeshFinder.Object);
		DoorHingePivot->SetRelativeLocation(FVector(0.0f, 54.6f, 0.0f));
		DoorPanelMesh->SetRelativeLocation(FVector(0.0f, -54.6f, 0.0f));
		DoorPanelMesh->SetRelativeScale3D(FVector::OneVector);
	}
	else if (CubeFinder.Succeeded())
	{
		DoorPanelMesh->SetStaticMesh(CubeFinder.Object);
		DoorHingePivot->SetRelativeLocation(FVector(0.0f, -75.0f, 0.0f));
		DoorPanelMesh->SetRelativeLocation(FVector(0.0f, 75.0f, 120.0f));
		DoorPanelMesh->SetRelativeScale3D(FVector(0.18f, 1.5f, 2.4f));
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		LockIndicatorMesh->SetStaticMesh(SphereFinder.Object);
	}

	LockIndicatorLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LockIndicatorLight"));
	LockIndicatorLight->SetupAttachment(RootScene);
	LockIndicatorLight->SetRelativeLocation(FVector(-35.0f, 0.0f, 225.0f));
	LockIndicatorLight->SetIntensity(2200.0f);
	LockIndicatorLight->SetAttenuationRadius(240.0f);
	LockIndicatorLight->SetLightColor(FLinearColor(1.0f, 0.1f, 0.1f));

	DoorStatusLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DoorStatusLabel"));
	DoorStatusLabel->SetupAttachment(RootScene);
	DoorStatusLabel->SetRelativeLocation(FVector(-22.0f, 0.0f, 265.0f));
	DoorStatusLabel->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	DoorStatusLabel->SetHorizontalAlignment(EHTA_Center);
	DoorStatusLabel->SetWorldSize(20.0f);
	DoorStatusLabel->SetTextRenderColor(FColor(255, 80, 80));
	DoorStatusLabel->SetText(FText::FromString(TEXT("LOCKED")));

	DoorAuraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DoorAuraComponent"));
	DoorAuraComponent->SetupAttachment(RootScene);
	DoorAuraComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	DoorAuraComponent->bAutoActivate = true;
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> DoorAuraFinder(TEXT("/Game/Art/VFX/NS_DoorAura.NS_DoorAura"));
	if (DoorAuraFinder.Succeeded())
	{
		DoorAuraComponent->SetAsset(DoorAuraFinder.Object);
	}

	USDSKeyDoorUnlockCondition* DefaultKeyCondition = CreateDefaultSubobject<USDSKeyDoorUnlockCondition>(TEXT("DefaultKeyCondition"));
	UnlockConditions.Add(DefaultKeyCondition);

	USDSSurvivalTimerUnlockCondition* DefaultSurvivalCondition = CreateDefaultSubobject<USDSSurvivalTimerUnlockCondition>(TEXT("DefaultSurvivalCondition"));
	UnlockConditions.Add(DefaultSurvivalCondition);

	static ConstructorHelpers::FObjectFinder<USoundBase> UnlockSoundFinder(TEXT("/Game/Audio/Cues/SC_Door_Unlock.SC_Door_Unlock"));
	if (UnlockSoundFinder.Succeeded())
	{
		UnlockSound = UnlockSoundFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> OpenSoundFinder(TEXT("/Game/Audio/Cues/SC_Door_Open.SC_Door_Open"));
	if (OpenSoundFinder.Succeeded())
	{
		OpenSound = OpenSoundFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> LockedSoundFinder(TEXT("/Game/Audio/Cues/SC_Door_Locked.SC_Door_Locked"));
	if (LockedSoundFinder.Succeeded())
	{
		LockedSound = LockedSoundFinder.Object;
	}
}

void ASDSDestinyDoor::BeginPlay()
{
	Super::BeginPlay();

	if (DoorFrameMesh && DoorFrameMesh->GetStaticMesh() && DoorFrameMesh->GetStaticMesh()->GetName() == TEXT("Cube"))
	{
		if (UMaterialInstanceDynamic* FrameMat = DoorFrameMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			FrameMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.12f, 0.12f, 0.14f));
		}
	}

	if (DoorPanelMesh && DoorPanelMesh->GetStaticMesh() && DoorPanelMesh->GetStaticMesh()->GetName() == TEXT("Cube"))
	{
		if (UMaterialInstanceDynamic* PanelMat = DoorPanelMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			PanelMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.28f, 0.22f, 0.16f));
		}
	}

	if (LockIndicatorMesh)
	{
		LockIndicatorMat = LockIndicatorMesh->CreateAndSetMaterialInstanceDynamic(0);
	}

	if (bEnableSurvivalTimer && GetSurvivalTimerRemainingSeconds() < 0.0f)
	{
		UnlockConditions.Add(NewObject<USDSSurvivalTimerUnlockCondition>(this, TEXT("RuntimeSurvivalTimerCondition")));
	}

	for (USDSDoorUnlockCondition* Condition : UnlockConditions)
	{
		if (Condition)
		{
			Condition->ResetCondition();
		}
	}

	UpdateLockVisuals(false);
}

void ASDSDestinyDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsOpened && DoorHingePivot)
	{
		CurrentSwingAngle = FMath::FInterpTo(CurrentSwingAngle, DoorSwingAngle, DeltaTime, DoorSwingSpeed);
		DoorHingePivot->SetRelativeRotation(FRotator(0.0f, CurrentSwingAngle, 0.0f));
		return;
	}

	for (USDSDoorUnlockCondition* Condition : UnlockConditions)
	{
		if (Condition)
		{
			Condition->TickCondition(DeltaTime, this);
		}
	}

	ConditionCheckTimer += DeltaTime;
	if (ConditionCheckTimer >= 0.2f)
	{
		ConditionCheckTimer = 0.0f;

		const UWorld* World = GetWorld();
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;

		const bool bNowUnlocked = EvaluateConditions(PlayerPawn);
		if (bNowUnlocked != bIsUnlocked)
		{
			bIsUnlocked = bNowUnlocked;
			UpdateLockVisuals(bIsUnlocked);
			if (bIsUnlocked && UnlockSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, UnlockSound, GetActorLocation());
			}
		}

		for (const USDSDoorUnlockCondition* Condition : UnlockConditions)
		{
			if (const USDSSurvivalTimerUnlockCondition* TimerCondition = Cast<USDSSurvivalTimerUnlockCondition>(Condition))
			{
				const float Remaining = TimerCondition->GetRemainingSeconds();
				OnSurvivalTimerUpdated.Broadcast(Remaining, Remaining <= 0.0f);
				break;
			}
		}
	}
}

bool ASDSDestinyDoor::CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const
{
	if (bIsOpened)
	{
		OutFailReason = SDSGameplayTags::Interaction_Fail_Locked;
		return false;
	}

	if (!EvaluateConditions(InteractingActor))
	{
		OutFailReason = SDSGameplayTags::Interaction_Fail_MissingItem;
		return false;
	}

	return true;
}

USoundBase* ASDSDestinyDoor::GetInteractionFailSound_Implementation(AActor* InteractingActor, FGameplayTag FailReason) const
{
	return !bIsOpened ? LockedSound.Get() : nullptr;
}

void ASDSDestinyDoor::Interact_Implementation(AActor* InteractingActor)
{
	if (bIsOpened || !EvaluateConditions(InteractingActor))
	{
		if (!bIsOpened && LockedSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, LockedSound, GetActorLocation());
		}
		return;
	}

	bIsOpened = true;
	bIsUnlocked = true;
	UpdateLockVisuals(true);

	if (OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, OpenSound, GetActorLocation());
	}

	if (DoorStatusLabel)
	{
		DoorStatusLabel->SetText(FText::FromString(TEXT("ESCAPED PURGATORY!")));
		DoorStatusLabel->SetTextRenderColor(FColor(120, 255, 120));
	}

	OnPlayerEscapedPurgatory.Broadcast(InteractingActor);

	if (UWorld* World = GetWorld())
	{
		if (ASuperDeadlyShooterGameModeBase* GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>())
		{
			GM->NotifyPlayerEscapedPurgatory(InteractingActor);
		}
	}
}

void ASDSDestinyDoor::ResetDoorState()
{
	bIsOpened = false;
	bIsUnlocked = false;
	CurrentSwingAngle = 0.0f;
	if (DoorHingePivot)
	{
		DoorHingePivot->SetRelativeRotation(FRotator::ZeroRotator);
	}
	for (USDSDoorUnlockCondition* Condition : UnlockConditions)
	{
		if (Condition)
		{
			Condition->ResetCondition();
		}
	}
	UpdateLockVisuals(bIsUnlocked);
	const float Remaining = GetSurvivalTimerRemainingSeconds();
	if (Remaining >= 0.0f)
	{
		OnSurvivalTimerUpdated.Broadcast(Remaining, Remaining <= 0.0f);
	}
}

float ASDSDestinyDoor::GetSurvivalTimerRemainingSeconds() const
{
	for (const USDSDoorUnlockCondition* Condition : UnlockConditions)
	{
		if (const USDSSurvivalTimerUnlockCondition* TimerCondition = Cast<USDSSurvivalTimerUnlockCondition>(Condition))
		{
			return TimerCondition->GetRemainingSeconds();
		}
	}
	return -1.0f;
}

FText ASDSDestinyDoor::GetInteractableDisplayName_Implementation() const
{
	return NSLOCTEXT("SDSQuest", "DestinyDoorName", "Destiny Door");
}

FText ASDSDestinyDoor::GetActionPromptText_Implementation() const
{
	if (bIsOpened)
	{
		return NSLOCTEXT("SDSQuest", "DestinyDoorOpened", "Opened");
	}
	return bIsUnlocked
		? NSLOCTEXT("SDSQuest", "DestinyDoorOpen", "Open")
		: NSLOCTEXT("SDSQuest", "DestinyDoorLocked", "Locked");
}

FText ASDSDestinyDoor::GetInteractionFailMessage_Implementation(AActor* InteractingActor, FGameplayTag FailReason) const
{
	FText FailureText;
	if (!EvaluateConditions(InteractingActor, &FailureText) && !FailureText.IsEmpty())
	{
		return FailureText;
	}

	return NSLOCTEXT("SDSQuest", "DestinyDoorDefaultFail", "Locked");
}

bool ASDSDestinyDoor::EvaluateConditions(const AActor* InteractingActor, FText* OutFirstFailure) const
{
	if (UnlockConditions.Num() == 0)
	{
		return true;
	}

	if (bRequireAllConditions)
	{
		for (const USDSDoorUnlockCondition* Condition : UnlockConditions)
		{
			if (Condition && !Condition->IsConditionMet(InteractingActor))
			{
				if (OutFirstFailure)
				{
					*OutFirstFailure = Condition->GetFailureMessage();
				}
				return false;
			}
		}
		return true;
	}

	FText FirstFailure;
	for (const USDSDoorUnlockCondition* Condition : UnlockConditions)
	{
		if (!Condition)
		{
			continue;
		}
		if (Condition->IsConditionMet(InteractingActor))
		{
			return true;
		}
		if (FirstFailure.IsEmpty())
		{
			FirstFailure = Condition->GetFailureMessage();
		}
	}

	if (OutFirstFailure)
	{
		*OutFirstFailure = FirstFailure;
	}
	return false;
}

void ASDSDestinyDoor::UpdateLockVisuals(bool bUnlocked)
{
	const FLinearColor Color = bUnlocked
		? FLinearColor(0.15f, 1.0f, 0.25f)
		: FLinearColor(1.0f, 0.1f, 0.1f);

	if (LockIndicatorLight)
	{
		LockIndicatorLight->SetLightColor(Color);
	}

	if (LockIndicatorMat)
	{
		LockIndicatorMat->SetVectorParameterValue(TEXT("BaseColor"), Color);
	}

	if (DoorStatusLabel && !bIsOpened)
	{
		DoorStatusLabel->SetText(FText::FromString(bUnlocked ? TEXT("UNLOCKED") : TEXT("LOCKED")));
		DoorStatusLabel->SetTextRenderColor(bUnlocked ? FColor(120, 255, 120) : FColor(255, 80, 80));
	}
}
