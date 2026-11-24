#include "Tools/SDSStatReadoutWallActor.h"

#include "AbilitySystem/SDSAttributeSet.h"
#include "Character/SDSBaseCharacter.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASDSStatReadoutWallActor::ASDSStatReadoutWallActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	WallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WallMesh"));
	WallMesh->SetupAttachment(RootScene);
	WallMesh->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	WallMesh->SetRelativeScale3D(FVector(0.2f, 4.2f, 2.4f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshAsset.Succeeded())
	{
		WallMesh->SetStaticMesh(CubeMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMaterialAsset.Succeeded())
	{
		WallMesh->SetMaterial(0, BasicShapeMaterialAsset.Object);
	}

	StatText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatText"));
	StatText->SetupAttachment(RootScene);
	StatText->SetRelativeLocation(FVector(15.f, 0.f, 130.f));
	StatText->SetHorizontalAlignment(EHTA_Center);
	StatText->SetVerticalAlignment(EVRTA_TextCenter);
	StatText->SetWorldSize(22.f);
	StatText->SetTextRenderColor(FColor::White);
}

void ASDSStatReadoutWallActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyWallVisuals();
	RefreshDisplay();
}

void ASDSStatReadoutWallActor::BeginPlay()
{
	Super::BeginPlay();

	ApplyWallVisuals();
	TryBindToPlayer();

	if (!BoundCharacter.IsValid())
	{
		GetWorldTimerManager().SetTimer(
			BindRetryTimerHandle,
			this,
			&ASDSStatReadoutWallActor::TryBindToPlayer,
			0.2f,
			true);
	}
}

void ASDSStatReadoutWallActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(BindRetryTimerHandle);

	Super::EndPlay(EndPlayReason);
}

void ASDSStatReadoutWallActor::ApplyWallVisuals()
{
	if (!WallMesh)
	{
		return;
	}

	if (UMaterialInterface* CurrentMaterial = WallMesh->GetMaterial(0))
	{
		UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(CurrentMaterial);
		if (!DynamicMaterial)
		{
			DynamicMaterial = WallMesh->CreateDynamicMaterialInstance(0, CurrentMaterial);
		}

		if (DynamicMaterial)
		{
			const FLinearColor WallColor(0.08f, 0.08f, 0.1f, 1.f);
			DynamicMaterial->SetVectorParameterValue(TEXT("Color"), WallColor);
			DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), WallColor);
		}
	}
}

void ASDSStatReadoutWallActor::TryBindToPlayer()
{
	ASDSBaseCharacter* PlayerChar = Cast<ASDSBaseCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!PlayerChar)
	{
		RefreshDisplay();
		return;
	}

	GetWorldTimerManager().ClearTimer(BindRetryTimerHandle);

	if (BoundCharacter.Get() == PlayerChar)
	{
		RefreshDisplay();
		return;
	}

	BoundCharacter = PlayerChar;

	if (!PlayerChar->OnArchetypeApplied.IsAlreadyBound(this, &ASDSStatReadoutWallActor::HandleArchetypeApplied))
	{
		PlayerChar->OnArchetypeApplied.AddDynamic(this, &ASDSStatReadoutWallActor::HandleArchetypeApplied);
	}

	if (USDSAttributeSet* AttrSet = PlayerChar->GetAttributeSet())
	{
		if (!AttrSet->OnHealthChanged.IsAlreadyBound(this, &ASDSStatReadoutWallActor::HandleHealthChanged))
		{
			AttrSet->OnHealthChanged.AddDynamic(this, &ASDSStatReadoutWallActor::HandleHealthChanged);
		}

		if (!AttrSet->OnMoveSpeedChanged.IsAlreadyBound(this, &ASDSStatReadoutWallActor::HandleMoveSpeedChanged))
		{
			AttrSet->OnMoveSpeedChanged.AddDynamic(this, &ASDSStatReadoutWallActor::HandleMoveSpeedChanged);
		}
	}

	RefreshDisplay();
}

void ASDSStatReadoutWallActor::HandleArchetypeApplied(USDSCharacterArchetypeDataAsset* AppliedArchetype)
{
	RefreshDisplay();
}

void ASDSStatReadoutWallActor::HandleHealthChanged(float OldValue, float NewValue, float MaxHealth)
{
	RefreshDisplay();
}

void ASDSStatReadoutWallActor::HandleMoveSpeedChanged(float OldValue, float NewValue)
{
	RefreshDisplay();
}

void ASDSStatReadoutWallActor::RefreshDisplay()
{
	if (!StatText)
	{
		return;
	}

	ASDSBaseCharacter* PlayerChar = BoundCharacter.Get();
	if (!PlayerChar)
	{
		StatText->SetText(FText::FromString(TEXT("STATION 03: ARCHETYPE & GAS STATS\nArchetype: Unbound\nHP: -- / -- | Speed: --\nMelee Dmg: -- | Ranged Dmg: --")));
		return;
	}

	const USDSCharacterArchetypeDataAsset* ActiveArchetype = PlayerChar->GetActiveArchetype();
	const FString ArchetypeName = ActiveArchetype ? ActiveArchetype->ArchetypeName.ToString() : TEXT("None");

	if (const USDSAttributeSet* AttrSet = PlayerChar->GetAttributeSet())
	{
		const FString DisplayString = FString::Printf(
			TEXT("STATION 03: ARCHETYPE & GAS STATS\nArchetype: %s\nHP: %.0f / %.0f | Speed: %.0f\nMelee Dmg: %.0f | Ranged Dmg: %.0f"),
			*ArchetypeName,
			AttrSet->GetHealth(),
			AttrSet->GetMaxHealth(),
			AttrSet->GetMoveSpeed(),
			AttrSet->GetBaseMeleeDamage(),
			AttrSet->GetBaseRangedDamage());

		StatText->SetText(FText::FromString(DisplayString));
	}
	else
	{
		const FString DisplayString = FString::Printf(
			TEXT("STATION 03: ARCHETYPE & GAS STATS\nArchetype: %s\nHP: -- / -- | Speed: --\nMelee Dmg: -- | Ranged Dmg: --"),
			*ArchetypeName);

		StatText->SetText(FText::FromString(DisplayString));
	}
}
