#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BulletHitInterface.generated.h"

UINTERFACE(MinimalAPI)
class UBulletHitInterface : public UInterface {
	GENERATED_BODY()
};

class UE4SHOOTER_API IBulletHitInterface {
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent,
			  BlueprintCallable)
		void BulletHit(const FHitResult& HitResult,
					   AActor* Shooter,
					   AController* HitInstigator);
};
