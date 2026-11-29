// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/SDSInventoryItemPickupActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Inventory/SDSInventoryComponent.h"
#include "Inventory/SDSInventoryItemDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ASDSInventoryItemPickupActor::ASDSInventoryItemPickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	DisplayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayMesh"));
	DisplayMesh->SetupAttachment(RootScene);
	DisplayMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
	DisplayMesh->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.35f));
	DisplayMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(RootScene);
	LabelText->SetRelativeLocation(FVector(0.0f, 0.0f, 85.0f));
	LabelText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	LabelText->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);
	LabelText->SetWorldSize(20.0f);
	LabelText->SetTextRenderColor(FColor::Yellow);

	static ConstructorHelpers::FObjectFinder<USoundBase> PickupSoundFinder(TEXT("/Game/Audio/Cues/SC_Pickup_Item.SC_Pickup_Item"));
	if (PickupSoundFinder.Succeeded())
	{
		PickupSound = PickupSoundFinder.Object;
	}
}

void ASDSInventoryItemPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureItemPickup(ItemData);
}

bool ASDSInventoryItemPickupActor::CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const
{
	return ItemData != nullptr
		&& InteractingActor != nullptr
		&& InteractingActor->FindComponentByClass<USDSInventoryComponent>() != nullptr;
}

void ASDSInventoryItemPickupActor::Interact_Implementation(AActor* InteractingActor)
{
	if (!InteractingActor || !ItemData)
	{
		return;
	}

	if (USDSInventoryComponent* InventoryComp = InteractingActor->FindComponentByClass<USDSInventoryComponent>())
	{
		if (InventoryComp->AddItem(ItemData))
		{
			if (PickupSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
			}
			Destroy();
		}
	}
}

FText ASDSInventoryItemPickupActor::GetInteractableDisplayName_Implementation() const
{
	return ItemData ? ItemData->ItemName : FText::FromString(TEXT("Item"));
}

FText ASDSInventoryItemPickupActor::GetActionPromptText_Implementation() const
{
	return FText::FromString(TEXT("Pick Up"));
}

void ASDSInventoryItemPickupActor::ConfigureItemPickup(USDSInventoryItemDataAsset* InItemData)
{
	ItemData = InItemData;

	if (!ItemData)
	{
		if (LabelText)
		{
			LabelText->SetText(FText::FromString(TEXT("ITEM: NONE")));
		}
		return;
	}

	if (DisplayMesh)
	{
		if (UStaticMesh* LoadedMesh = ItemData->WorldMesh.LoadSynchronous())
		{
			DisplayMesh->SetStaticMesh(LoadedMesh);
		}
		if (UMaterialInstanceDynamic* DynMat = DisplayMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), ItemData->VisualTint);
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), ItemData->VisualTint);
		}
	}

	if (LabelText)
	{
		LabelText->SetText(ItemData->ItemName);
		LabelText->SetTextRenderColor(ItemData->VisualTint.ToFColor(true));
	}
}
