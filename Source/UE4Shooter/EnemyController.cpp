#include "EnemyController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Enemy.h"
#include "UE4Shooter.h"

AEnemyController::AEnemyController()
{
    BlackboardComponent = CreateDefaultSubobject<UBlackboardComponent>(TEXT("BlackboardComponent"));
    check(BlackboardComponent);

    BehaviorTreeComponent = CreateDefaultSubobject<UBehaviorTreeComponent>(TEXT("BehaviorTreeComponent"));
    check(BehaviorTreeComponent);
}

void AEnemyController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    AEnemy* Enemy = Cast<AEnemy>(InPawn);
    if (Enemy == nullptr)
    {
        UE_LOG(LogShooter, Warning, TEXT("AEnemyController::OnPossess — possessed Pawn is not an AEnemy (%s)"),
               *GetNameSafe(InPawn));
        return;
    }

    UBehaviorTree* EnemyBehaviorTree = Enemy->GetBehaviorTree();
    if (EnemyBehaviorTree == nullptr)
    {
        UE_LOG(LogShooter, Warning, TEXT("AEnemyController::OnPossess — %s has no BehaviorTree assigned"),
               *GetNameSafe(Enemy));
        return;
    }

    // Guard against a BehaviorTree asset that has no Blackboard assigned in the editor.
    // Without this check, dereferencing a null BlackboardAsset causes an immediate crash.
    if (EnemyBehaviorTree->BlackboardAsset == nullptr)
    {
        UE_LOG(LogShooter, Warning,
               TEXT("AEnemyController::OnPossess — BehaviorTree '%s' has no BlackboardAsset assigned"),
               *GetNameSafe(EnemyBehaviorTree));
        return;
    }

    BlackboardComponent->InitializeBlackboard(*EnemyBehaviorTree->BlackboardAsset);
}
