// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSKillScoreButtonActor.h"

#include "Combat/SDSDamageableInterface.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSGameplayTags.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Quest/SDSDestinyDoor.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UObject/ConstructorHelpers.h"

ASDSKillScoreButtonActor::ASDSKillScoreButtonActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	ButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ButtonMesh"));
	ButtonMesh->SetupAttachment(RootScene);
	ButtonMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	ButtonMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 1.1f));
	ButtonMesh->SetCollisionProfileName(TEXT("BlockAll"));
	ButtonMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ButtonMesh->SetCollisionResponseToAllChannels(ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshAsset.Succeeded())
	{
		ButtonMesh->SetStaticMesh(CubeMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMaterialAsset.Succeeded())
	{
		ButtonMesh->SetMaterial(0, BasicShapeMaterialAsset.Object);
	}

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(RootScene);
	LabelText->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(18.0f);
	LabelText->SetTextRenderColor(FColor::White);
}

void ASDSKillScoreButtonActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyVisuals();
}

void ASDSKillScoreButtonActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyVisuals();
}

void ASDSKillScoreButtonActor::ConfigureButton(
	ESDSKillScoreButtonMode InMode,
	int32 InTargetKills,
	const FText& InDisplayName,
	const FLinearColor& InColor,
	ASDSDestinyDoor* InLinkedDoor)
{
	ButtonMode = InMode;
	TargetKillCount = InTargetKills;
	ButtonDisplayName = InDisplayName;
	ButtonColor = InColor;
	LinkedDestinyDoor = InLinkedDoor;

	ApplyVisuals();
}

bool ASDSKillScoreButtonActor::CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const
{
	return true;
}

void ASDSKillScoreButtonActor::Interact_Implementation(AActor* InteractingActor)
{
	if (ButtonMode == ESDSKillScoreButtonMode::SetKills)
	{
		if (UWorld* World = GetWorld())
		{
			if (ASuperDeadlyShooterGameModeBase* GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>())
			{
				GM->SetEnemyKillCount(TargetKillCount);
			}
		}

		if (LinkedDestinyDoor)
		{
			LinkedDestinyDoor->ResetDoorState();
		}
	}
	else if (ButtonMode == ESDSKillScoreButtonMode::TriggerPlayerDeath)
	{
		if (InteractingActor && InteractingActor->GetClass()->ImplementsInterface(USDSDamageableInterface::StaticClass()))
		{
			ISDSDamageableInterface::Execute_ReceiveDamage(
				InteractingActor,
				9999.0f,
				SDSGameplayTags::Damage_Type_Melee,
				this,
				FHitResult()
			);
		}
	}
}

FText ASDSKillScoreButtonActor::GetInteractableDisplayName_Implementation() const
{
	return ButtonDisplayName;
}

FText ASDSKillScoreButtonActor::GetActionPromptText_Implementation() const
{
	return ActionPromptText;
}

FText ASDSKillScoreButtonActor::GetInteractionFailMessage_Implementation(AActor* InteractingActor, FGameplayTag FailReason) const
{
	return FText::GetEmpty();
}

void ASDSKillScoreButtonActor::ApplyVisuals()
{
	if (ButtonMesh)
	{
		if (UMaterialInterface* CurrentMaterial = ButtonMesh->GetMaterial(0))
		{
			UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(CurrentMaterial);
			if (!DynamicMaterial)
			{
				DynamicMaterial = ButtonMesh->CreateDynamicMaterialInstance(0, CurrentMaterial);
			}

			if (DynamicMaterial)
			{
				DynamicMaterial->SetVectorParameterValue(TEXT("Color"), ButtonColor);
				DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), ButtonColor);
			}
		}
	}

	if (LabelText)
	{
		LabelText->SetText(ButtonDisplayName);
	}
}
