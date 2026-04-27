#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShooterPlayerController.generated.h"

UCLASS()
class UE4SHOOTER_API AShooterPlayerController : public APlayerController {
	GENERATED_BODY()	

public:
	AShooterPlayerController();

protected:
	void BeginPlay() override;

private:
	//
	// HUD Overlay
	//

	void InitHUDOverlay();

    //
	// HUD Overlay
	//

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = Widget,
			  meta = (AllowPrivateAccess = "true"))
		TSubclassOf<class UUserWidget> HUDOverlayClass;

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = Widget,
			  meta = (AllowPrivateAccess = "true"))
	class UUserWidget* HUDOverlay{ nullptr };
};
