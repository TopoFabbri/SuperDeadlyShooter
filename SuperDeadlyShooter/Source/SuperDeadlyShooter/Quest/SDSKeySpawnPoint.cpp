#include "Quest/SDSKeySpawnPoint.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASDSKeySpawnPoint::ASDSKeySpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	AlcovePadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AlcovePadMesh"));
	AlcovePadMesh->SetupAttachment(RootScene);
	AlcovePadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	AlcovePadMesh->SetRelativeScale3D(FVector(1.2f, 1.2f, 0.1f));
	AlcovePadMesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		AlcovePadMesh->SetStaticMesh(CylinderFinder.Object);
	}

	EditorZoneLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("EditorZoneLabel"));
	EditorZoneLabel->SetupAttachment(RootScene);
	EditorZoneLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	EditorZoneLabel->SetHorizontalAlignment(EHTA_Center);
	EditorZoneLabel->SetVerticalAlignment(EVRTA_TextCenter);
	EditorZoneLabel->SetWorldSize(20.0f);
	EditorZoneLabel->SetTextRenderColor(FColor(220, 190, 90));
	EditorZoneLabel->SetText(ZoneName);
	EditorZoneLabel->SetHiddenInGame(true);
}

void ASDSKeySpawnPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (EditorZoneLabel)
	{
		EditorZoneLabel->SetText(ZoneName);
	}
}

void ASDSKeySpawnPoint::BeginPlay()
{
	Super::BeginPlay();

	if (EditorZoneLabel)
	{
		EditorZoneLabel->SetText(ZoneName);
	}

	if (AlcovePadMesh)
	{
		if (UMaterialInstanceDynamic* DynMat = AlcovePadMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			const FLinearColor DarkGoldColor(0.35f, 0.28f, 0.08f, 1.0f);
			DynMat->SetVectorParameterValue(TEXT("Color"), DarkGoldColor);
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), DarkGoldColor);
		}
	}
}
