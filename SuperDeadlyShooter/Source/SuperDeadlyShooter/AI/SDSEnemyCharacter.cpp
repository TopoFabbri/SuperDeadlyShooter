#include "AI/SDSEnemyCharacter.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "AI/SDSEnemyAIController.h"
#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyAttackBehavior.h"
#include "Combat/SDSDamageHandlerComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Pickups/SDSLootDropComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ASDSEnemyCharacter::ASDSEnemyCharacter()
{
	AIControllerClass = ASDSEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}

	EnemyAIComponent = CreateDefaultSubobject<USDSEnemyAIComponent>(TEXT("EnemyAIComponent"));
	LootDropComponent = CreateDefaultSubobject<USDSLootDropComponent>(TEXT("LootDropComponent"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -10.f));
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.5f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BodyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	BodyMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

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

	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		static ConstructorHelpers::FObjectFinder<USoundBase> EnemyHurtFinder(TEXT("/Game/Audio/Cues/SC_Enemy_Hurt.SC_Enemy_Hurt"));
		if (EnemyHurtFinder.Succeeded())
		{
			DamageHandler->HurtSound = EnemyHurtFinder.Object;
		}

		static ConstructorHelpers::FObjectFinder<USoundBase> EnemyDeathFinder(TEXT("/Game/Audio/Cues/SC_Enemy_Death.SC_Enemy_Death"));
		if (EnemyDeathFinder.Succeeded())
		{
			DamageHandler->DeathSound = EnemyDeathFinder.Object;
		}
	}
}

void ASDSEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (USDSAttributeSet* AttrSet = GetAttributeSet())
	{
		AttrSet->OnHealthChanged.AddDynamic(this, &ASDSEnemyCharacter::HandleEnemyHealthChanged);
	}
	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->OnCharacterDied.AddDynamic(this, &ASDSEnemyCharacter::HandleEnemyDied);
	}
}

void ASDSEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(GetActiveArchetype()))
	{
		if (EnemyArch->AttackBehavior)
		{
			EnemyArch->AttackBehavior->CancelAttack(this);
		}
	}

	Super::EndPlay(EndPlayReason);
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

	BaseBodyScale = FVector(0.7f, 0.7f, 1.5f) * NewArchetype->VisualScale;
	BaseBodyColor = NewArchetype->DebugColor;
	CachedArchetypeName = NewArchetype->ArchetypeName;

	if (NewArchetype->CharacterMesh && GetMesh())
	{
		GetMesh()->SetSkeletalMeshAsset(NewArchetype->CharacterMesh);
		const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 88.f;
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight));
		GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
		GetMesh()->SetRelativeScale3D(NewArchetype->VisualScale);
		GetMesh()->SetVisibility(true);
		if (BodyMesh)
		{
			BodyMesh->SetVisibility(false);
			BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	else if (BodyMesh)
	{
		if (GetMesh())
		{
			GetMesh()->SetVisibility(false);
		}
		BodyMesh->SetVisibility(true);
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		BodyMesh->SetRelativeScale3D(BaseBodyScale);
		if (UMaterialInstanceDynamic* DynMat = BodyMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), BaseBodyColor);
		}
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nHP %.0f / %.0f"),
			*CachedArchetypeName.ToString(),
			NewArchetype->MaxHealth,
			NewArchetype->MaxHealth)));
	}
}

void ASDSEnemyCharacter::PlayMeleeTelegraph()
{
	if (!BodyMesh)
	{
		return;
	}

	BodyMesh->SetRelativeScale3D(BaseBodyScale * FVector(1.15f, 1.15f, 1.1f));
	if (UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0)))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.65f, 0.0f));
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.0f, 0.65f, 0.0f));
	}
}

void ASDSEnemyCharacter::PlayMeleeStrikeFeedback()
{
	if (!BodyMesh)
	{
		return;
	}

	BodyMesh->SetRelativeScale3D(BaseBodyScale * FVector(1.3f, 1.3f, 0.9f));
	if (UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0)))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor::White);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
		World->GetTimerManager().SetTimer(StrikeFeedbackTimerHandle, this, &ASDSEnemyCharacter::ResetBodyVisuals, 0.15f, false);
	}
}

void ASDSEnemyCharacter::ResetBodyVisuals()
{
	if (!BodyMesh)
	{
		return;
	}

	BodyMesh->SetRelativeScale3D(BaseBodyScale);
	if (UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(BodyMesh->GetMaterial(0)))
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), BaseBodyColor);
		DynMat->SetVectorParameterValue(TEXT("BaseColor"), BaseBodyColor);
	}
}

void ASDSEnemyCharacter::HandleEnemyHealthChanged(float OldHealth, float NewHealth, float MaxHealth)
{
	if (OverheadLabel && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		OverheadLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nHP %.0f / %.0f"),
			*CachedArchetypeName.ToString(),
			FMath::Max(0.f, NewHealth),
			MaxHealth)));
	}
}

void ASDSEnemyCharacter::HandleEnemyDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeFeedbackTimerHandle);
	}

	if (const USDSEnemyArchetypeDataAsset* EnemyArch = Cast<USDSEnemyArchetypeDataAsset>(GetActiveArchetype()))
	{
		if (EnemyArch->AttackBehavior)
		{
			EnemyArch->AttackBehavior->CancelAttack(this);
		}
	}

	if (OverheadLabel)
	{
		OverheadLabel->SetText(FText::FromString(TEXT("DEAD")));
		OverheadLabel->SetTextRenderColor(FColor::Red);
	}

	if (BodyMesh)
	{
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BodyMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.12f));
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -80.f));
	}
}
