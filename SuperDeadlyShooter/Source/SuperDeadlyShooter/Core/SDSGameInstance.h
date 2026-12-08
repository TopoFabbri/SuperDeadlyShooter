#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SDSGameInstance.generated.h"

class USDSCharacterArchetypeDataAsset;

/**
 * Persistent GameInstance holding the player's selected archetype across level transitions.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	static constexpr const TCHAR* DefaultPlayerArchetypePath = TEXT("/Game/Characters/Player/DA_PlayerArchetype_Bob.DA_PlayerArchetype_Bob");

	UPROPERTY(BlueprintReadWrite, Category = "SDS|Archetype")
	TObjectPtr<USDSCharacterArchetypeDataAsset> SelectedPlayerArchetype;

	UFUNCTION(BlueprintCallable, Category = "SDS|Archetype")
	USDSCharacterArchetypeDataAsset* GetOrLoadSelectedArchetype();

	UFUNCTION(BlueprintCallable, Category = "SDS|Archetype")
	void SetSelectedPlayerArchetype(USDSCharacterArchetypeDataAsset* NewArchetype);
};
