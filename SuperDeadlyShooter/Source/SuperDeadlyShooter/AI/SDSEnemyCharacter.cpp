#include "AI/SDSEnemyCharacter.h"
#include "AI/SDSEnemyAIController.h"
#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Pickups/SDSLootDropComponent.h"
#include "UObject/ConstructorHelpers.h"

ASDSEnemyCharacter::ASDSEnemyCharacter()
{
	AIControllerClass = ASDSEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	EnemyAIComponent = CreateDefaultSubobject<USDSEnemyAIComponent>(TEXT("EnemyAIComponent"));
	LootDropComponent = CreateDefaultSubobject<USDSLootDropComponent>(TEXT("LootDropComponent"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.5f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderMesh.Object);
	}

	OverheadLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("OverheadLabel"));
	OverheadLabel->SetupAttachment(GetCapsuleComponent());
	OverheadLabel->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	OverheadLabel->SetHorizontalAlignment(EHTA_Center);
	OverheadLabel->SetVerticalAlignment(EVRTA_TextCenter);
	OverheadLabel->SetWorldSize(24.f);
	OverheadLabel->SetTextRenderColor(FColor::White);
	OverheadLabel->SetText(FText::FromString(TEXT("ENEMY")));
}

void ASDSEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void ASDSEnemyCharacter::ApplyArchetype(USDSCharacterArchetypeDataAsset* NewArchetype)
{
	Super::ApplyArchetype(NewArchetype);

	if (!NewArchetype)
	{
		return;
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(NewArchetype))
	{
		if (LootDropComponent)
		{
			LootDropComponent->LootTable = EnemyArch->LootTable;
		}
	}

	if (BodyMesh)
	{
		BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.5f) * NewArchetype->VisualScale);
		if (UMaterialInstanceDynamic* DynMat = BodyMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), NewArchetype->DebugColor);
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), NewArchetype->DebugColor);
		}
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nSPD %.0f | HP %.0f"),
			*NewArchetype->ArchetypeName.ToString(),
			NewArchetype->MoveSpeed,
			NewArchetype->MaxHealth)));
	}
}
