#include "Tools/SDSStatusBoardActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSDeveloperSettings.h"
#include "Core/SDSGameplayTags.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASDSStatusBoardActor::ASDSStatusBoardActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BoardBackdropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardBackdropMesh"));
	BoardBackdropMesh->SetupAttachment(SceneRoot);
	BoardBackdropMesh->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	BoardBackdropMesh->SetRelativeScale3D(FVector(0.2f, 4.5f, 2.5f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshAsset.Succeeded())
	{
		BoardBackdropMesh->SetStaticMesh(CubeMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMaterialAsset.Succeeded())
	{
		BoardBackdropMesh->SetMaterial(0, BasicShapeMaterialAsset.Object);
	}

	HeaderTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderTextComponent"));
	HeaderTextComponent->SetupAttachment(SceneRoot);
	HeaderTextComponent->SetRelativeLocation(FVector(15.f, 0.f, 190.f));
	HeaderTextComponent->SetHorizontalAlignment(EHTA_Center);
	HeaderTextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderTextComponent->SetWorldSize(24.f);
	HeaderTextComponent->SetTextRenderColor(FColor::Green);

	DetailsTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DetailsTextComponent"));
	DetailsTextComponent->SetupAttachment(SceneRoot);
	DetailsTextComponent->SetRelativeLocation(FVector(15.f, 0.f, 130.f));
	DetailsTextComponent->SetHorizontalAlignment(EHTA_Center);
	DetailsTextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	DetailsTextComponent->SetWorldSize(16.f);
	DetailsTextComponent->SetTextRenderColor(FColor::White);
}

void ASDSStatusBoardActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshStatusDisplay();
}

void ASDSStatusBoardActor::BeginPlay()
{
	Super::BeginPlay();

	RefreshStatusDisplay();
}

void ASDSStatusBoardActor::RefreshStatusDisplay()
{
	if (BoardBackdropMesh)
	{
		if (UMaterialInterface* CurrentMaterial = BoardBackdropMesh->GetMaterial(0))
		{
			UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(CurrentMaterial);
			if (!DynamicMaterial)
			{
				DynamicMaterial = BoardBackdropMesh->CreateDynamicMaterialInstance(0, CurrentMaterial);
			}

			if (DynamicMaterial)
			{
				DynamicMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.03f, 0.03f, 0.04f, 1.f));
			}
		}
	}

	const bool bNativeTagsLoaded = SDSGameplayTags::AreNativeTagsLoaded();
	const int32 RegisteredTagCount = SDSGameplayTags::GetRegisteredTagCount();

	if (HeaderTextComponent)
	{
		const FString HeaderString = FString::Printf(
			TEXT("SuperDeadlyShooter Core Initialized | Native Tags Loaded: %s"),
			bNativeTagsLoaded ? TEXT("OK") : TEXT("ERROR"));

		HeaderTextComponent->SetTextRenderColor(bNativeTagsLoaded ? FColor::Green : FColor::Red);
		HeaderTextComponent->SetText(FText::FromString(HeaderString));
	}

	if (DetailsTextComponent)
	{
		const USDSDeveloperSettings* Settings = USDSDeveloperSettings::Get();
		const FString VersionLabel = Settings ? Settings->ProjectVersionLabel : TEXT("Unavailable");
		const TCHAR* AutoBuildLabel = Settings ? (Settings->bAutoBuildVerificationArena ? TEXT("True") : TEXT("False")) : TEXT("Unavailable");
		const FString TargetMapLabel = Settings ? Settings->VerificationArenaMapName.ToString() : TEXT("Unavailable");

		const FString DetailsString = FString::Printf(
			TEXT("Version: %s\nAutoBuild: %s\nTargetMap: %s\nRegistered Native Tags: %d"),
			*VersionLabel,
			AutoBuildLabel,
			*TargetMapLabel,
			RegisteredTagCount);

		DetailsTextComponent->SetText(FText::FromString(DetailsString));
	}
}
