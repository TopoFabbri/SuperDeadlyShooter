#include "Encounters/SDSEnemySpawnPortal.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float BasePortalLightIntensity = 3000.0f;
	constexpr float PulsePortalLightIntensity = 9000.0f;
	constexpr float PulseDurationSeconds = 0.35f;
}

ASDSEnemySpawnPortal::ASDSEnemySpawnPortal()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	PortalBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalBaseMesh"));
	PortalBaseMesh->SetupAttachment(RootScene);
	PortalBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f));
	PortalBaseMesh->SetRelativeScale3D(FVector(2.2f, 2.2f, 0.12f));
	PortalBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PortalBaseMesh->SetVisibility(false);

	PortalFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalFrameMesh"));
	PortalFrameMesh->SetupAttachment(RootScene);
	PortalFrameMesh->SetRelativeLocation(FVector::ZeroVector);
	PortalFrameMesh->SetRelativeScale3D(FVector::OneVector);
	PortalFrameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		PortalBaseMesh->SetStaticMesh(CylinderFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PortalArchFinder(TEXT("/Game/Art/Environment/SM_Env_SpawnPortal.SM_Env_SpawnPortal"));
	if (PortalArchFinder.Succeeded())
	{
		PortalFrameMesh->SetStaticMesh(PortalArchFinder.Object);
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (CubeFinder.Succeeded())
		{
			PortalFrameMesh->SetStaticMesh(CubeFinder.Object);
		}
	}

	PortalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PortalLight"));
	PortalLight->SetupAttachment(RootScene);
	PortalLight->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
	PortalLight->SetMobility(EComponentMobility::Movable);
	PortalLight->SetIntensity(BasePortalLightIntensity);
	PortalLight->SetAttenuationRadius(450.0f);
	PortalLight->SetLightColor(PortalColor);

	PortalLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PortalLabel"));
	PortalLabel->SetupAttachment(RootScene);
	PortalLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	PortalLabel->SetHorizontalAlignment(EHTA_Center);
	PortalLabel->SetVerticalAlignment(EVRTA_TextCenter);
	PortalLabel->SetWorldSize(22.0f);
	PortalLabel->SetText(FText::FromString(TEXT("Spawn Portal")));
	PortalLabel->SetHiddenInGame(!bShowLabelInGame);
}

void ASDSEnemySpawnPortal::BeginPlay()
{
	Super::BeginPlay();

	auto ApplyColorToMesh = [this](UStaticMeshComponent* MeshComp, int32 MaterialSlotIndex)
	{
		if (MeshComp && MeshComp->GetNumMaterials() > MaterialSlotIndex)
		{
			if (UMaterialInstanceDynamic* DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(MaterialSlotIndex))
			{
				DynMat->SetVectorParameterValue(TEXT("Color"), PortalColor);
				DynMat->SetVectorParameterValue(TEXT("BaseColor"), PortalColor);
			}
		}
	};

	ApplyColorToMesh(PortalBaseMesh, 0);
	ApplyColorToMesh(PortalFrameMesh, 1);

	if (PortalLight)
	{
		PortalLight->SetLightColor(PortalColor);
		PortalLight->SetIntensity(BasePortalLightIntensity);
	}

	if (PortalLabel)
	{
		const FText LabelText = PortalTag.IsNone()
			? FText::FromString(TEXT("Spawn Portal"))
			: FText::FromName(PortalTag);
		PortalLabel->SetText(LabelText);
		PortalLabel->SetHiddenInGame(!bShowLabelInGame);
	}
}

void ASDSEnemySpawnPortal::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PulseTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

FTransform ASDSEnemySpawnPortal::GetSpawnTransform() const
{
	const float Angle = FMath::FRandRange(0.0f, UE_TWO_PI);
	const float Distance = FMath::FRandRange(0.0f, FMath::Max(0.0f, SpawnRadius));
	const FVector Offset(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 95.0f);

	return FTransform(GetActorRotation(), GetActorLocation() + Offset);
}

void ASDSEnemySpawnPortal::PlaySpawnPulse()
{
	if (!PortalLight)
	{
		return;
	}

	PortalLight->SetIntensity(PulsePortalLightIntensity);
	GetWorldTimerManager().SetTimer(
		PulseTimerHandle,
		this,
		&ASDSEnemySpawnPortal::RestoreBaseLightIntensity,
		PulseDurationSeconds,
		false);
}

void ASDSEnemySpawnPortal::RestoreBaseLightIntensity()
{
	if (PortalLight)
	{
		PortalLight->SetIntensity(BasePortalLightIntensity);
	}
}
