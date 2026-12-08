#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SDSEnemyAIComponent.generated.h"

class USDSEnemyArchetypeDataAsset;

UENUM(BlueprintType)
enum class ESDSEnemyAIState : uint8
{
	Idle,
	Chasing,
	Attacking,
	Dead
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSDSEnemyAIStateChangedSignature, ESDSEnemyAIState, OldState, ESDSEnemyAIState, NewState);

/**
 * Manages enemy perception (aggro radius / manual aggro trigger), chase/attack state transitions, and attack cooldowns.
 */
UCLASS(ClassGroup=(AI), meta=(BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSEnemyAIComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSEnemyAIComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	ESDSEnemyAIState GetAIState() const { return CurrentState; }

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	AActor* GetTargetActor() const { return TargetActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	float GetAttackRange() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	float GetPreferredCombatRange() const;

	UFUNCTION(BlueprintPure, Category = "Enemy|AI")
	bool HasLineOfSightToTarget() const;

	UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
	void TriggerAggro(AActor* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
	void SetAutoAggroByRadius(bool bEnabled) { bAutoAggroByRadius = bEnabled; }

	/** Resets AI state, target, and attack cooldown for enemy pooling/reuse. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
	void ResetAI();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|AI")
	bool bAutoAggroByRadius = true;

	UPROPERTY(BlueprintAssignable, Category = "Enemy|AI")
	FSDSEnemyAIStateChangedSignature OnAIStateChanged;

protected:
	virtual void BeginPlay() override;

	void SetAIState(ESDSEnemyAIState NewState);
	const USDSEnemyArchetypeDataAsset* GetEnemyArchetype() const;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|AI")
	ESDSEnemyAIState CurrentState = ESDSEnemyAIState::Idle;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|AI")
	TWeakObjectPtr<AActor> TargetActor;

	float LastAttackTime = -100.f;
};
