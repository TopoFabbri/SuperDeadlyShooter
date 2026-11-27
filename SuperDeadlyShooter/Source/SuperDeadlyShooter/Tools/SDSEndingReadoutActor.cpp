// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSEndingReadoutActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UObject/ConstructorHelpers.h"

ASDSEndingReadoutActor::ASDSEndingReadoutActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardMesh"));
	BoardMesh->SetupAttachment(RootScene);
	BoardMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
	BoardMesh->SetRelativeScale3D(FVector(0.2f, 4.6f, 2.6f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshAsset.Succeeded())
	{
		BoardMesh->SetStaticMesh(CubeMeshAsset.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMaterialAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMaterialAsset.Succeeded())
	{
		BoardMesh->SetMaterial(0, BasicShapeMaterialAsset.Object);
	}

	HeaderText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HeaderText"));
	HeaderText->SetupAttachment(RootScene);
	HeaderText->SetRelativeLocation(FVector(15.0f, 0.0f, 200.0f));
	HeaderText->SetHorizontalAlignment(EHTA_Center);
	HeaderText->SetVerticalAlignment(EVRTA_TextCenter);
	HeaderText->SetWorldSize(24.0f);
	HeaderText->SetTextRenderColor(FColor::White);
	HeaderText->SetText(FText::FromString(TEXT("KILLS: 0")));

	BodyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BodyText"));
	BodyText->SetupAttachment(RootScene);
	BodyText->SetRelativeLocation(FVector(15.0f, 0.0f, 120.0f));
	BodyText->SetHorizontalAlignment(EHTA_Center);
	BodyText->SetVerticalAlignment(EVRTA_TextCenter);
	BodyText->SetWorldSize(16.0f);
	BodyText->SetTextRenderColor(FColor::White);
	BodyText->SetText(FText::FromString(TEXT("Projected Ending: Unbound")));
}

void ASDSEndingReadoutActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyBoardVisuals();
	RefreshDisplay();
}

void ASDSEndingReadoutActor::BeginPlay()
{
	Super::BeginPlay();

	ApplyBoardVisuals();

	if (UWorld* World = GetWorld())
	{
		if (ASuperDeadlyShooterGameModeBase* GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>())
		{
			BoundGameMode = GM;

			if (!GM->OnKillCountChanged.IsAlreadyBound(this, &ASDSEndingReadoutActor::HandleKillCountChanged))
			{
				GM->OnKillCountChanged.AddDynamic(this, &ASDSEndingReadoutActor::HandleKillCountChanged);
			}

			if (!GM->OnEndingEvaluated.IsAlreadyBound(this, &ASDSEndingReadoutActor::HandleEndingEvaluated))
			{
				GM->OnEndingEvaluated.AddDynamic(this, &ASDSEndingReadoutActor::HandleEndingEvaluated);
			}
		}
	}

	RefreshDisplay();
}

void ASDSEndingReadoutActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (BoundGameMode.IsValid())
	{
		BoundGameMode->OnKillCountChanged.RemoveDynamic(this, &ASDSEndingReadoutActor::HandleKillCountChanged);
		BoundGameMode->OnEndingEvaluated.RemoveDynamic(this, &ASDSEndingReadoutActor::HandleEndingEvaluated);
	}

	Super::EndPlay(EndPlayReason);
}

void ASDSEndingReadoutActor::ApplyBoardVisuals()
{
	if (!BoardMesh)
	{
		return;
	}

	if (UMaterialInterface* CurrentMaterial = BoardMesh->GetMaterial(0))
	{
		UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(CurrentMaterial);
		if (!DynamicMaterial)
		{
			DynamicMaterial = BoardMesh->CreateDynamicMaterialInstance(0, CurrentMaterial);
		}

		if (DynamicMaterial)
		{
			const FLinearColor BoardColor(0.05f, 0.05f, 0.07f, 1.0f);
			DynamicMaterial->SetVectorParameterValue(TEXT("Color"), BoardColor);
			DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), BoardColor);
		}
	}
}

void ASDSEndingReadoutActor::RefreshDisplay()
{
	if (!HeaderText || !BodyText)
	{
		return;
	}

	ASuperDeadlyShooterGameModeBase* GM = BoundGameMode.Get();
	if (!GM)
	{
		if (UWorld* World = GetWorld())
		{
			GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>();
		}
	}

	if (!GM)
	{
		HeaderText->SetTextRenderColor(FColor::White);
		HeaderText->SetText(FText::FromString(TEXT("KILLS: 0")));
		BodyText->SetText(FText::FromString(TEXT("Projected Ending: Awaiting GameMode")));
		return;
	}

	const int32 KillCount = GM->GetEnemyKillCount();

	if (GM->HasEvaluatedEnding())
	{
		const FSDSEndingTier Ending = GM->GetLastEvaluatedEnding();
		const FString HeaderString = FString::Printf(TEXT("%s (Kills: %d)"), *Ending.EndingTitle.ToString(), KillCount);
		const FString BodyString = FString::Printf(
			TEXT("%s\n\n%s"),
			*Ending.AgentPoolRoleSubtitle.ToString(),
			*Ending.NarrativeLoreDescription.ToString()
		);

		HeaderText->SetTextRenderColor(Ending.ThemeColor.ToFColor(true));
		HeaderText->SetText(FText::FromString(HeaderString));
		BodyText->SetText(FText::FromString(BodyString));
	}
	else
	{
		const FString HeaderString = FString::Printf(TEXT("KILLS: %d"), KillCount);
		HeaderText->SetTextRenderColor(FColor::White);
		HeaderText->SetText(FText::FromString(HeaderString));

		if (const USDSEndingConfigurationDataAsset* Config = GM->GetEndingConfig())
		{
			const FSDSEndingTier ProjectedEnding = Config->EvaluateEndingForKills(KillCount);
			BodyText->SetText(FText::FromString(FString::Printf(TEXT("Projected: %s"), *ProjectedEnding.EndingTitle.ToString())));
		}
		else
		{
			BodyText->SetText(FText::FromString(TEXT("Projected: Unavailable")));
		}
	}
}

void ASDSEndingReadoutActor::HandleKillCountChanged(int32 NewKillCount)
{
	RefreshDisplay();
}

void ASDSEndingReadoutActor::HandleEndingEvaluated(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount)
{
	RefreshDisplay();
}
