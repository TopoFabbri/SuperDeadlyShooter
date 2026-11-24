#include "Tools/SDSVerificationMarker.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASDSVerificationMarker::ASDSVerificationMarker()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	FloorRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorRingMesh"));
	FloorRingMesh->SetupAttachment(SceneRoot);
	FloorRingMesh->SetRelativeLocation(FVector(0.f, 0.f, 3.f));
	FloorRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FloorRingMesh->SetGenerateOverlapEvents(false);
	FloorRingMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMeshAsset.Succeeded())
	{
		FloorRingMesh->SetStaticMesh(CylinderMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMaterialAsset.Succeeded())
	{
		FloorRingMesh->SetMaterial(0, BasicShapeMaterialAsset.Object);
	}

	PadGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PadGlowLight"));
	PadGlowLight->SetupAttachment(SceneRoot);
	PadGlowLight->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	PadGlowLight->SetIntensity(3000.f);
	PadGlowLight->SetAttenuationRadius(350.f);
	PadGlowLight->SetLightColor(PadColor);
	PadGlowLight->SetCastShadows(false);

	LabelTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelTextComponent"));
	LabelTextComponent->SetupAttachment(SceneRoot);
	LabelTextComponent->SetRelativeLocation(FVector(0.f, 0.f, 140.f));
	LabelTextComponent->SetHorizontalAlignment(EHTA_Center);
	LabelTextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	LabelTextComponent->SetWorldSize(28.f);
	LabelTextComponent->SetTextRenderColor(FColor::White);

	InstructionTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InstructionTextComponent"));
	InstructionTextComponent->SetupAttachment(SceneRoot);
	InstructionTextComponent->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	InstructionTextComponent->SetHorizontalAlignment(EHTA_Center);
	InstructionTextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	InstructionTextComponent->SetWorldSize(18.f);
	InstructionTextComponent->SetTextRenderColor(FColor::Silver);

	ApplyMarkerVisuals();
}

void ASDSVerificationMarker::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyMarkerVisuals();
}

void ASDSVerificationMarker::BeginPlay()
{
	Super::BeginPlay();

	ApplyMarkerVisuals();
}

void ASDSVerificationMarker::ConfigureMarker(const FLinearColor& InColor, const FText& InLabel, const FText& InInstruction)
{
	PadColor = InColor;
	LabelText = InLabel;
	InstructionText = InInstruction;

	ApplyMarkerVisuals();
}

void ASDSVerificationMarker::ApplyMarkerVisuals()
{
	if (FloorRingMesh)
	{
		const float HorizontalScale = FMath::Max(0.1f, PadRadius / 50.f);
		FloorRingMesh->SetRelativeScale3D(FVector(HorizontalScale, HorizontalScale, 0.06f));

		if (UMaterialInterface* CurrentMaterial = FloorRingMesh->GetMaterial(0))
		{
			UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(CurrentMaterial);
			if (!DynamicMaterial)
			{
				DynamicMaterial = FloorRingMesh->CreateDynamicMaterialInstance(0, CurrentMaterial);
			}

			if (DynamicMaterial)
			{
				DynamicMaterial->SetVectorParameterValue(TEXT("Color"), PadColor);
			}
		}
	}

	if (PadGlowLight)
	{
		PadGlowLight->SetLightColor(PadColor);
	}

	if (LabelTextComponent)
	{
		LabelTextComponent->SetText(LabelText);
	}

	if (InstructionTextComponent)
	{
		InstructionTextComponent->SetText(InstructionText);
	}
}
