#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SDSWorldTextBillboardSubsystem.generated.h"

class UTextRenderComponent;

/**
 * Orients visible world-space UTextRenderComponents toward the active player camera.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSWorldTextBillboardSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	void RefreshTextComponents();
	void RegisterActorTextComponents(AActor* Actor);

	TArray<TWeakObjectPtr<UTextRenderComponent>> CachedTextComponents;
	FDelegateHandle ActorSpawnedHandle;
	float RefreshTimer = 0.f;
};
