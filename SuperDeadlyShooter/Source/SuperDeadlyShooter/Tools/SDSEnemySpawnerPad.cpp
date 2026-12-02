#include "Tools/SDSEnemySpawnerPad.h"
#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyArchetypeDataAsset.h"
#include "AI/SDSEnemyCharacter.h"
#include "Player/SDSPlayerCharacter.h"
#include "Combat/SDSDamageableInterface.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Encounters/SDSEnemyPoolSubsystem.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASDSEnemySpawnerPad::ASDSEnemySpawnerPad()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(90.f, 90.f, 60.f));
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(TriggerBox);
	PadMesh->SetRelativeLocation(FVector(0.f, 0.f, -50.f));
	PadMesh->SetRelativeScale3D(FVector(1.8f, 1.8f, 0.1f));
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PadMesh->SetStaticMesh(CubeMesh.Object);
	}

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(TriggerBox);
	LabelText->SetRelativeLocation(FVector(0.f, 0.f, 10.f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(22.f);
	LabelText->SetTextRenderColor(FColor::Yellow);
	LabelText->SetText(FText::FromString(PadLabel));
}

void ASDSEnemySpawnerPad::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (LabelText)
	{
		LabelText->SetText(FText::FromString(PadLabel));
	}
}

void ASDSEnemySpawnerPad::BeginPlay()
{
	Super::BeginPlay();

	if (PadMesh)
	{
		if (UMaterialInstanceDynamic* DynMat = PadMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.8f, 0.2f, 0.1f));
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.8f, 0.2f, 0.1f));
		}
	}

	if (LabelText)
	{
		LabelText->SetText(FText::FromString(PadLabel));
	}

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ASDSEnemySpawnerPad::OnPadOverlapBegin);
	}
}

void ASDSEnemySpawnerPad::SetPadLabel(const FString& NewLabel)
{
	PadLabel = NewLabel;
	if (LabelText)
	{
		LabelText->SetText(FText::FromString(PadLabel));
	}
}

void ASDSEnemySpawnerPad::OnPadOverlapBegin(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (ASDSPlayerCharacter* Player = Cast<ASDSPlayerCharacter>(OtherActor))
	{
		TriggerSpawn(Player);
	}
}

void ASDSEnemySpawnerPad::PruneInactiveEnemies()
{
	ActiveEnemies.RemoveAll([](const TWeakObjectPtr<ASDSEnemyCharacter>& WeakEnemy)
	{
		ASDSEnemyCharacter* Enemy = WeakEnemy.Get();
		return !Enemy || ISDSDamageableInterface::Execute_IsDead(Enemy);
	});
}

void ASDSEnemySpawnerPad::TriggerSpawn(AActor* TriggeringPlayer)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	PruneInactiveEnemies();

	const int32 AvailableSlots = FMath::Max(0, MaxActiveEnemies - ActiveEnemies.Num());
	const int32 ToSpawn = FMath::Min(SpawnCount, AvailableSlots);
	if (ToSpawn <= 0)
	{
		return;
	}

	const FVector BaseSpawnLoc = GetActorLocation() + GetActorRotation().RotateVector(SpawnOffset);

	for (int32 i = 0; i < ToSpawn; ++i)
	{
		FVector Offset = FVector::ZeroVector;
		if (ToSpawn > 1 && SpawnSpreadRadius > 0.f)
		{
			const float AngleRad = (2.f * PI * static_cast<float>(i)) / static_cast<float>(ToSpawn);
			Offset = FVector(FMath::Cos(AngleRad) * SpawnSpreadRadius, FMath::Sin(AngleRad) * SpawnSpreadRadius, 0.f);
		}

		const FTransform SpawnTransform(GetActorRotation(), BaseSpawnLoc + Offset);
		ASDSEnemyCharacter* Spawned = nullptr;

		if (USDSEnemyPoolSubsystem* EnemyPool = World->GetSubsystem<USDSEnemyPoolSubsystem>())
		{
			Spawned = EnemyPool->AcquireEnemy(SpawnTransform, EnemyArchetype);
		}
		else
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

			Spawned = World->SpawnActor<ASDSEnemyCharacter>(
				ASDSEnemyCharacter::StaticClass(),
				SpawnTransform.GetLocation(),
				SpawnTransform.GetRotation().Rotator(),
				SpawnParams);

			if (Spawned && EnemyArchetype)
			{
				Spawned->ApplyArchetype(EnemyArchetype);
			}
		}

		if (Spawned)
		{
			if (bAutoAggroPlayerOnSpawn && TriggeringPlayer)
			{
				if (USDSEnemyAIComponent* AIComp = Spawned->GetEnemyAIComponent())
				{
					AIComp->TriggerAggro(TriggeringPlayer);
				}
			}

			ActiveEnemies.Add(Spawned);
			OnEnemySpawned.Broadcast(Spawned);
		}
	}
}
