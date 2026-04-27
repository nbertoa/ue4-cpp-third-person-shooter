#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "WeaponType.h"
#include "ShooterAnimInstance.generated.h"

UENUM(BlueprintType)
enum class EOffsetState : uint8 {
	EOS_Aiming UMETA(DisplayName = "Aiming"),
	EOS_Hip UMETA(DisplayName = "Hip"),
	EOS_Reloading UMETA(DisplayName = "Reloading"),
	EOS_InAir UMETA(DisplayName = "InAir"),

	EOS_DefaultMax UMETA(DisplayName = "DefaultMax"),
};

UCLASS()
class UE4SHOOTER_API UShooterAnimInstance : public UAnimInstance {
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void UpdateAnimationProperties(const float DeltaTime);

	// Like BeginPlay for actors
	void NativeInitializeAnimation() override;

protected:
	//
	// Turn In Place
	//

	void UpdateOffsetState();

	void UpdateTurnInPlace();

	void UpdateAimPitch();

	//
	// Lean
	//

	void Lean(const float DeltaTime);

	//
	// Update recoil weight
	//
	void UpdateRecoilWeight();

private:
	//
	// Movement
	//

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		class AShooterCharacter* ShooterCharacter{ nullptr };

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		float Speed{ 0.0f };

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		bool bIsInAir{ false };

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		bool bIsAccelerating{ false };

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		float MovementDeltaYaw{ 0.0f };

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		float LastMovementDeltaYaw{ 0.0f };

	UPROPERTY(VisibleAnywhere, 
			  BlueprintReadOnly, 
			  Category = Movement, 
			  meta = (AllowPrivateAccess = "true"))
		bool bAiming{ false };

	//
	// Turn In Place
	//

	float TurnInPlaceCharacterYaw{ 0.0f };

	float TurnInPlaceCharacterYawLastFrame{ 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Turn In Place",
			  meta = (AllowPrivateAccess = "true"))
	float RootYawOffset{ 0.0f };

	float RotationCurveValue{ 0.0f };

	float RotationCurveValueLastFrame{ 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Turn In Place",
			  meta = (AllowPrivateAccess = "true"))
		float AimPitch{ 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Turn In Place",
			  meta = (AllowPrivateAccess = "true"))
		bool bReloading{ false };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Turn In Place",
			  meta = (AllowPrivateAccess = "true"))
		EOffsetState OffsetState{ EOffsetState::EOS_Hip };

	//
	// Lean
	//

	FRotator LeanCharacterRotation{ FRotator(0.0f) };

	FRotator LeanCharacterRotationLastFrame{ FRotator(0.0f) };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Lean",
			  meta = (AllowPrivateAccess = "true"))
		float LeanDeltaYaw{ 0.0f };

	//
	// Crouch
	//

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Crouching",
			  meta = (AllowPrivateAccess = "true"))
		bool bCrouching{ false };

	//
	// Recoil
	//

	// Change the recoil weight based on turning in place and aiming
	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Recoil",
			  meta = (AllowPrivateAccess = "true"))
		float RecoilWeight{ 1.0f };

	//
	// Equip
	//

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Equip",
			  meta = (AllowPrivateAccess = "true"))
		bool bEquipping{ false };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Equip",
			  meta = (AllowPrivateAccess = "true"))
		EWeaponType EquippedWeaponType { EWeaponType::EWT_SubmachineGun };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Equip",
			  meta = (AllowPrivateAccess = "true"))
		bool bShouldUseFABRIK{ true };
};
