#include "GruxAnimInstance.h"

#include "Enemy.h"

void UGruxAnimInstance::UpdateAnimationProperties(const float DeltaTime) {
    if (Enemy == nullptr) {
        Enemy = Cast<AEnemy>(TryGetPawnOwner());

        if (Enemy == nullptr) {
            return;
        }
    }

    // Speed
    FVector Velocity{ Enemy->GetVelocity() };
    Velocity.Z = 0.0f;
    Speed = Velocity.Size();
}
