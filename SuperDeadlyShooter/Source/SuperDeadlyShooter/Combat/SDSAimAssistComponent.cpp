#include "Combat/SDSAimAssistComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AI/SDSEnemyCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/SDSGameUserSettings.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

USDSAimAssistComponent::USDSAimAssistComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USDSAimAssistComponent::SetActiveInputDevice(ESDSAimInputDevice NewDevice)
{
	ActiveInputDevice = NewDevice;
}

void USDSAimAssistComponent::OnAimStateChanged(bool bIsAiming)
{
	if (!bIsAiming)
	{
		ADSSnapTimeRemaining = 0.0f;
		ADSSnapTarget.Reset();
		return;
	}

	float Strength = 0.0f;
	if (!IsAimAssistActive(Strength))
	{
		return;
	}

	FVector AimPoint = FVector::ZeroVector;
	float AngleDeg = 0.0f;
	if (ASDSEnemyCharacter* BestTarget = FindBestTarget(ADSSnapConeHalfAngleDeg, AimPoint, AngleDeg))
	{
		ADSSnapTarget = BestTarget;
		ADSSnapTimeRemaining = ADSSnapDuration;
	}
}

float USDSAimAssistComponent::GetFrictionMultiplier() const
{
	float Strength = 0.0f;
	if (!IsAimAssistActive(Strength))
	{
		return 1.0f;
	}

	FVector AimPoint = FVector::ZeroVector;
	float AngleDeg = 0.0f;
	if (!FindBestTarget(OuterConeHalfAngleDeg, AimPoint, AngleDeg))
	{
		return 1.0f;
	}

	const float ConeSpan = FMath::Max(OuterConeHalfAngleDeg - InnerConeHalfAngleDeg, KINDA_SMALL_NUMBER);
	const float ProximityAlpha = 1.0f - FMath::Clamp((AngleDeg - InnerConeHalfAngleDeg) / ConeSpan, 0.0f, 1.0f);
	const float TargetMinFriction = FMath::Lerp(1.0f, MinFrictionMultiplier, Strength);
	return FMath::Lerp(1.0f, TargetMinFriction, ProximityAlpha);
}

FRotator USDSAimAssistComponent::ComputeMagnetismDelta(float DeltaSeconds, const FVector2D& LookInput)
{
	float Strength = 0.0f;
	if (!IsAimAssistActive(Strength) || DeltaSeconds <= 0.0f || LookInput.IsNearlyZero(0.01f))
	{
		return FRotator::ZeroRotator;
	}

	FVector ViewLoc = FVector::ZeroVector;
	FRotator ViewRot = FRotator::ZeroRotator;
	if (!GetPlayerView(ViewLoc, ViewRot))
	{
		return FRotator::ZeroRotator;
	}

	FVector AimPoint = FVector::ZeroVector;
	float AngleDeg = 0.0f;
	if (!FindBestTarget(OuterConeHalfAngleDeg, AimPoint, AngleDeg))
	{
		return FRotator::ZeroRotator;
	}

	const FRotator DesiredRot = (AimPoint - ViewLoc).Rotation();
	const FRotator DeltaToTarget = (DesiredRot - ViewRot).GetNormalized();

	const float InputMagnitude = FMath::Clamp(LookInput.Size(), 0.0f, 1.0f);
	const float MaxStep = MagnetismDegreesPerSecond * Strength * InputMagnitude * DeltaSeconds;

	const float PitchStep = FMath::Clamp(DeltaToTarget.Pitch, -MaxStep, MaxStep);
	const float YawStep = FMath::Clamp(DeltaToTarget.Yaw, -MaxStep, MaxStep);
	return FRotator(PitchStep, YawStep, 0.0f);
}

FRotator USDSAimAssistComponent::ConsumeADSSnapDelta(float DeltaSeconds)
{
	float Strength = 0.0f;
	if (ADSSnapTimeRemaining <= 0.0f || DeltaSeconds <= 0.0f || !IsAimAssistActive(Strength))
	{
		ADSSnapTimeRemaining = 0.0f;
		ADSSnapTarget.Reset();
		return FRotator::ZeroRotator;
	}

	ASDSEnemyCharacter* Target = ADSSnapTarget.Get();
	if (!IsValid(Target) || Target->IsInPool())
	{
		ADSSnapTimeRemaining = 0.0f;
		ADSSnapTarget.Reset();
		return FRotator::ZeroRotator;
	}

	FVector ViewLoc = FVector::ZeroVector;
	FRotator ViewRot = FRotator::ZeroRotator;
	if (!GetPlayerView(ViewLoc, ViewRot))
	{
		return FRotator::ZeroRotator;
	}

	const FVector AimPoint = GetEnemyAimPoint(Target);
	const FRotator DesiredRot = (AimPoint - ViewLoc).Rotation();
	const FRotator DeltaToTarget = (DesiredRot - ViewRot).GetNormalized();

	const float BlendAlpha = FMath::Clamp(DeltaSeconds / FMath::Max(ADSSnapTimeRemaining, KINDA_SMALL_NUMBER), 0.0f, 1.0f) * Strength;
	ADSSnapTimeRemaining = FMath::Max(0.0f, ADSSnapTimeRemaining - DeltaSeconds);
	if (ADSSnapTimeRemaining <= 0.0f)
	{
		ADSSnapTarget.Reset();
	}

	const float PitchStep = FMath::Clamp(DeltaToTarget.Pitch * BlendAlpha, -ADSSnapMaxDegreesPerFrame, ADSSnapMaxDegreesPerFrame);
	const float YawStep = FMath::Clamp(DeltaToTarget.Yaw * BlendAlpha, -ADSSnapMaxDegreesPerFrame, ADSSnapMaxDegreesPerFrame);
	return FRotator(PitchStep, YawStep, 0.0f);
}

