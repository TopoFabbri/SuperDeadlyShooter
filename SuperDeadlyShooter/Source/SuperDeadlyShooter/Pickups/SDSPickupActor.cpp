#include "Pickups/SDSPickupActor.h"

#include "Combat/SDSDamageHandlerComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Pickups/SDSPickupDataAsset.h"
#include "SuperDeadlyShooter.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

ASDSPickupActor::ASDSPickupActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	ProximitySphere = CreateDefaultSubobject<USphereComponent>(TEXT("ProximitySphere"));
	ProximitySphere->SetupAttachment(SceneRoot);
	ProximitySphere->SetSphereRadius(140.0f);
	ProximitySphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ProximitySphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	ProximitySphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ProximitySphere->SetGenerateOverlapEvents(true);

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(SceneRoot);
	PickupMesh->SetRelativeLocation(BaseMeshRelativeLocation);
	PickupMesh->SetRelativeScale3D(FVector(0.45f));
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		PickupMesh->SetStaticMesh(CubeFinder.Object);
	}

	FloatingLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FloatingLabel"));
	FloatingLabel->SetupAttachment(SceneRoot);
	FloatingLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	FloatingLabel->SetHorizontalAlignment(EHTA_Center);
	FloatingLabel->SetVerticalAlignment(EVRTA_TextCenter);
	FloatingLabel->SetWorldSize(22.0f);
	FloatingLabel->SetTextRenderColor(FColor::White);
	FloatingLabel->SetText(FText::FromString(TEXT("PICKUP")));
}

void ASDSPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (PickupData)
	{
		InitializeFromData(PickupData);
	}
}

void ASDSPickupActor::BeginPlay()
{
	Super::BeginPlay();

	if (ProximitySphere)
	{
		ProximitySphere->OnComponentBeginOverlap.AddDynamic(this, &ASDSPickupActor::OnProximityBeginOverlap);
	}

	if (PickupData)
	{
		InitializeFromData(PickupData);
	}
}

void ASDSPickupActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bConsumed || !PickupMesh)
	{
		return;
	}

	const float Amplitude = PickupData ? PickupData->BobAmplitude : 10.0f;
	const float Frequency = PickupData ? PickupData->BobFrequency : 2.5f;
	const float RotSpeed = PickupData ? PickupData->RotationSpeedDegPerSec : 90.0f;

	BobElapsedTime += DeltaSeconds;
	const float ZOffset = FMath::Sin(BobElapsedTime * Frequency * UE_TWO_PI * 0.5f) * Amplitude;
	PickupMesh->SetRelativeLocation(BaseMeshRelativeLocation + FVector(0.0f, 0.0f, ZOffset));
	PickupMesh->AddLocalRotation(FRotator(0.0f, RotSpeed * DeltaSeconds, 0.0f));
}

void ASDSPickupActor::InitializeFromData(USDSPickupDataAsset* InPickupData)
{
	PickupData = InPickupData;
	if (!PickupData)
	{
		return;
	}

	if (ProximitySphere)
	{
		ProximitySphere->SetSphereRadius(FMath::Max(30.0f, PickupData->ProximityRadius), true);
	}

	if (PickupMesh)
	{
		if (PickupData->DisplayMesh)
		{
			PickupMesh->SetStaticMesh(PickupData->DisplayMesh);
		}

		PickupMesh->EmptyOverrideMaterials();
		PickupMesh->SetRelativeScale3D(PickupData->MeshScale);

		if (UMaterialInstanceDynamic* MID = PickupMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), PickupData->TintColor);
			MID->SetVectorParameterValue(TEXT("BaseColor"), PickupData->TintColor);
		}
	}

	if (FloatingLabel)
	{
		const int32 RoundedValue = FMath::RoundToInt(PickupData->Value);
		const FString UnitLabel = PickupData->PickupTypeTag.MatchesTagExact(SDSGameplayTags::Pickup_Type_Health)
			? TEXT("HP")
			: TEXT("AMMO");
		FloatingLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\n+%d %s"),
			*PickupData->PickupName.ToString(),
			RoundedValue,
			*UnitLabel)));
		FloatingLabel->SetTextRenderColor(PickupData->TintColor.ToFColor(true));
	}
}

void ASDSPickupActor::OnProximityBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	TryConsumeByActor(OtherActor);
}

bool ASDSPickupActor::TryConsumeByActor(AActor* Consumer)
{
	if (bConsumed || !Consumer || !PickupData)
	{
		return false;
	}

	const APawn* ConsumerPawn = Cast<APawn>(Consumer);
	if (!ConsumerPawn || !ConsumerPawn->IsPlayerControlled())
	{
		return false;
	}

	float AppliedAmount = 0.0f;

	if (PickupData->PickupTypeTag.MatchesTagExact(SDSGameplayTags::Pickup_Type_Health))
	{
		if (USDSDamageHandlerComponent* DamageHandler = Consumer->FindComponentByClass<USDSDamageHandlerComponent>())
		{
			AppliedAmount = DamageHandler->ApplyHealing(PickupData->Value);
		}
	}
	else
	{
		FGameplayTag TargetSlotTag;
		if (PickupData->PickupTypeTag.MatchesTagExact(SDSGameplayTags::Pickup_Type_Ammo_MainArm))
		{
			TargetSlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
		}
		else if (PickupData->PickupTypeTag.MatchesTagExact(SDSGameplayTags::Pickup_Type_Ammo_SideArm))
		{
			TargetSlotTag = SDSGameplayTags::Weapon_Slot_SideArm;
		}

		if (TargetSlotTag.IsValid())
		{
			if (USDSWeaponEquipmentComponent* WeaponComp = Consumer->FindComponentByClass<USDSWeaponEquipmentComponent>())
			{
				AppliedAmount = static_cast<float>(WeaponComp->AddReserveAmmo(TargetSlotTag, FMath::RoundToInt(PickupData->Value)));
			}
		}
	}

	if (AppliedAmount <= 0.0f)
	{
		return false;
	}

	bConsumed = true;

	USoundBase* SoundToPlay = PickupData->PickupSound.Get();
	if (!SoundToPlay)
	{
		const TCHAR* FallbackCuePath = (PickupData->PickupTypeTag == SDSGameplayTags::Pickup_Type_Health)
			? TEXT("/Game/Audio/Cues/SC_Pickup_Health.SC_Pickup_Health")
			: TEXT("/Game/Audio/Cues/SC_Pickup_Ammo.SC_Pickup_Ammo");
		SoundToPlay = LoadObject<USoundBase>(nullptr, FallbackCuePath);
	}
	if (SoundToPlay)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, GetActorLocation());
	}

	SDS_LOG(Log, TEXT("Pickup collected: %s (+%.0f) by %s"),
		*PickupData->PickupName.ToString(),
		AppliedAmount,
		*Consumer->GetName());

	OnPickupCollected.Broadcast(Consumer, PickupData, AppliedAmount);
	Destroy();
	return true;
}
