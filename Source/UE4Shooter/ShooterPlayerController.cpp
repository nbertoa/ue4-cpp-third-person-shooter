#include "ShooterPlayerController.h"

#include "Blueprint/UserWidget.h"

AShooterPlayerController::AShooterPlayerController() {

}

void AShooterPlayerController::BeginPlay() { 
    Super::BeginPlay();

    InitHUDOverlay();
}

void AShooterPlayerController::InitHUDOverlay() { 
    if (HUDOverlayClass == nullptr) {
        return;
    }

    HUDOverlay = CreateWidget<UUserWidget>(this,
                                           HUDOverlayClass);
    check(HUDOverlay);
    HUDOverlay->AddToViewport();
    HUDOverlay->SetVisibility(ESlateVisibility::Visible);
}
