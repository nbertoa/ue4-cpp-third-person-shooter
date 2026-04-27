#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyController.generated.h"

/**
 * AI controller for all AEnemy actors.
 *
 * Responsibilities:
 * - Owns the UBlackboardComponent and UBehaviorTreeComponent.
 * - Initialises the Blackboard when possessing an AEnemy pawn.
 * - The BehaviorTree itself is started from AEnemy::InitBlackboard()
 *   after patrol points and flags have been written to the Blackboard.
 */
UCLASS()
class UE4SHOOTER_API AEnemyController : public AAIController
{
    GENERATED_BODY()

public:
    AEnemyController();

    /** Called by the engine when this controller takes possession of InPawn. */
    void OnPossess(APawn* InPawn) override;

    /** Returns the Blackboard component owned by this controller. */
    FORCEINLINE class UBlackboardComponent* GetBlackboardComponent() const { return BlackboardComponent; }

private:
    /** Blackboard shared between this controller and the BehaviorTree. */
    UPROPERTY(BlueprintReadWrite,
              Category = "AI Behavior",
              meta = (AllowPrivateAccess = "true"))
        class UBlackboardComponent* BlackboardComponent{ nullptr };

    /** Drives the enemy's decision-making at runtime. */
    UPROPERTY(BlueprintReadWrite,
              Category = "AI Behavior",
              meta = (AllowPrivateAccess = "true"))
        class UBehaviorTreeComponent* BehaviorTreeComponent{ nullptr };
};
