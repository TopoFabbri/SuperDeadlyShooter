#include "Tools/SDSDamageTriggerPadActor.h"

#include "Combat/SDSDamageableInterface.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SDSGameplayTags.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASDSDamageTriggerPadActor::ASDSDamageTriggerPadActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(SceneRoot);
	PadMesh->SetRelativeScale3D(FVector(1.8f, 1.8f, 0.1f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		PadMesh->SetStaticMesh(CubeFinder.Object);
	}

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	TriggerBox->SetBoxExtent(FVector(90.0f, 90.0f, 50.0f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(SceneRoot);
	LabelText->SetRelativeLocation(FVector(0.0f, 0.0f, 25.0f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(24.0f);
	LabelText->SetTextRenderColor(FColor::White);
	LabelText->SetText(FText::FromString(TEXT("DEAL 35 DAMAGE TO DUMMY")));
}

void ASDSDamageTriggerPadActor::ConfigurePad(float InDamageAmount, const FString& InLabel, bool bInDamageOverlappingActor)
{
	DamageAmount = FMath::Max(1.0f, InDamageAmount);
	bDamageOverlappingActor = bInDamageOverlappingActor;
	if (LabelText)
	{
		LabelText->SetText(FText::FromString(InLabel));
	}
}

void ASDSDamageTriggerPadActor::BeginPlay()
{
	Super::BeginPlay();

	if (PadMesh)
	{
		if (UMaterialInstanceDynamic* MID = PadMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(FName(TEXT("Color")), FLinearColor(1.0f, 0.4f, 0.0f));
		}
	}

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ASDSDamageTriggerPadActor::OnTriggerBeginOverlap);
	}
}

void ASDSDamageTriggerPadActor::OnTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || !OtherActor->IsA<APawn>())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double CurrentTime = World->GetTimeSeconds();
	if (CurrentTime - LastTriggerTimeSeconds < TriggerCooldownSeconds)
	{
		return;
	}
	LastTriggerTimeSeconds = CurrentTime;

	AActor* Victim = bDamageOverlappingActor ? OtherActor : TargetActor.Get();
	if (Victim && Victim->GetClass()->ImplementsInterface(USDSDamageableInterface::StaticClass()))
	{
		ISDSDamageableInterface::Execute_ReceiveDamage(
			Victim,
			DamageAmount,
			SDSGameplayTags::Damage_Type_Ranged_Trace,
			OtherActor,
			SweepResult
		);
	}
}
