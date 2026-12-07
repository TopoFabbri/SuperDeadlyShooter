#include "Tools/SDSWorldTextBillboardSubsystem.h"

#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Tools/SDSDamagePopupActor.h"

bool USDSWorldTextBillboardSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void USDSWorldTextBillboardSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	RefreshTextComponents();

	ActorSpawnedHandle = InWorld.AddOnActorSpawnedHandler(
		FOnActorSpawned::FDelegate::CreateUObject(this, &USDSWorldTextBillboardSubsystem::RegisterActorTextComponents));
}

void USDSWorldTextBillboardSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (ActorSpawnedHandle.IsValid())
		{
			World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
			ActorSpawnedHandle.Reset();
		}
	}

	CachedTextComponents.Empty();
	Super::Deinitialize();
}

void USDSWorldTextBillboardSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	RefreshTimer += DeltaTime;
	const float UpdateInterval = PLATFORM_ANDROID ? 0.05f : 0.0f;
	if (UpdateInterval > 0.0f)
	{
		if (RefreshTimer < UpdateInterval)
		{
			return;
		}
		RefreshTimer = 0.0f;
	}

	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CameraManager)
	{
		return;
	}

	const FVector CameraLocation = CameraManager->GetCameraLocation();
	constexpr float MaxBillboardDistanceSq = 3000.0f * 3000.0f;

	for (int32 Index = CachedTextComponents.Num() - 1; Index >= 0; --Index)
	{
		UTextRenderComponent* TextComp = CachedTextComponents[Index].Get();
		if (!IsValid(TextComp))
		{
			CachedTextComponents.RemoveAtSwap(Index);
			continue;
		}

		if (TextComp->bHiddenInGame || !TextComp->IsVisible())
		{
			continue;
		}

		const FVector CompLoc = TextComp->GetComponentLocation();
		if (FVector::DistSquared(CompLoc, CameraLocation) > MaxBillboardDistanceSq)
		{
			continue;
		}

		const FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(CompLoc, CameraLocation);
		TextComp->SetWorldRotation(FRotator(0.f, LookAtRot.Yaw, 0.f));
	}
}

TStatId USDSWorldTextBillboardSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USDSWorldTextBillboardSubsystem, STATGROUP_Tickables);
}

void USDSWorldTextBillboardSubsystem::RefreshTextComponents()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	CachedTextComponents.Reset();
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		RegisterActorTextComponents(*It);
	}
}

void USDSWorldTextBillboardSubsystem::RegisterActorTextComponents(AActor* Actor)
{
	if (!IsValid(Actor) || Actor->IsA<ASDSDamagePopupActor>())
	{
		return;
	}

	TInlineComponentArray<UTextRenderComponent*> TextComps;
	Actor->GetComponents<UTextRenderComponent>(TextComps);
	for (UTextRenderComponent* TextComp : TextComps)
	{
		if (IsValid(TextComp))
		{
			CachedTextComponents.AddUnique(TextComp);
		}
	}
}