bool USDSAimAssistComponent::IsAimAssistActive(float& OutStrength) const
{
	if (ActiveInputDevice == ESDSAimInputDevice::MouseKeyboard)
	{
		return false;
	}

	const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	if (!Settings || !Settings->GetAimAssistEnabled())
	{
		return false;
	}

	OutStrength = FMath::Clamp(Settings->GetAimAssistStrength(), 0.0f, 1.0f);
	return OutStrength > KINDA_SMALL_NUMBER;
}

bool USDSAimAssistComponent::GetPlayerView(FVector& OutViewLoc, FRotator& OutViewRot) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	if (!PC)
	{
		return false;
	}

	PC->GetPlayerViewPoint(OutViewLoc, OutViewRot);
	return true;
}

ASDSEnemyCharacter* USDSAimAssistComponent::FindBestTarget(float MaxConeHalfAngleDeg, FVector& OutAimPoint, float& OutAngleDeg) const
{
	UWorld* World = GetWorld();
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!World || !OwnerPawn)
	{
		return nullptr;
	}

	FVector ViewLoc = FVector::ZeroVector;
	FRotator ViewRot = FRotator::ZeroRotator;
	if (!GetPlayerView(ViewLoc, ViewRot))
	{
		return nullptr;
	}

	const FVector ViewDir = ViewRot.Vector();
	const float MaxRangeSq = MaxAssistRange * MaxAssistRange;

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(AimAssistLOS), false, OwnerPawn);

	ASDSEnemyCharacter* BestEnemy = nullptr;
	float BestAngleDeg = MaxConeHalfAngleDeg;
	FVector BestAimPoint = FVector::ZeroVector;

	for (TActorIterator<ASDSEnemyCharacter> It(World); It; ++It)
	{
		ASDSEnemyCharacter* Enemy = *It;
		if (!IsValid(Enemy) || Enemy->IsInPool() || Enemy->IsHidden())
		{
			continue;
		}

		if (const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Enemy))
		{
			if (ASC->HasMatchingGameplayTag(SDSGameplayTags::State_Dead))
			{
				continue;
			}
		}

		const FVector AimPoint = GetEnemyAimPoint(Enemy);
		const FVector ToTarget = AimPoint - ViewLoc;
		const float DistSq = ToTarget.SizeSquared();
		if (DistSq > MaxRangeSq || DistSq <= KINDA_SMALL_NUMBER)
		{
			continue;
		}

		const FVector ToTargetDir = ToTarget.GetSafeNormal();
		const float AngleDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(ViewDir, ToTargetDir), -1.0f, 1.0f)));
		if (AngleDeg >= BestAngleDeg)
		{
			continue;
		}

		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, ViewLoc, AimPoint, ECC_Visibility, TraceParams))
		{
			if (Hit.GetActor() != Enemy)
			{
				continue;
			}
		}

		BestEnemy = Enemy;
		BestAngleDeg = AngleDeg;
		BestAimPoint = AimPoint;
	}

	if (BestEnemy)
	{
		OutAimPoint = BestAimPoint;
		OutAngleDeg = BestAngleDeg;
	}
	return BestEnemy;
}

FVector USDSAimAssistComponent::GetEnemyAimPoint(const ASDSEnemyCharacter* Enemy) const
{
	if (!Enemy)
	{
		return FVector::ZeroVector;
	}

	if (const USkeletalMeshComponent* Mesh = Enemy->GetMesh())
	{
		static const FName SpineSocket(TEXT("spine_03"));
		if (Mesh->DoesSocketExist(SpineSocket))
		{
			return Mesh->GetSocketLocation(SpineSocket);
		}

		static const FName HeadSocket(TEXT("head"));
		if (Mesh->DoesSocketExist(HeadSocket))
		{
			return Mesh->GetSocketLocation(HeadSocket);
		}
	}

	return Enemy->GetActorLocation();
}
