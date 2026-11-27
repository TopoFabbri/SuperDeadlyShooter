#include "Tools/SDSEnemyAggroLineActor.h"
#include "AI/SDSEnemyAIComponent.h"
#include "AI/SDSEnemyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASDSEnemyAggroLineActor::ASDSEnemyAggroLineActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(40.f, 320.f, 120.f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ASDSEnemyAggroLineActor::OnTriggerBeginOverlap);

	LineVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LineVisual"));
	LineVisual->SetupAttachment(TriggerBox);
	LineVisual->SetRelativeLocation(FVector(0.f, 0.f, -95.f));
	LineVisual->SetRelativeScale3D(FVector(0.25f, 6.4f, 0.08f));
	LineVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		LineVisual->SetStaticMesh(CubeMesh.Object);
	}
}

void ASDSEnemyAggroLineActor::BeginPlay()
{
	Super::BeginPlay();

	if (LineVisual)
	{
		if (UMaterialInstanceDynamic* DynMat = LineVisual->CreateAndSetMaterialInstanceDynamic(0))
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.9f, 0.05f, 1.f));
			DynMat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(1.f, 0.9f, 0.05f, 1.f));
		}
	}
}

void ASDSEnemyAggroLineActor::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bTriggered || !OtherActor)
	{
		return;
	}

	APawn* OverlappingPawn = Cast<APawn>(OtherActor);
	if (!OverlappingPawn || !OverlappingPawn->IsPlayerControlled())
	{
		return;
	}

	bTriggered = true;
	for (ASDSEnemyCharacter* Enemy : LinkedEnemies)
	{
		if (Enemy && Enemy->GetEnemyAIComponent())
		{
			Enemy->GetEnemyAIComponent()->TriggerAggro(OverlappingPawn);
		}
	}
}
