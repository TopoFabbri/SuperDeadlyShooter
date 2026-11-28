#include "AI/SDSEnemyAIController.h"
#include "AI/SDSEnemyCharacter.h"
#include "Navigation/PathFollowingComponent.h"
#include "SuperDeadlyShooter.h"

ASDSEnemyAIController::ASDSEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
}

void ASDSEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (ASDSEnemyCharacter* EnemyChar = Cast<ASDSEnemyCharacter>(InPawn))
	{
		CachedAIComponent = EnemyChar->GetEnemyAIComponent();
		if (CachedAIComponent)
		{
			CachedAIComponent->OnAIStateChanged.RemoveDynamic(this, &ASDSEnemyAIController::HandleAIStateChanged);
			CachedAIComponent->OnAIStateChanged.AddDynamic(this, &ASDSEnemyAIController::HandleAIStateChanged);
			UpdateMovementForState(CachedAIComponent->GetAIState());
		}
	}
}

void ASDSEnemyAIController::OnUnPossess()
{
	if (CachedAIComponent)
	{
		CachedAIComponent->OnAIStateChanged.RemoveDynamic(this, &ASDSEnemyAIController::HandleAIStateChanged);
		CachedAIComponent = nullptr;
	}

	Super::OnUnPossess();
}

void ASDSEnemyAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CachedAIComponent && CachedAIComponent->GetAIState() == ESDSEnemyAIState::Chasing)
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			UpdateMovementForState(ESDSEnemyAIState::Chasing);
		}
	}
}

void ASDSEnemyAIController::HandleAIStateChanged(ESDSEnemyAIState OldState, ESDSEnemyAIState NewState)
{
	UpdateMovementForState(NewState);
}

void ASDSEnemyAIController::UpdateMovementForState(ESDSEnemyAIState State)
{
	if (State == ESDSEnemyAIState::Chasing && CachedAIComponent)
	{
		if (AActor* Target = CachedAIComponent->GetTargetActor())
		{
			float PreferredRange = CachedAIComponent->GetPreferredCombatRange();
			if (const APawn* ControlledPawn = GetPawn())
			{
				const float DistSq = FVector::DistSquared(ControlledPawn->GetActorLocation(), Target->GetActorLocation());
				if (DistSq <= FMath::Square(PreferredRange))
				{
					// Already within preferred range (e.g. cover blocks LOS); close in to regain LOS.
					PreferredRange = 150.f;
				}
			}
			const float AcceptanceRadius = FMath::Max(30.f, PreferredRange - 25.f);
			const EPathFollowingRequestResult::Type MoveResult = MoveToActor(Target, AcceptanceRadius, true, true, false, nullptr, true);
			if (MoveResult == EPathFollowingRequestResult::Failed)
			{
				static bool bLoggedNavFallback = false;
				if (!bLoggedNavFallback)
				{
					bLoggedNavFallback = true;
					SDS_LOG(Warning, TEXT("ASDSEnemyAIController: NavMesh MoveToActor failed for %s; falling back to direct movement (bUsePathfinding=false)."), *GetNameSafe(GetPawn()));
				}
				MoveToActor(Target, AcceptanceRadius, true, false, false, nullptr, true);
			}
		}
	}
	else
	{
		StopMovement();
	}
}
