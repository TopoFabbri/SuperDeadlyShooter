#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SDSEnemyAggroLineActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class ASDSEnemyCharacter;

/**
 * Glowing yellow Aggro Threshold Line for Station 08.
 * Linked enemies remain idle until the player crosses this line.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSEnemyAggroLineActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSEnemyAggroLineActor();

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "AI|Aggro")
	TArray<TObjectPtr<ASDSEnemyCharacter>> LinkedEnemies;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Aggro")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI|Aggro")
	TObjectPtr<UStaticMeshComponent> LineVisual;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "AI|Aggro")
	bool bTriggered = false;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
