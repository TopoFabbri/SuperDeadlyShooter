#include "Quest/SDSKeyPickupActor.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSGameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ASDSKeyPickupActor::ASDSKeyPickupActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	PedestalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PedestalMesh"));
	PedestalMesh->SetupAttachment(RootScene);
	PedestalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 45.0f));
	PedestalMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.9f));

	KeyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KeyMesh"));
	KeyMesh->SetupAttachment(RootScene);
	KeyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, BaseKeyZ));
	KeyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	KeyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	KeyMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		PedestalMesh->SetStaticMesh(CylinderFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> KeyAssetFinder(TEXT("/Game/Art/Props/SM_Key_0001.SM_Key_0001"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (KeyAssetFinder.Succeeded())
	{
		KeyMesh->SetStaticMesh(KeyAssetFinder.Object);
		KeyMesh->SetRelativeScale3D(FVector::OneVector);
	}
	else if (CubeFinder.Succeeded())
	{
		KeyMesh->SetStaticMesh(CubeFinder.Object);
		KeyMesh->SetRelativeScale3D(FVector(0.35f, 0.14f, 0.65f));
	}

	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
	KeyLight->SetupAttachment(RootScene);
	KeyLight->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
	KeyLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.2f));
	KeyLight->SetIntensity(2500.0f);
	KeyLight->SetAttenuationRadius(260.0f);

	KeyLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("KeyLabel"));
	KeyLabel->SetupAttachment(RootScene);
	KeyLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
	KeyLabel->SetHorizontalAlignment(EHTA_Center);
	KeyLabel->SetWorldSize(18.0f);
	KeyLabel->SetTextRenderColor(FColor(255, 215, 64));
	KeyLabel->SetText(FText::FromString(TEXT("Key_asset_0001")));

	KeyTag = SDSGameplayTags::Item_Key_0001;
	DisplayName = NSLOCTEXT("SDSQuest", "KeyDisplayName", "Key_asset_0001");
	ActionPromptText = NSLOCTEXT("SDSQuest", "KeyActionPrompt", "Collect");

	static ConstructorHelpers::FObjectFinder<USoundBase> PickupSoundFinder(TEXT("/Game/Audio/Cues/SC_Pickup_Item.SC_Pickup_Item"));
	if (PickupSoundFinder.Succeeded())
	{
		PickupSound = PickupSoundFinder.Object;
	}
}

void ASDSKeyPickupActor::BeginPlay()
{
	Super::BeginPlay();

	if (PedestalMesh)
	{
		if (UMaterialInstanceDynamic* PedestalMat = PedestalMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			PedestalMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.45f, 0.35f, 0.08f));
		}
	}

	if (KeyMesh && KeyMesh->GetStaticMesh() && KeyMesh->GetStaticMesh()->GetName() == TEXT("Cube"))
	{
		if (UMaterialInstanceDynamic* KeyMat = KeyMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			KeyMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.0f, 0.82f, 0.12f));
		}
	}
}

void ASDSKeyPickupActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsCollected && KeyMesh)
	{
		BobTime += DeltaTime;
		const float ZOffset = FMath::Sin(BobTime * 2.5f) * 8.0f;
		KeyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, BaseKeyZ + ZOffset));
		KeyMesh->AddRelativeRotation(FRotator(0.0f, 90.0f * DeltaTime, 0.0f));
	}
}

bool ASDSKeyPickupActor::CanInteract_Implementation(AActor* InteractingActor, FGameplayTag& OutFailReason) const
{
	if (bIsCollected)
	{
		OutFailReason = SDSGameplayTags::Interaction_Fail_Locked;
		return false;
	}

	return true;
}

void ASDSKeyPickupActor::Interact_Implementation(AActor* InteractingActor)
{
	if (bIsCollected)
	{
		return;
	}

	if (InteractingActor)
	{
		if (IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(InteractingActor))
		{
			if (UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent())
			{
				if (KeyTag.IsValid())
				{
					ASC->AddLooseGameplayTag(KeyTag);
				}
			}
		}
	}

	bIsCollected = true;

	if (PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	}

	if (KeyMesh)
	{
		KeyMesh->SetVisibility(false);
		KeyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (KeyLight)
	{
		KeyLight->SetIntensity(0.0f);
	}

	if (KeyLabel)
	{
		KeyLabel->SetText(FText::FromString(TEXT("COLLECTED")));
		KeyLabel->SetTextRenderColor(FColor(140, 255, 140));
	}

	OnKeyCollected.Broadcast(InteractingActor, KeyTag);
}

FText ASDSKeyPickupActor::GetInteractableDisplayName_Implementation() const
{
	return DisplayName;
}

FText ASDSKeyPickupActor::GetActionPromptText_Implementation() const
{
	return bIsCollected ? NSLOCTEXT("SDSQuest", "KeyCollectedPrompt", "Collected") : ActionPromptText;
}
