#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AI/SDSEnemyAIComponent.h"
#include "SDSEnemyAIController.generated.h"

/**
 * AIController for ASDSEnemyCharacter. Drives NavMesh MoveToActor chasing based on USDSEnemyAIComponent state.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ASDSEnemyAIController();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UFUNCTION()
	void HandleAIStateChanged(ESDSEnemyAIState OldState, ESDSEnemyAIState NewState);

	void UpdateMovementForState(ESDSEnemyAIState State);

	UPROPERTY()
	TObjectPtr<USDSEnemyAIComponent> CachedAIComponent;
};
