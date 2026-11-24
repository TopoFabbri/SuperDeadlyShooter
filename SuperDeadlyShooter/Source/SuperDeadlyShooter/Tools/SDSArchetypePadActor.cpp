#include "Tools/SDSArchetypePadActor.h"

#include "Character/SDSBaseCharacter.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASDSArchetypePadActor::ASDSArchetypePadActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(RootScene);
	PadMesh->SetRelativeLocation(FVector(0.f, 0.f, 4.f));
	PadMesh->SetRelativeScale3D(FVector(1.8f, 1.8f, 0.08f));
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PadMesh->SetGenerateOverlapEvents(false);
	PadMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMeshAsset.Succeeded())
	{
		PadMesh->SetStaticMesh(CylinderMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMaterialAsset.Succeeded())
	{
		PadMesh->SetMaterial(0, BasicShapeMaterialAsset.Object);
	}

	OverlapBox = CreateDefaultSubobject<UBoxComponent>(TEXT("OverlapBox"));
	OverlapBox->SetupAttachment(RootScene);
	OverlapBox->SetBoxExtent(FVector(90.f, 90.f, 80.f));
	OverlapBox->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	OverlapBox->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	OverlapBox->SetGenerateOverlapEvents(true);

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(RootScene);
	LabelText->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(24.f);
	LabelText->SetTextRenderColor(FColor::White);
}

void ASDSArchetypePadActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshPadVisuals();
}

void ASDSArchetypePadActor::BeginPlay()
{
	Super::BeginPlay();

	if (OverlapBox && !OverlapBox->OnComponentBeginOverlap.IsAlreadyBound(this, &ASDSArchetypePadActor::OnPadBeginOverlap))
	{
		OverlapBox->OnComponentBeginOverlap.AddDynamic(this, &ASDSArchetypePadActor::OnPadBeginOverlap);
	}

	RefreshPadVisuals();
}

void ASDSArchetypePadActor::ConfigurePad(USDSCharacterArchetypeDataAsset* InArchetype, const FText& InPadLabel)
{
	ArchetypeToApply = InArchetype;
	PadLabel = InPadLabel;

	RefreshPadVisuals();
}

void ASDSArchetypePadActor::OnPadBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (ASDSBaseCharacter* Char = Cast<ASDSBaseCharacter>(OtherActor))
	{
		if (ArchetypeToApply)
		{
			Char->ApplyArchetype(ArchetypeToApply);
		}
	}
}

void ASDSArchetypePadActor::RefreshPadVisuals()
{
	if (PadMesh)
	{
		const FLinearColor PadColor = ArchetypeToApply ? ArchetypeToApply->DebugColor : FLinearColor::White;
		if (UMaterialInterface* CurrentMaterial = PadMesh->GetMaterial(0))
		{
			UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(CurrentMaterial);
			if (!DynamicMaterial)
			{
				DynamicMaterial = PadMesh->CreateDynamicMaterialInstance(0, CurrentMaterial);
			}

			if (DynamicMaterial)
			{
				DynamicMaterial->SetVectorParameterValue(TEXT("Color"), PadColor);
				DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), PadColor);
			}
		}
	}

	if (LabelText)
	{
		LabelText->SetText(PadLabel);
	}
}
