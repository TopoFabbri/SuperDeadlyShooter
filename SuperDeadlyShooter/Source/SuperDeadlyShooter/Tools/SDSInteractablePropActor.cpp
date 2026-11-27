#include "Tools/SDSInteractablePropActor.h"

#include "Components/StaticMeshComponent.h"
#include "Interaction/SDSInteractableComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASDSInteractablePropActor::ASDSInteractablePropActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(SceneRoot);

	MovingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MovingMesh"));
	MovingMesh->SetupAttachment(SceneRoot);

	InteractableComponent = CreateDefaultSubobject<USDSInteractableComponent>(TEXT("InteractableComponent"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		BaseMesh->SetStaticMesh(CubeMesh.Object);
		MovingMesh->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMat.Succeeded())
	{
		BaseMesh->SetMaterial(0, BasicMat.Object);
		MovingMesh->SetMaterial(0, BasicMat.Object);
	}
}

void ASDSInteractablePropActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (PropPreset == ESDSInteractablePropPreset::SecurityLever)
	{
		ConfigureAsSecurityLever();
	}
	else
	{
		ConfigureAsSupplyDrawer();
	}
}

void ASDSInteractablePropActor::ConfigureAsSupplyDrawer()
{
	PropPreset = ESDSInteractablePropPreset::SupplyDrawer;
	BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	BaseMesh->SetRelativeScale3D(FVector(0.8f, 1.0f, 1.0f));
	ApplyMeshColor(BaseMesh, FLinearColor(0.15f, 0.18f, 0.22f, 1.0f));

	MovingMesh->SetRelativeLocation(FVector(15.0f, 0.0f, 70.0f));
	MovingMesh->SetRelativeRotation(FRotator::ZeroRotator);
	MovingMesh->SetRelativeScale3D(FVector(0.75f, 0.85f, 0.35f));
	ApplyMeshColor(MovingMesh, FLinearColor(0.25f, 0.65f, 0.95f, 1.0f));

	InteractableComponent->InteractableDisplayName = NSLOCTEXT("SDSInteraction", "SupplyDrawerName", "Supply Drawer");
	InteractableComponent->ActionPromptText = NSLOCTEXT("SDSInteraction", "SupplyDrawerOpen", "Open");
	InteractableComponent->ActivatedActionPromptText = NSLOCTEXT("SDSInteraction", "SupplyDrawerClose", "Close");
	InteractableComponent->bCanToggleOnOff = true;
	InteractableComponent->ActivatedRelativeLocationOffset = FVector(45.0f, 0.0f, 0.0f);
	InteractableComponent->ActivatedRelativeRotationOffset = FRotator::ZeroRotator;
	InteractableComponent->InterpSpeed = 8.0f;
	InteractableComponent->SetTargetComponentToMove(MovingMesh);
}

void ASDSInteractablePropActor::ConfigureAsSecurityLever()
{
	PropPreset = ESDSInteractablePropPreset::SecurityLever;
	BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	BaseMesh->SetRelativeScale3D(FVector(0.4f, 0.4f, 1.1f));
	ApplyMeshColor(BaseMesh, FLinearColor(0.18f, 0.18f, 0.2f, 1.0f));

	MovingMesh->SetRelativeLocation(FVector(15.0f, 0.0f, 105.0f));
	MovingMesh->SetRelativeRotation(FRotator(30.0f, 0.0f, 0.0f));
	MovingMesh->SetRelativeScale3D(FVector(0.1f, 0.1f, 0.55f));
	ApplyMeshColor(MovingMesh, FLinearColor(0.95f, 0.45f, 0.1f, 1.0f));

	InteractableComponent->InteractableDisplayName = NSLOCTEXT("SDSInteraction", "SecurityLeverName", "Security Lever");
	InteractableComponent->ActionPromptText = NSLOCTEXT("SDSInteraction", "SecurityLeverActivate", "Activate");
	InteractableComponent->ActivatedActionPromptText = NSLOCTEXT("SDSInteraction", "SecurityLeverDeactivate", "Deactivate");
	InteractableComponent->bCanToggleOnOff = true;
	InteractableComponent->ActivatedRelativeLocationOffset = FVector::ZeroVector;
	InteractableComponent->ActivatedRelativeRotationOffset = FRotator(-60.0f, 0.0f, 0.0f);
	InteractableComponent->InterpSpeed = 10.0f;
	InteractableComponent->SetTargetComponentToMove(MovingMesh);
}

void ASDSInteractablePropActor::ApplyMeshColor(UStaticMeshComponent* MeshComp, const FLinearColor& Color)
{
	if (!MeshComp)
	{
		return;
	}

	if (UMaterialInstanceDynamic* DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(0))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), Color);
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), Color);
	}
}
