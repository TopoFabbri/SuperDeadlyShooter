#include "Tools/SDSTargetDummyActor.h"

#include "Combat/SDSDamageHandlerComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASDSTargetDummyActor::ASDSTargetDummyActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(SceneRoot);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	BodyMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 1.8f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMatFinder.Succeeded())
	{
		BodyMesh->SetMaterial(0, BasicShapeMatFinder.Object);
	}

	OverheadHealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("OverheadHealthText"));
	OverheadHealthText->SetupAttachment(SceneRoot);
	OverheadHealthText->SetRelativeLocation(FVector(0.0f, 0.0f, 215.0f));
	OverheadHealthText->SetHorizontalAlignment(EHTA_Center);
	OverheadHealthText->SetVerticalAlignment(EVRTA_TextCenter);
	OverheadHealthText->SetWorldSize(32.0f);
	OverheadHealthText->SetTextRenderColor(FColor::Green);

	DamageHandlerComponent = CreateDefaultSubobject<USDSDamageHandlerComponent>(TEXT("DamageHandlerComponent"));
	DamageHandlerComponent->FallbackMaxHealth = 100.0f;
	DamageHandlerComponent->DeathBehavior = ESDSDeathBehavior::NotifyGameMode;
}

void ASDSTargetDummyActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureTarget(InitialMaxHealth, BodyColor, TargetLabel);
}

void ASDSTargetDummyActor::BeginPlay()
{
	Super::BeginPlay();

	if (DamageHandlerComponent)
	{
		DamageHandlerComponent->OnDamageTaken.AddDynamic(this, &ASDSTargetDummyActor::HandleDamageTaken);
		DamageHandlerComponent->OnCharacterDied.AddDynamic(this, &ASDSTargetDummyActor::HandleCharacterDied);
	}

	ConfigureTarget(InitialMaxHealth, BodyColor, TargetLabel);
}

void ASDSTargetDummyActor::ConfigureTarget(float NewMaxHealth, const FLinearColor& NewBodyColor, const FString& NewTargetLabel)
{
	InitialMaxHealth = FMath::Max(1.0f, NewMaxHealth);
	BodyColor = NewBodyColor;
	TargetLabel = NewTargetLabel;

	if (DamageHandlerComponent)
	{
		DamageHandlerComponent->FallbackMaxHealth = InitialMaxHealth;
		DamageHandlerComponent->ResetHealth();
	}

	if (BodyMesh)
	{
		if (UMaterialInstanceDynamic* DynMat = BodyMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), BodyColor);
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), BodyColor);
		}
	}

	UpdateHealthDisplay();
	if (OverheadHealthText && !TargetLabel.IsEmpty())
	{
		OverheadHealthText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%s"), *TargetLabel, *OverheadHealthText->Text.ToString())));
	}
}

void ASDSTargetDummyActor::ReceiveDamage_Implementation(
	float DamageAmount,
	FGameplayTag DamageTypeTag,
	AActor* InstigatorActor,
	const FHitResult& HitResult)
{
	if (DamageHandlerComponent)
	{
		DamageHandlerComponent->ApplyDamage(DamageAmount, DamageTypeTag, InstigatorActor, HitResult);
	}
}

bool ASDSTargetDummyActor::IsDead_Implementation() const
{
	return DamageHandlerComponent ? DamageHandlerComponent->IsDead() : false;
}

float ASDSTargetDummyActor::GetHealthNormalized_Implementation() const
{
	return DamageHandlerComponent ? DamageHandlerComponent->GetHealthNormalized() : 1.0f;
}

void ASDSTargetDummyActor::HandleDamageTaken(
	AActor* Victim,
	float DamageAmount,
	FGameplayTag DamageTypeTag,
	AActor* InstigatorActor)
{
	UpdateHealthDisplay();
}

void ASDSTargetDummyActor::HandleCharacterDied(
	AActor* Victim,
	AActor* Killer,
	FGameplayTag DamageTypeTag)
{
	if (BodyMesh)
	{
		BodyMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
		BodyMesh->SetRelativeLocation(FVector(45.0f, 0.0f, 38.0f));
	}

	UpdateHealthDisplay();
}

void ASDSTargetDummyActor::UpdateHealthDisplay()
{
	if (!OverheadHealthText || !DamageHandlerComponent)
	{
		return;
	}

	if (DamageHandlerComponent->IsDead())
	{
		OverheadHealthText->SetText(FText::FromString(TEXT("DEAD")));
		OverheadHealthText->SetTextRenderColor(FColor::Red);
	}
	else
	{
		const int32 CurrentHP = FMath::RoundToInt(DamageHandlerComponent->GetCurrentHealth());
		const int32 MaxHP = FMath::RoundToInt(DamageHandlerComponent->GetMaxHealth());
		OverheadHealthText->SetText(FText::FromString(FString::Printf(TEXT("HP: %d / %d"), CurrentHP, MaxHP)));
		OverheadHealthText->SetTextRenderColor(CurrentHP > 35 ? FColor::Green : FColor::Yellow);
	}
}
