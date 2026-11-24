#include "Tools/SDSDamagePopupActor.h"

#include "Components/TextRenderComponent.h"

ASDSDamagePopupActor::ASDSDamagePopupActor()
{
	PrimaryActorTick.bCanEverTick = true;

	PopupText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PopupText"));
	SetRootComponent(PopupText);
	PopupText->SetHorizontalAlignment(EHTA_Center);
	PopupText->SetVerticalAlignment(EVRTA_TextCenter);
	PopupText->SetWorldSize(32.0f);
	PopupText->SetTextRenderColor(FColor::Red);
}

void ASDSDamagePopupActor::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(LifetimeSeconds);
}

void ASDSDamagePopupActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AddActorWorldOffset(FVector(0.0f, 0.0f, FloatSpeed * DeltaTime));
}

void ASDSDamagePopupActor::InitDamagePopup(float DamageAmount, FLinearColor Color)
{
	if (PopupText)
	{
		PopupText->SetText(FText::FromString(FString::Printf(TEXT("-%d"), FMath::RoundToInt(DamageAmount))));
		PopupText->SetTextRenderColor(Color.ToFColor(true));
	}
}
