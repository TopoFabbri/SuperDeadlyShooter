#include "Tools/SDSAmmoReadoutActor.h"

#include "Player/SDSPlayerCharacter.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ASDSAmmoReadoutActor::ASDSAmmoReadoutActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	ReadoutText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ReadoutText"));
	ReadoutText->SetupAttachment(SceneRoot);
	ReadoutText->SetHorizontalAlignment(EHTA_Center);
	ReadoutText->SetVerticalAlignment(EVRTA_TextCenter);
	ReadoutText->SetWorldSize(26.f);
	ReadoutText->SetTextRenderColor(FColor(0, 255, 255)); // Bright Cyan
	ReadoutText->SetText(FText::FromString(TEXT("AMMO READOUT\nInitializing...")));
}

void ASDSAmmoReadoutActor::BeginPlay()
{
	Super::BeginPlay();

	TryBindToPlayer();

	if (!BoundPlayerCharacter.IsValid() || !BoundWeaponComponent.IsValid())
	{
		GetWorldTimerManager().SetTimer(
			BindRetryTimerHandle,
			this,
			&ASDSAmmoReadoutActor::TryBindToPlayer,
			0.2f,
			true);
	}
}

void ASDSAmmoReadoutActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(BindRetryTimerHandle);

	if (BoundWeaponComponent.IsValid())
	{
		BoundWeaponComponent->OnAmmoChanged.RemoveDynamic(this, &ASDSAmmoReadoutActor::HandleAmmoChanged);
		BoundWeaponComponent->OnReloadStateChanged.RemoveDynamic(this, &ASDSAmmoReadoutActor::HandleReloadStateChanged);
		BoundWeaponComponent->OnActiveWeaponChanged.RemoveDynamic(this, &ASDSAmmoReadoutActor::HandleActiveWeaponChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void ASDSAmmoReadoutActor::TryBindToPlayer()
{
	ASDSPlayerCharacter* PlayerChar = Cast<ASDSPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!PlayerChar)
	{
		RefreshDisplay();
		return;
	}

	USDSWeaponEquipmentComponent* WeaponComp = PlayerChar->GetWeaponEquipmentComponent();
	if (!WeaponComp)
	{
		RefreshDisplay();
		return;
	}

	GetWorldTimerManager().ClearTimer(BindRetryTimerHandle);

	if (BoundPlayerCharacter.Get() == PlayerChar && BoundWeaponComponent.Get() == WeaponComp)
	{
		RefreshDisplay();
		return;
	}

	if (BoundWeaponComponent.IsValid())
	{
		BoundWeaponComponent->OnAmmoChanged.RemoveDynamic(this, &ASDSAmmoReadoutActor::HandleAmmoChanged);
		BoundWeaponComponent->OnReloadStateChanged.RemoveDynamic(this, &ASDSAmmoReadoutActor::HandleReloadStateChanged);
		BoundWeaponComponent->OnActiveWeaponChanged.RemoveDynamic(this, &ASDSAmmoReadoutActor::HandleActiveWeaponChanged);
	}

	BoundPlayerCharacter = PlayerChar;
	BoundWeaponComponent = WeaponComp;

	if (!WeaponComp->OnAmmoChanged.IsAlreadyBound(this, &ASDSAmmoReadoutActor::HandleAmmoChanged))
	{
		WeaponComp->OnAmmoChanged.AddDynamic(this, &ASDSAmmoReadoutActor::HandleAmmoChanged);
	}

	if (!WeaponComp->OnReloadStateChanged.IsAlreadyBound(this, &ASDSAmmoReadoutActor::HandleReloadStateChanged))
	{
		WeaponComp->OnReloadStateChanged.AddDynamic(this, &ASDSAmmoReadoutActor::HandleReloadStateChanged);
	}

	if (!WeaponComp->OnActiveWeaponChanged.IsAlreadyBound(this, &ASDSAmmoReadoutActor::HandleActiveWeaponChanged))
	{
		WeaponComp->OnActiveWeaponChanged.AddDynamic(this, &ASDSAmmoReadoutActor::HandleActiveWeaponChanged);
	}

	RefreshDisplay();
}

void ASDSAmmoReadoutActor::RefreshDisplay()
{
	if (!ReadoutText)
	{
		return;
	}

	if (!BoundWeaponComponent.IsValid())
	{
		ReadoutText->SetText(FText::FromString(TEXT("NO WEAPON\nAMMO: -- / --")));
		return;
	}

	const USDSWeaponDataAsset* ActiveWeapon = BoundWeaponComponent->GetActiveWeaponData();
	const FString WeaponName = ActiveWeapon ? ActiveWeapon->WeaponName.ToString() : TEXT("NO WEAPON");
	const bool bIsReloading = BoundWeaponComponent->IsReloading();

	FString Line2;
	if (bIsReloading)
	{
		Line2 = TEXT("RELOADING...");
	}
	else
	{
		const int32 Clip = BoundWeaponComponent->GetCurrentClipAmmo();
		const int32 Reserve = BoundWeaponComponent->GetCurrentReserveAmmo();
		Line2 = FString::Printf(TEXT("AMMO: %d / %d"), Clip, Reserve);
	}

	const FString FinalText = FString::Printf(TEXT("%s\n%s"), *WeaponName, *Line2);
	ReadoutText->SetText(FText::FromString(FinalText));
}

void ASDSAmmoReadoutActor::HandleAmmoChanged(FGameplayTag SlotTag, int32 CurrentClip, int32 CurrentReserve, int32 ClipSize)
{
	RefreshDisplay();
}

void ASDSAmmoReadoutActor::HandleReloadStateChanged(bool bIsReloading, float ReloadDuration)
{
	RefreshDisplay();
}

void ASDSAmmoReadoutActor::HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData)
{
	RefreshDisplay();
}
