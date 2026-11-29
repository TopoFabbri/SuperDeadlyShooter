// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSWeaponPickupActor.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

ASDSWeaponPickupActor::ASDSWeaponPickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	PedestalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PedestalMesh"));
	PedestalMesh->SetupAttachment(RootScene);
	PedestalMesh->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
	PedestalMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.9f));

	WeaponDisplayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponDisplayMesh"));
	WeaponDisplayMesh->SetupAttachment(RootScene);
	WeaponDisplayMesh->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	WeaponDisplayMesh->SetRelativeScale3D(FVector(0.85f, 0.22f, 0.22f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderAsset.Succeeded())
	{
		PedestalMesh->SetStaticMesh(CylinderAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeAsset.Succeeded())
	{
		WeaponDisplayMesh->SetStaticMesh(CubeAsset.Object);
	}

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(RootScene);
	LabelText->SetRelativeLocation(FVector(0.f, 0.f, 155.f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(24.f);
	LabelText->SetTextRenderColor(FColor::White);
	LabelText->SetText(FText::FromString(TEXT("Weapon Rack")));

	static ConstructorHelpers::FObjectFinder<USoundBase> PickupSoundFinder(TEXT("/Game/Audio/Cues/SC_Weapon_Equip.SC_Weapon_Equip"));
	if (PickupSoundFinder.Succeeded())
	{
		PickupSound = PickupSoundFinder.Object;
	}
}

void ASDSWeaponPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureWeaponPickup(WeaponData, AccentColor);
}

void ASDSWeaponPickupActor::BeginPlay()
{
	Super::BeginPlay();
	ConfigureWeaponPickup(WeaponData, AccentColor);
}

void ASDSWeaponPickupActor::ConfigureWeaponPickup(USDSWeaponDataAsset* InWeaponData, const FLinearColor& InAccentColor)
{
	WeaponData = InWeaponData;
	AccentColor = InAccentColor;

	if (WeaponDisplayMesh)
	{
		if (WeaponData && WeaponData->WeaponMesh)
		{
			WeaponDisplayMesh->SetStaticMesh(WeaponData->WeaponMesh);
			WeaponDisplayMesh->SetRelativeScale3D(FVector::OneVector);
			WeaponDisplayMesh->EmptyOverrideMaterials();
		}
		else
		{
			if (UStaticMesh* FallbackCube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
			{
				WeaponDisplayMesh->SetStaticMesh(FallbackCube);
				WeaponDisplayMesh->SetRelativeScale3D(FVector(0.85f, 0.22f, 0.22f));
			}
			if (UMaterialInstanceDynamic* DynMat = WeaponDisplayMesh->CreateAndSetMaterialInstanceDynamic(0))
			{
				DynMat->SetVectorParameterValue(TEXT("BaseColor"), AccentColor);
				DynMat->SetVectorParameterValue(TEXT("Color"), AccentColor);
			}
		}
	}

	if (LabelText && WeaponData)
	{
		LabelText->SetText(WeaponData->WeaponName);
	}
}

bool ASDSWeaponPickupActor::CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const
{
	OutFailReason = FGameplayTag();
	return WeaponData != nullptr
		&& InteractingActor != nullptr
		&& InteractingActor->FindComponentByClass<USDSWeaponEquipmentComponent>() != nullptr;
}

void ASDSWeaponPickupActor::Interact_Implementation(AActor* InteractingActor)
{
	if (!WeaponData || !InteractingActor)
	{
		return;
	}

	if (USDSWeaponEquipmentComponent* Equipment = InteractingActor->FindComponentByClass<USDSWeaponEquipmentComponent>())
	{
		USDSWeaponDataAsset* NewWeapon = WeaponData;
		USDSWeaponDataAsset* PreviousWeapon = nullptr;

		if (bSwapWithEquippedWeapon && NewWeapon)
		{
			PreviousWeapon = Equipment->GetWeaponInSlot(NewWeapon->SlotTag);
		}

		Equipment->EquipWeapon(NewWeapon, true);

		if (USoundBase* SoundToPlay = (NewWeapon && NewWeapon->EquipSound) ? NewWeapon->EquipSound.Get() : PickupSound.Get())
		{
			UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, GetActorLocation());
		}

		if (bSwapWithEquippedWeapon && PreviousWeapon && PreviousWeapon != NewWeapon)
		{
			ConfigureWeaponPickup(PreviousWeapon, AccentColor);
		}
	}
}

FText ASDSWeaponPickupActor::GetInteractableDisplayName_Implementation() const
{
	return WeaponData ? WeaponData->WeaponName : FText::FromString(TEXT("Weapon"));
}

FText ASDSWeaponPickupActor::GetActionPromptText_Implementation() const
{
	return FText::FromString(TEXT("Equip"));
}
