#include "ShooterAnimInstance.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "ShooterCharacter.h"
#include "Weapon.h"

void UShooterAnimInstance::UpdateAnimationProperties(const float DeltaTime) {
    // Try to init ShooterCharacter (if necessary)
    if (ShooterCharacter == nullptr) {
        ShooterCharacter = Cast<AShooterCharacter>(TryGetPawnOwner());

        if (ShooterCharacter == nullptr) {
            return;
        }
    }

    // Speed
    FVector Velocity{ ShooterCharacter->GetVelocity() };
    Velocity.Z = 0.0f;
    Speed = Velocity.Size();

    // IsInAir
    UCharacterMovementComponent* CharacterMovement = ShooterCharacter->GetCharacterMovement();
    check(CharacterMovement);
    bIsInAir = CharacterMovement->IsFalling();

    // IsAccelerating
    const FVector CurrentAcceleration = CharacterMovement->GetCurrentAcceleration();
    bIsAccelerating = CurrentAcceleration.Size() > 0.0f;

    // MovementDeltaYaw and LastMovementDeltaYaw
    if (ShooterCharacter->GetVelocity().Size() > 0.0f) {
        LastMovementDeltaYaw = MovementDeltaYaw;
    }

    const FRotator AimRotation = ShooterCharacter->GetBaseAimRotation();
    const FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(ShooterCharacter->GetVelocity());
    MovementDeltaYaw = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation,
                                                                  AimRotation).Yaw;

    bAiming = ShooterCharacter->GetAiming();
    bCrouching = ShooterCharacter->GetCrouching();
    bEquipping = ShooterCharacter->GetCombatState() == ECombatState::ECS_Equipping;

    AWeapon* EquippedWeapon = ShooterCharacter->GetEquippedWeapon();
    if (EquippedWeapon) {
        EquippedWeaponType = EquippedWeapon->GetWeaponType();
    }    

    UpdateOffsetState();

    UpdateTurnInPlace();

    UpdateAimPitch();

    Lean(DeltaTime);

    bShouldUseFABRIK = (bEquipping || bReloading) == false;
}

void UShooterAnimInstance::NativeInitializeAnimation() {
    ShooterCharacter = Cast<AShooterCharacter>(TryGetPawnOwner());
}

void UShooterAnimInstance::UpdateAimPitch() { 
    if (ShooterCharacter == nullptr) {
        return;
    }

    bReloading = ShooterCharacter->GetCombatState() == ECombatState::ECS_Reloading;
    AimPitch = ShooterCharacter->GetBaseAimRotation().Pitch;
}

void UShooterAnimInstance::Lean(const float DeltaTime) { 
    if (ShooterCharacter == nullptr) {
        return;
    }

    LeanCharacterRotationLastFrame = LeanCharacterRotation;
    LeanCharacterRotation = ShooterCharacter->GetActorRotation();
    const FRotator DeltaRotator{ UKismetMathLibrary::NormalizedDeltaRotator(LeanCharacterRotation,
                                                                            LeanCharacterRotationLastFrame)};
    
    const float TargetDeltaYaw{ DeltaRotator.Yaw / DeltaTime };
    const float Interp{ FMath::FInterpTo(LeanDeltaYaw,
                                         TargetDeltaYaw,
                                         DeltaTime,
                                         6.0f)};

    LeanDeltaYaw = FMath::Clamp(Interp,
                                -90.0f,
                                90.0f);
}

void UShooterAnimInstance::UpdateRecoilWeight() { 
    const float Turning{ GetCurveValue(TEXT("Turning")) };
    if (Turning > 0.0f) {
        RecoilWeight = bReloading || bEquipping ? 1.0f : 0.0f;
    } else {
        if (bCrouching) {
            RecoilWeight = bReloading || bEquipping ? 1.0f : 0.1f;
        } else {
            RecoilWeight = bAiming || bReloading || bEquipping ? 1.0f : 0.5f;
        }
    }
}

void UShooterAnimInstance::UpdateOffsetState() { 
    check(ShooterCharacter);

    if (bReloading) {
        OffsetState = EOffsetState::EOS_Reloading;
    } else if (bIsInAir) {
        OffsetState = EOffsetState::EOS_InAir;
    } else if (ShooterCharacter->GetAiming()) {
        OffsetState = EOffsetState::EOS_Aiming;
    } else {
        OffsetState = EOffsetState::EOS_Hip;
    }
}

void UShooterAnimInstance::UpdateTurnInPlace() {
    if (ShooterCharacter == nullptr) {
        return;
    }

    // If the character is moving, then we do not turn
    if (Speed > 0.0f || bIsInAir) {
        RootYawOffset = 0.0f;
        TurnInPlaceCharacterYawLastFrame = TurnInPlaceCharacterYaw;
        RotationCurveValueLastFrame = 0.0f;
        RotationCurveValue = 0.0f;
    } else {
        TurnInPlaceCharacterYawLastFrame = TurnInPlaceCharacterYaw;
        TurnInPlaceCharacterYaw = ShooterCharacter->GetActorRotation().Yaw;

        // Update root yaw offset and clamp betweem -180 and 180
        const float DeltaYaw{ TurnInPlaceCharacterYaw - TurnInPlaceCharacterYawLastFrame };
        const float Angle{ RootYawOffset - DeltaYaw };
        RootYawOffset = UKismetMathLibrary::NormalizeAxis(Angle);

        // 1.0f if turning
        // 0.0f if not turning
        const float Turning{ GetCurveValue(TEXT("Turning")) };        
        if (Turning > 0.0f) {
            RotationCurveValueLastFrame = RotationCurveValue;
            RotationCurveValue = GetCurveValue(TEXT("Rotation"));
            const float DeltaRotation{ RotationCurveValue - RotationCurveValueLastFrame };

            // Update RootYawOffset with the current DeltaRotation
            // RootYawOffset > 0.0f then we are turning left.
            // RootYawOffset < 0.0f then we are turning right
            RootYawOffset += (RootYawOffset > 0.0f) ? -DeltaRotation : DeltaRotation;

            // If the rotation is greater than 90 degrees, then we turn.
            const float AbsRootYawOffset{ FMath::Abs(RootYawOffset) };
            if (AbsRootYawOffset > 90.0f) {
                const float YawExcess{ AbsRootYawOffset - 90.0f };
                RootYawOffset += (RootYawOffset > 0.0f) ? -YawExcess : YawExcess;
            }
        }        
    }

    UpdateRecoilWeight();
}
