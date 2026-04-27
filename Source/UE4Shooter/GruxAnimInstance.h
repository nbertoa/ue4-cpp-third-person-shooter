#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GruxAnimInstance.generated.h"

UCLASS()
class UE4SHOOTER_API UGruxAnimInstance : public UAnimInstance {
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
		void UpdateAnimationProperties(const float DeltaTime);
	
private:
	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = Movement,
			  meta = (AllowPrivateAccess = "true"))
		float Speed{ 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  meta = (AllowPrivateAccess = "true"))
		class AEnemy* Enemy{ nullptr };
};
