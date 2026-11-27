#include "Tools/SDSSurvivalTimerTestPadActor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Quest/SDSDestinyDoor.h"
#include "Quest/SDSSurvivalTimerUnlockCondition.h"
#include "UObject/ConstructorHelpers.h"

ASDSSurvivalTimerTestPadActor::ASDSSurvivalTimerTestPadActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(SceneRoot);
	PadMesh->SetRelativeScale3D(FVector(1.4f, 1.4f, 0.1f));
	PadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		PadMesh->SetStaticMesh(CubeFinder.Object);
	}

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	TriggerBox->SetBoxExtent(FVector(70.0f, 70.0f, 50.0f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(SceneRoot);
	LabelText->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetWorldSize(18.0f);
	LabelText->SetTextRenderColor(FColor(80, 220, 255));
	LabelText->SetText(FText::FromString(TEXT("FAST-FORWARD TIMER TO 10s")));
}

void ASDSSurvivalTimerTestPadActor::BeginPlay()
{
	Super::BeginPlay();

	if (PadMesh)
	{
		if (UMaterialInstanceDynamic* Mat = PadMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			Mat->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.1f, 0.7f, 1.0f));
		}
	}

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ASDSSurvivalTimerTestPadActor::OnTriggerBeginOverlap);
	}
}

void ASDSSurvivalTimerTestPadActor::OnTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	const APawn* OverlappingPawn = Cast<APawn>(OtherActor);
	if (!OverlappingPawn || !OverlappingPawn->IsPlayerControlled())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTime = World->GetTimeSeconds();
	if (CurrentTime - LastTriggerTime < TriggerCooldownSeconds)
	{
		return;
	}
	LastTriggerTime = CurrentTime;

	ASDSDestinyDoor* Door = TargetDoor;
	if (!Door)
	{
		for (TActorIterator<ASDSDestinyDoor> It(World); It; ++It)
		{
			Door = *It;
			break;
		}
	}

	if (!Door)
	{
		return;
	}

	for (USDSDoorUnlockCondition* Condition : Door->UnlockConditions)
	{
		if (USDSSurvivalTimerUnlockCondition* TimerCondition = Cast<USDSSurvivalTimerUnlockCondition>(Condition))
		{
			TimerCondition->FastForwardToSeconds(TargetRemainingSeconds);
			break;
		}
	}
}
