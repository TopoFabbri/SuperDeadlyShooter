// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/SDSCharacterAnimInstance.h"

#include "Combat/SDSDamageableInterface.h"
#include "GameFramework/Pawn.h"
#include "Player/SDSPlayerCharacter.h"

void USDSCharacterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	APawn* OwnerPawn = TryGetPawnOwner();
	if (!OwnerPawn)
	{
		Speed = 0.0f;
		bIsDead = false;
		bIsAiming = false;
		return;
	}

	Speed = OwnerPawn->GetVelocity().Size2D();
	bIsDead = OwnerPawn->Implements<USDSDamageableInterface>()
		? ISDSDamageableInterface::Execute_IsDead(OwnerPawn)
		: false;
	const ASDSPlayerCharacter* PlayerChar = Cast<ASDSPlayerCharacter>(OwnerPawn);
	bIsAiming = PlayerChar ? PlayerChar->IsAiming() : false;
}
