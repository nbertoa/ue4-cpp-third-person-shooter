#include "ShooterCharacter.h"

#include "Ammo.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BulletHitInterface.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "DrawDebugHelpers.h"
#include "Enemy.h"
#include "EnemyController.h"
#include "Engine/SkeletalMeshSocket.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Item.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundCue.h"
#include "UE4Shooter.h"
#include "Weapon.h"

AShooterCharacter::AShooterCharacter() {
	PrimaryActorTick.bCanEverTick = true;

	// Camera boom
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 240.0f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->SocketOffset = FVector(0.0f,
									   35.0f,
									   80.0f);

	// Follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom,
								  USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// The controller rotation affects the camera rotation.
	// The controller rotation does not affect this character rotation.
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = true;

	// Character movement
	UCharacterMovementComponent* CharMovement = GetCharacterMovement();
	check(CharMovement);
	CharMovement->bOrientRotationToMovement = false; // Movement in the input direction
	CharMovement->RotationRate = FRotator{ 0.0f,    // at this rotation rate
										   540.0f,
										   0.0f };
	CharMovement->JumpZVelocity = 600.0f;
	CharMovement->AirControl = 0.2f;
	CharMovement->MaxWalkSpeed = BaseMovementSpeed;

	// Hand scene component
	HandSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("HandSceneComponent"));

	// Interp scene components
	InterpComp1 = CreateDefaultSubobject<USceneComponent>(TEXT("InterpComp1"));
	InterpComp1->SetupAttachment(GetFollowCamera());
	InterpComp2 = CreateDefaultSubobject<USceneComponent>(TEXT("InterpComp2"));
	InterpComp2->SetupAttachment(GetFollowCamera());
	InterpComp3 = CreateDefaultSubobject<USceneComponent>(TEXT("InterpComp3"));
	InterpComp3->SetupAttachment(GetFollowCamera());
	InterpComp4 = CreateDefaultSubobject<USceneComponent>(TEXT("InterpComp4"));
	InterpComp4->SetupAttachment(GetFollowCamera());
	InterpComp5 = CreateDefaultSubobject<USceneComponent>(TEXT("InterpComp5"));
	InterpComp5->SetupAttachment(GetFollowCamera());
	InterpComp6 = CreateDefaultSubobject<USceneComponent>(TEXT("InterpComp6"));
	InterpComp6->SetupAttachment(GetFollowCamera());

	// Weapon interp scene component
	WeaponInterpComp = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponInterpComp"));
	WeaponInterpComp->SetupAttachment(GetFollowCamera());
}

void AShooterCharacter::IncrementOverlappedItemCount(const uint8 Amount) { 
	OverlappedItemCount += Amount;
	bShouldTraceForItems = true;
}

void AShooterCharacter::DecrementOverlappedItemCount(const uint8 Amount) { 

	if (OverlappedItemCount <= Amount ) {
		OverlappedItemCount = 0;
		bShouldTraceForItems = false;
	} else {
		OverlappedItemCount -= Amount;
		bShouldTraceForItems = true;
	}
}

void AShooterCharacter::PickItem(AItem* Item) { 
	check(Item);

	Item->PlayEquipSound();
	
	AWeapon* WeaponItem = Cast<AWeapon>(Item);
	if (WeaponItem) {
		if (Inventory.Num() < InventoryCapacity) {
			WeaponItem->SetSlotIndex(Inventory.Num());
			Inventory.Add(WeaponItem);
			WeaponItem->SetItemState(EItemState::EIS_PickedUp);
		} else {
			SwapWeapon(WeaponItem);
		}				
	} else {
		AAmmo* AmmoItem = Cast<AAmmo>(Item);
		if (AmmoItem) {
			PickupAmmo(AmmoItem);
		}
	}
}

FVector AShooterCharacter::GetInterpLocation(const int32 Index) const {
	check(0 <= Index && Index < InterpLocations.Num());

	return InterpLocations[Index].SceneComponent->GetComponentLocation();
}

void AShooterCharacter::BeginPlay() {
	Super::BeginPlay();	

	// Init default camera field of view
	check(FollowCamera);
	CameraDefaultFOV = FollowCamera->FieldOfView;

	SpawnDefaultWeapon();

	Inventory.Add(EquippedWeapon);

	InitAmmo();

	InitInterpLocations();
}

void AShooterCharacter::MoveForward(const float Value) {
	check(Controller);

	if (Value == 0.0f) {
		return;
	}

	const FRotator Rotation{ Controller->GetControlRotation() };
	const FRotator YawRotation{ 0.0f,
								Rotation.Yaw,
								0.0f };
	const FVector Direction{ FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X) };
	AddMovementInput(Direction,
					 Value);
}

void AShooterCharacter::MoveRight(const float Value) {
	check(Controller);

	if (Value == 0.0f) {
		return;
	}

	const FRotator Rotation{Controller->GetControlRotation()};
	const FRotator YawRotation{ 0.0f,
								Rotation.Yaw,
								0.0f };
	const FVector Direction{FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y)};
	AddMovementInput(Direction,
					 Value);
}

void AShooterCharacter::FireWeapon() {
	if (EquippedWeapon == nullptr || 
		CombatState != ECombatState::ECS_Unoccupied ||
		WeaponHasAmmo() == false) {
		return;
	}

	FVector CrosshairWorldLocation;
	FVector CrosshairWorldDirection;
	const bool bScreenToWorld = GetCrosshairWorldLocationAndDirection(CrosshairWorldLocation,
																	  CrosshairWorldDirection);
	if (bScreenToWorld == false) {
		return;
	}

	USkeletalMeshComponent* WeaponMesh = EquippedWeapon->GetItemMesh();
	check(WeaponMesh);
	const USkeletalMeshSocket* BarrelSocket = WeaponMesh->GetSocketByName("BarrelSocket");
	if (BarrelSocket == nullptr) {
		return;
	}

	PlayFireSound();

	PlayHipFireAnimationMontage();

	const FTransform BarrelSocketTransform = BarrelSocket->GetSocketTransform(WeaponMesh);
	SpawnMuzzleFlashParticles(BarrelSocketTransform);
		
	const FHitResult FireImpactHitResult = GetFireImpactHitResult(CrosshairWorldLocation,
																  CrosshairWorldDirection,
																  BarrelSocketTransform);

	const FVector& FireImpactLocation = FireImpactHitResult.Location;

	if (TryToSpawnBulletHitParticles(FireImpactHitResult) == false) {
		SpawnFireImpactPointParticles(FireImpactLocation);
	}
		
	SpawnBeamParticles(BarrelSocketTransform,
					   FireImpactLocation);

	StartCrosshairBulletFire();

	EquippedWeapon->DecrementAmmo();

	StartAutomaticFireTimer();

	EquippedWeapon->StartSlideTimer();
}

void AShooterCharacter::AimButtonPressed() { 
	bAimingButtonPressed = true;

	if (CombatState != ECombatState::ECS_Reloading &&
		CombatState != ECombatState::ECS_Equipping &&
		CombatState != ECombatState::ECS_Stunned) {
		BeginAiming();
	}
}

void AShooterCharacter::AimButtonReleased() { 
	bAimingButtonPressed = false;

	EndAiming();
}

void AShooterCharacter::BeginAiming() { 
	bAiming = true;

	GetCharacterMovement()->MaxWalkSpeed = CrouchMovementSpeed;
}

void AShooterCharacter::EndAiming() { 
	bAiming = false;

	if (bCrouching == false) {
		GetCharacterMovement()->MaxWalkSpeed = BaseMovementSpeed;
	}
}

void AShooterCharacter::UpdateCameraFOV(const float DeltaTime) { 
	check(FollowCamera);

	const float TargetCameraFOV = bAiming ? CameraAimFOV : CameraDefaultFOV;

	FollowCamera->FieldOfView = FMath::FInterpTo(FollowCamera->FieldOfView,
												 TargetCameraFOV,
												 DeltaTime,
												 AimInterpSpeed);
}

void AShooterCharacter::SpawnDefaultWeapon() { 
	if (DefaultWeaponClass == nullptr) {
		return;
	}

	AWeapon* NewWeapon = GetWorld()->SpawnActor<AWeapon>(DefaultWeaponClass);
	NewWeapon->SetSlotIndex(0);
	EquipWeapon(NewWeapon);
}

void AShooterCharacter::EquipWeapon(AWeapon* NewWeapon,
									const bool bSwapping) {
	if (NewWeapon == nullptr) {
		return;
	}

	// Ignore collision
	NewWeapon->GetAreaSphere()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	NewWeapon->GetCollisionBox()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);

	// Equip weapon
	const USkeletalMeshSocket* HandSocket = GetMesh()->GetSocketByName(FName("RightHandSocket"));
	check(HandSocket);
	HandSocket->AttachActor(NewWeapon,
							GetMesh());

	// -1 = no EquippedWeapon yet.
	// No need to reverse the icon animation.
	const int32 PreviousSlotIndex = EquippedWeapon == nullptr ? -1 : EquippedWeapon->GetSlotIndex();

	if (bSwapping == false) {
		EquipItemDelegate.Broadcast(PreviousSlotIndex,
									NewWeapon->GetSlotIndex());
	}

	EquippedWeapon = NewWeapon;
	EquippedWeapon->SetItemState(EItemState::EIS_Equipped);
	EquippedWeapon->SetCharacter(this);
}

void AShooterCharacter::DropWeapon() { 
	if (EquippedWeapon == nullptr) {
		return;
	}

	// Detach the weapon
	USkeletalMeshComponent* ItemMesh = EquippedWeapon->GetItemMesh();
	check(ItemMesh);

	const FDetachmentTransformRules DetachmentTransformRules(EDetachmentRule::KeepWorld,
															 true);
	ItemMesh->DetachFromComponent(DetachmentTransformRules);

	// Change its state
	EquippedWeapon->SetItemState(EItemState::EIS_Falling);
	EquippedWeapon->ThrowWeapon();
}

void AShooterCharacter::SelectButtonPressed() { 
	if (TraceHitItemLastFrame == nullptr ||
		CombatState != ECombatState::ECS_Unoccupied) {
		return;
	}

	TraceHitItemLastFrame->StartItemInterpCurve(this, true);
	TraceHitItemLastFrame = nullptr;	
}

void AShooterCharacter::SelectButtonReleased() { 
 
}

void AShooterCharacter::SwapWeapon(AWeapon* WeaponToSwap) { 
	check(WeaponToSwap);

	const int32 EquippedWeaponSlotIndex = EquippedWeapon->GetSlotIndex();
	if (Inventory.Num() - 1 >= EquippedWeaponSlotIndex) {
		Inventory[EquippedWeaponSlotIndex] = WeaponToSwap;
		WeaponToSwap->SetSlotIndex(EquippedWeaponSlotIndex);
	}

	DropWeapon();
	EquipWeapon(WeaponToSwap,
				true);	
}

void AShooterCharacter::PickupAmmo(AAmmo* AmmoToPickup) { 
	check(AmmoToPickup);

	const EAmmoType AmmoType = AmmoToPickup->GetAmmoType();
	if (AmmoCountByType.Contains(AmmoType) == false) {
		return;
	}

	AmmoCountByType[AmmoType] += AmmoToPickup->GetAmmoCount();

	// Automatically reload the weapon if its clip is empty.
	if (EquippedWeapon->GetAmmoType() == AmmoType &&
		EquippedWeapon->IsClipEmpty()) {
		ReloadWeapon();
	}

	AmmoToPickup->Destroy();
}

void AShooterCharacter::ReloadButtonPressed() { 
	ReloadWeapon();
}

void AShooterCharacter::ReloadWeapon() {
	check(EquippedWeapon);

	if (EquippedWeapon->IsClipFull() ||
		CombatState != ECombatState::ECS_Unoccupied ||
		CarryingEquippedWeaponAmmo() == false) {
		return;
	}

	if (bAiming) {
		EndAiming();
	}

	CombatState = ECombatState::ECS_Reloading;

	// Check if we have the corresponding ammo type to reload
	PlayReloadAnimationMontage();	
}

void AShooterCharacter::MouseYaw(const float Value) {
	const float YawRate = bAiming ? MouseAimYawRate : MouseHipYawRate;
	AddControllerYawInput(Value * YawRate);
}

void AShooterCharacter::MousePitch(const float Value) {
	const float PitchRate = bAiming ? MouseAimPitchRate : MouseHipPitchRate;
	AddControllerPitchInput(Value * PitchRate);
}

void AShooterCharacter::Jump() { 
	if (bCrouching) {
		bCrouching = false;
		GetCharacterMovement()->MaxWalkSpeed = BaseMovementSpeed;
	} else {
		ACharacter::Jump();
	}
}

void AShooterCharacter::InterpCapsuleHalfHeight(const float DeltaTime) { 
	const float TargetCapsuleHalfHeight = bCrouching ? CrouchingCapsuleHalfHeight : StandingCapsuleHalfHeight;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	check(Capsule);
	const float CurrentCapsuleHalfHeight = Capsule->GetScaledCapsuleHalfHeight();

	const float NewCapsuleHalfHeight{ FMath::FInterpTo(CurrentCapsuleHalfHeight,
													   TargetCapsuleHalfHeight,
													   DeltaTime,
													   20.0f)};
	Capsule->SetCapsuleHalfHeight(NewCapsuleHalfHeight);

	// Apply an offset to the mesh, given the capsule height change
	// Negative if crouching, otherwise, standing.
	const float DeltaCapsuleHalfHeight{ NewCapsuleHalfHeight - CurrentCapsuleHalfHeight };
	const FVector MeshOffset(0.0f,
							 0.0f,
							 -DeltaCapsuleHalfHeight);
	GetMesh()->AddLocalOffset(MeshOffset);
}

void AShooterCharacter::UpdateCrosshairSpreadMultiplier(const float DeltaTime) {
	UpdateCrosshairMovingFactor(DeltaTime);
	UpdateCrosshairInAirFactor(DeltaTime);
	UpdateCrosshairAimingFactor(DeltaTime);
	UpdateCrosshairShootingFactor(DeltaTime);

	CrosshairSpreadMultiplier = 
		0.5f * CrosshairMovingFactor +
		CrosshairInAirFactor - 
		CrosshairAimingFactor +
		CrosshairShootingFactor;
}

void AShooterCharacter::TraceForItems() { 
	if (bShouldTraceForItems) {
		UpdateItemsInSight();		
	} else if(TraceHitItemLastFrame) {
		TraceHitItemLastFrame->DisableWidgetVisibility();
	}
}

void AShooterCharacter::GrabClip() { 
	if (EquippedWeapon == nullptr) {
		return;
	}

	USkeletalMeshComponent* WeaponMesh = EquippedWeapon->GetItemMesh();
	const FName& ClipBoneName{ EquippedWeapon->GetClipBoneName() };
	const int32 ClipBoneIndex{ WeaponMesh->GetBoneIndex(ClipBoneName) };
	ClipTransform = WeaponMesh->GetBoneTransform(ClipBoneIndex);

	check(HandSceneComponent);
	FAttachmentTransformRules AttachmentRules(EAttachmentRule::KeepRelative,
											  true);
	HandSceneComponent->AttachToComponent(GetMesh(),
										  AttachmentRules,
										  FName(TEXT("Hand_L")));
	HandSceneComponent->SetWorldTransform(ClipTransform);

	EquippedWeapon->SetMovingClip(true);
}

void AShooterCharacter::ReleaseClip() { 
	if (EquippedWeapon == nullptr) {
		return;
	}

	EquippedWeapon->SetMovingClip(false);
}

void AShooterCharacter::CrouchButtonPressed() {
	if (GetCharacterMovement()->IsFalling()) {
		return;
	}

	bCrouching = true;

	UCharacterMovementComponent* CharMovement = GetCharacterMovement();
	check(CharMovement);
	CharMovement->MaxWalkSpeed = CrouchMovementSpeed;
	CharMovement->GroundFriction = CrouchingGroundFriction;
}

void AShooterCharacter::CrouchButtonReleased() { 
	if (GetCharacterMovement()->IsFalling()) {
		return;
	}
	
	bCrouching = false;

	UCharacterMovementComponent* CharMovement = GetCharacterMovement();
	check(CharMovement);
	CharMovement->MaxWalkSpeed = BaseMovementSpeed;
	CharMovement->GroundFriction = BaseGroundFriction;
}

void AShooterCharacter::EndStun() { 
	CombatState = ECombatState::ECS_Unoccupied;

	if (bAimingButtonPressed) {
		BeginAiming();
	}
}

void AShooterCharacter::PlayFireSound() {
	check(EquippedWeapon);
	check(EquippedWeapon->GetFireSound());

	UGameplayStatics::PlaySound2D(this,
								  EquippedWeapon->GetFireSound());
}

void AShooterCharacter::SpawnBeamParticles(const FTransform& ParticlesTransform,
										   const FVector& BeamEndLocation) { 
	if (BeamParticles == nullptr) {
		return;
	}

	UParticleSystemComponent* Beam = UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),
																			  BeamParticles,
																			  ParticlesTransform);
	Beam->SetVectorParameter(FName("Target"),
							 BeamEndLocation);
}

void AShooterCharacter::SpawnMuzzleFlashParticles(const FTransform& ParticlesTransform) { 
	check(EquippedWeapon);
	check(EquippedWeapon->GetMuzzleFlash());

	UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),
											 EquippedWeapon->GetMuzzleFlash(),
											 ParticlesTransform);
}

void AShooterCharacter::SpawnFireImpactPointParticles(const FVector& ParticlesLocation) { 
	if (FireImpactPointParticles == nullptr) {
		return;
	}

	UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),
											 FireImpactPointParticles,
											 ParticlesLocation);
}

void AShooterCharacter::PlayHipFireAnimationMontage() { 
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr || HipFireMontage == nullptr) {
		return;
	}

	AnimInstance->Montage_Play(HipFireMontage);
	AnimInstance->Montage_JumpToSection(FName("StartFire"));
}

void AShooterCharacter::PlayReloadAnimationMontage() { 
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr || 
		ReloadMontage == nullptr) {
		return;
	}

	check(EquippedWeapon);
	const FName& ReloadMontageSection = EquippedWeapon->GetReloadMontageSection();

	AnimInstance->Montage_Play(ReloadMontage);
	AnimInstance->Montage_JumpToSection(ReloadMontageSection);
}

void AShooterCharacter::PlayDeathMontage() { 
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr ||
		DeathMontage == nullptr) {
		return;
	}

	AnimInstance->Montage_Play(DeathMontage);
}

void AShooterCharacter::Die(AController* EventInstigator) {
	AEnemyController* EnemyController = Cast<AEnemyController>(EventInstigator);
	if (EnemyController) {
		EnemyController->GetBlackboardComponent()->SetValueAsBool(FName("CharacterDead"),
																  true);
	}

	PlayDeathMontage();
}

bool AShooterCharacter::GetCrosshairWorldLocationAndDirection(FVector& WorldLocation, 
															  FVector& WorldDirection) const{
	check(GEngine);
	check(GEngine->GameViewport);

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);

	const FVector2D CrosshairScreenLocation{ ViewportSize.X * 0.5f, ViewportSize.Y * 0.5f };
	return UGameplayStatics::DeprojectScreenToWorld(UGameplayStatics::GetPlayerController(this, 0),
													CrosshairScreenLocation,
													WorldLocation,
													WorldDirection);
}

FHitResult AShooterCharacter::GetFireImpactHitResult(const FVector& CrosshairWorldLocation,
													 const FVector& CrosshairWorldDirection,
													 const FTransform& BarrelSocketTransform) const {
	// Line trace from crosshair.
	FHitResult ScreenLineTraceHit;
	FVector FireImpactLocation;
	TraceUnderCrosshair(ScreenLineTraceHit,
						FireImpactLocation);

	// Line trace from gun barrel location
	// to fire impact location 
	FHitResult FireImpactHitResult;
	const FVector WeaponLineTraceStart{ BarrelSocketTransform.GetLocation() };
	const FVector WeaponLineTraceStartToEnd{ FireImpactLocation - WeaponLineTraceStart };
	const FVector WeaponLineTraceEnd{ WeaponLineTraceStart + WeaponLineTraceStartToEnd * 1.25f };
	GetWorld()->LineTraceSingleByChannel(FireImpactHitResult,
										 WeaponLineTraceStart,
										 WeaponLineTraceEnd,
										 ECollisionChannel::ECC_Visibility);

	if (FireImpactHitResult.bBlockingHit == false) {
		FireImpactHitResult.Location = FireImpactLocation;
	}

	return FireImpactHitResult;
}

void AShooterCharacter::FinishReloading() { 
	check(EquippedWeapon);

	if (CombatState == ECombatState::ECS_Stunned) {
		return;
	}

	CombatState = ECombatState::ECS_Unoccupied;

	if (bAimingButtonPressed) {
		BeginAiming();
	}

	const EAmmoType AmmoType{ EquippedWeapon->GetAmmoType() };
	if (AmmoCountByType.Contains(AmmoType) == false) {
		return;
	}

	const int32 CarriedAmmo = AmmoCountByType[AmmoType];
	const int32 MagazineEmptySpace = EquippedWeapon->GetMagazineEmptySpace();

	if (MagazineEmptySpace > CarriedAmmo) {
		EquippedWeapon->ReloadAmmo(CarriedAmmo);
		AmmoCountByType[AmmoType] = 0;
	} else {
		EquippedWeapon->ReloadAmmo(MagazineEmptySpace);
		AmmoCountByType[AmmoType] -= MagazineEmptySpace;
	}
}

void AShooterCharacter::FinishEquipping() { 
	if (CombatState == ECombatState::ECS_Stunned) {
		return;
	}

	CombatState = ECombatState::ECS_Unoccupied;

	if (bAimingButtonPressed) {
		BeginAiming();
	}
}

bool AShooterCharacter::TryToSpawnBulletHitParticles(const FHitResult& FireImpactHitResult) { 
	if (FireImpactHitResult.Actor.IsValid()) {
		AActor* FireImpactActor = FireImpactHitResult.Actor.Get();

		IBulletHitInterface* BulletHitInterface = Cast<IBulletHitInterface>(FireImpactActor);
		if (BulletHitInterface) {
			BulletHitInterface->BulletHit_Implementation(FireImpactHitResult,
														 this,
														 GetController());
		}

		AEnemy* HitEnemy = Cast<AEnemy>(FireImpactActor);
		if (HitEnemy) {
			const FString HitBoneName = FireImpactHitResult.BoneName.ToString();
			const bool IsHeadShot = HitBoneName == HitEnemy->GetHeadBoneName();
			const float FinalDamage = IsHeadShot ? EquippedWeapon->GetHeadShotDamage() : EquippedWeapon->GetDamage();

			UGameplayStatics::ApplyDamage(FireImpactActor,
										  FinalDamage,
										  GetController(),
										  this,
										  UDamageType::StaticClass());

			HitEnemy->ShowHitNumber(FinalDamage,
									FireImpactHitResult.Location,
									IsHeadShot);
		}

		return true;
	} else {
		return false;
	}
}

void AShooterCharacter::FireButtonPressed() {
	bFireButtonPressed = true;

	FireWeapon();
}

void AShooterCharacter::FireButtonReleased() { 
	bFireButtonPressed = false;	
}

void AShooterCharacter::StartAutomaticFireTimer() { 
	check(EquippedWeapon);

	CombatState = ECombatState::ECS_FireTimerInProgress;

	GetWorldTimerManager().SetTimer(AutomaticFireTimer,
									this,
									&AShooterCharacter::ResetAutomaticFire,
									EquippedWeapon->GetAutoFireRate());
}

void AShooterCharacter::ResetAutomaticFire() { 
	CombatState = ECombatState::ECS_Unoccupied;
	
	if (EquippedWeapon == nullptr ||
		CombatState == ECombatState::ECS_Stunned) {
		return;
	}

	if (WeaponHasAmmo()) {
		if (bFireButtonPressed &&
			EquippedWeapon->IsAutomatic()) {
			FireWeapon();
		}
	} else {
		ReloadWeapon();
	}
}

void AShooterCharacter::UpdateCrosshairMovingFactor(const float DeltaTime) { 
	const FVector2D WalkSpeedRange{ 0.0f, 600.0f };
	const FVector2D MovingFactorRange{ 0.5f, 1.0f };
	FVector Velocity{ GetVelocity() };
	Velocity.Z = 0.0f;

	CrosshairMovingFactor = FMath::GetMappedRangeValueClamped(WalkSpeedRange,
															  MovingFactorRange,
															  Velocity.Size());
}

void AShooterCharacter::UpdateCrosshairInAirFactor(const float DeltaTime) { 
	// If the character is falling we spred the crosshairs slowly while in air.
	// Otherwise, we shrink the crosshairs rapidly while on the ground.
	const float Target = GetCharacterMovement()->IsFalling() ? 2.25f : 0.0f;
	const float InterpSpeed = GetCharacterMovement()->IsFalling() ? 2.25f : 30.0f;
	CrosshairInAirFactor = FMath::FInterpTo(CrosshairInAirFactor,
											Target,
											DeltaTime,
											InterpSpeed);
}

void AShooterCharacter::UpdateCrosshairAimingFactor(const float DeltaTime) { 
	// If the character is aiming, we shrink the crosshair a small amount very quickly.
	// Otherwise, we spread crosshair back to normal very quickly
	const float Target = bAiming ? 0.3f : 0.0f;
	const float InterpSpeed = 30.0f;
	CrosshairAimingFactor = FMath::FInterpTo(CrosshairAimingFactor,
											 Target,
											 DeltaTime,
											 InterpSpeed);
}

void AShooterCharacter::UpdateCrosshairShootingFactor(const float DeltaTime) { 
	// If the character is firing a bullet, we shrink the crossh
	// Otherwise, 
	const float Target = bFiringBullet ? 0.3f : 0.0f;
	const float InterpSpeed = 60.0f;
	CrosshairShootingFactor = FMath::FInterpTo(CrosshairShootingFactor,
											   Target,
											   DeltaTime,
											   InterpSpeed);
}

void AShooterCharacter::FinishCrosshairBulletFire() {
	bFiringBullet = false;
}

void AShooterCharacter::StartCrosshairBulletFire() {
	bFiringBullet = true;

	FTimerManager& TimerManager = GetWorldTimerManager();
	TimerManager.SetTimer(CrosshairShootTimer,
						  this,
						  &AShooterCharacter::FinishCrosshairBulletFire,
						  ShootTimeDuration);
}

void AShooterCharacter::TraceUnderCrosshair(FHitResult& HitResult,
											FVector& HitLocation) const {
	FVector CrosshairWorldLocation;
	FVector CrosshairWorldDirection;
	const bool bSucceeded = GetCrosshairWorldLocationAndDirection(CrosshairWorldLocation,
																  CrosshairWorldDirection);

	if (bSucceeded == false) {		
		return;
	}

	// Trace from crosshair world location outward
	const FVector Start{ CrosshairWorldLocation };
	const FVector End{ Start + CrosshairWorldDirection * 50'000.0f };
	GetWorld()->LineTraceSingleByChannel(HitResult,
										 Start,
										 End,
										 ECollisionChannel::ECC_Visibility);

	HitLocation = HitResult.bBlockingHit ? HitResult.Location : End;
}

void AShooterCharacter::UpdateItemsInSight() {
	FHitResult ItemHitResult;
	FVector ItemHitLocation;
	TraceUnderCrosshair(ItemHitResult,
						ItemHitLocation);
	if (ItemHitResult.bBlockingHit) {
		// Show traced item widget (if any)
		AItem* HitItem = Cast<AItem>(ItemHitResult.Actor);

		const AWeapon* TraceHitWeapon = Cast<AWeapon>(HitItem);

		if (TraceHitWeapon) {
			if (HighlightedSlotIndex == -1) {
				HighlightInventorySlot();
			}
		} else if (HighlightedSlotIndex != -1) {
			UnhighlightInventorySlot();
		}

		if (HitItem && 
			HitItem->GetItemState() == EItemState::EIS_EquipInterping) {
			HitItem = nullptr;
		}

		if (HitItem) {
			HitItem->EnableWidgetVisibility();
			HitItem->SetInventoryFull(Inventory.Num() >= InventoryCapacity);
		}

		// Hide previous traced item widget (if any and different)
		if (TraceHitItemLastFrame && 
			HitItem != TraceHitItemLastFrame) {
			TraceHitItemLastFrame->DisableWidgetVisibility();
		}

		TraceHitItemLastFrame = HitItem;
	}
}

void AShooterCharacter::InitInterpLocations() { 
	FInterpLocation InterpLocation;
	InterpLocation.ItemCount = 0;

	InterpLocation.SceneComponent = WeaponInterpComp;
	InterpLocations.Add(InterpLocation);

	InterpLocation.SceneComponent = InterpComp1;
	InterpLocations.Add(InterpLocation);

	InterpLocation.SceneComponent = InterpComp2;
	InterpLocations.Add(InterpLocation);

	InterpLocation.SceneComponent = InterpComp3;
	InterpLocations.Add(InterpLocation);

	InterpLocation.SceneComponent = InterpComp4;
	InterpLocations.Add(InterpLocation);

	InterpLocation.SceneComponent = InterpComp5;
	InterpLocations.Add(InterpLocation);

	InterpLocation.SceneComponent = InterpComp6;
	InterpLocations.Add(InterpLocation);
}

void AShooterCharacter::AddInterpLocationItemCount(const int32 InterpLocationIndex) { 
	check(0 <= InterpLocationIndex && InterpLocationIndex < InterpLocations.Num());

	InterpLocations[InterpLocationIndex].ItemCount += 1;
}

void AShooterCharacter::ResetPickupSoundTimer() { 
	bCanPlayPickupSound = true;
}

void AShooterCharacter::ResetEquipSoundTimer() { 
	bCanPlayEquipSound = true;
}

void AShooterCharacter::SubtractInterpLocationItemCount(const int32 InterpLocationIndex) {
	check(0 <= InterpLocationIndex && InterpLocationIndex < InterpLocations.Num());
	check(InterpLocations[InterpLocationIndex].ItemCount > 0);

	InterpLocations[InterpLocationIndex].ItemCount -= 1;
}

FVector AShooterCharacter::GetWeaponInterpLocation() const {
	return InterpLocations[0].SceneComponent->GetComponentLocation();
}

bool AShooterCharacter::TryToStartPickupSoundTimer() {
	if (bCanPlayPickupSound) {
		StartPickupSoundTimer();

		return true;
	} else {
		return false;
	}
}

bool AShooterCharacter::TryToStartEquipSoundTimer() {
	if (bCanPlayEquipSound) {
		StartEquipSoundTimer();

		return true;
	} else {
		return false;
	}
}

void AShooterCharacter::StartPickupSoundTimer() { 
	bCanPlayPickupSound = false;

	GetWorldTimerManager().SetTimer(PickupSoundTimer,
									this,
									&AShooterCharacter::ResetPickupSoundTimer,
									PickupSoundResetTime);
}

void AShooterCharacter::StartEquipSoundTimer() { 
	bCanPlayEquipSound = false;

	GetWorldTimerManager().SetTimer(EquipSoundTimer,
									this,
									&AShooterCharacter::ResetEquipSoundTimer,
									EquipSoundResetTime);
}

int32 AShooterCharacter::GetItemInterpLocationIndex() {
	// We begin from 0 because the zero index is the weapon 
	// interp location
	int32 LowestIndex = 0;
	int32 LowestItemCount = INT_MAX;

	for (int32 i = 1; i < InterpLocations.Num(); ++i) {
		const int32 CurrentItemCount = InterpLocations[i].ItemCount;
		if (CurrentItemCount < LowestItemCount) {
			LowestIndex = i;
			LowestItemCount = CurrentItemCount;
		}
	}

	check(LowestIndex != 0);

	AddInterpLocationItemCount(LowestIndex);

	return LowestIndex;
}

void AShooterCharacter::InitAmmo() { 
	AmmoCountByType.Add(EAmmoType::EAT_9mm,
						Starting9mmAmmoCount);

	AmmoCountByType.Add(EAmmoType::EAT_AR,
						StartingARAmmoCount);
}

bool AShooterCharacter::WeaponHasAmmo() const {
	return EquippedWeapon != nullptr && EquippedWeapon->GetAmmoCount() > 0;
}

bool AShooterCharacter::CarryingEquippedWeaponAmmo() const {
	if (EquippedWeapon == nullptr) {
		return false;
	}

	const EAmmoType AmmoType = EquippedWeapon->GetAmmoType();
	return AmmoCountByType.Contains(AmmoType) && AmmoCountByType[AmmoType] > 0;
}

void AShooterCharacter::InventoryKeyPressed(const int32 DestSlotIndex) {
	check(EquippedWeapon);

	const int32 EquippedWeaponSlotIndex = EquippedWeapon->GetSlotIndex();
	if (EquippedWeaponSlotIndex == DestSlotIndex) {
		return;
	}

	ExchangeInventoryItems(EquippedWeaponSlotIndex,
						   DestSlotIndex);
}

void AShooterCharacter::FKeyPressed() {
	InventoryKeyPressed(0);
}

void AShooterCharacter::OneKeyPressed() {
	InventoryKeyPressed(1);
}

void AShooterCharacter::TwoKeyPressed() { 
	InventoryKeyPressed(2);
}

void AShooterCharacter::ThreeKeyPressed() { 
	InventoryKeyPressed(3);
}

void AShooterCharacter::FourKeyPressed() { 
	InventoryKeyPressed(4);
}

void AShooterCharacter::FiveKeyPressed() { 
	InventoryKeyPressed(5);
}

void AShooterCharacter::ExchangeInventoryItems(const int32 CurrentItemIndex, 
											   const int32 NewItemIndex) { 

	const bool bCanExchangeItems =
		CurrentItemIndex != NewItemIndex &&
		NewItemIndex < Inventory.Num() &&
		(CombatState == ECombatState::ECS_Equipping ||
		 CombatState == ECombatState::ECS_Unoccupied);

	if (bCanExchangeItems) {
		if (bAiming) {
			EndAiming();
		}

		AWeapon* OldEquippedWeapon = EquippedWeapon;
		AWeapon* NewWeapon = Cast<AWeapon>(Inventory[NewItemIndex]);
		EquipWeapon(NewWeapon);

		OldEquippedWeapon->SetItemState(EItemState::EIS_PickedUp);
		NewWeapon->SetItemState(EItemState::EIS_Equipped);

		CombatState = ECombatState::ECS_Equipping;

		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		check(AnimInstance);
		if (EquipMontage) {
			AnimInstance->Montage_Play(EquipMontage,
									   1.0f);
			AnimInstance->Montage_JumpToSection(FName("Equip"));
		}

		NewWeapon->PlayEquipSound(true);
	}
}

int32 AShooterCharacter::GetEmptyInventorySlotIndex() const {
	for (int32 i = 0; i < Inventory.Num(); ++i) {
		if (Inventory[i] == nullptr) {
			return i;
		}
	}

	// Inventory is full
	if (Inventory.Num() < InventoryCapacity) {
		return Inventory.Num();
	}

	return -1;
}

void AShooterCharacter::HighlightInventorySlot() { 
	const int32 EmptySlotIndex{ GetEmptyInventorySlotIndex() };
	HighlightIconDelegate.Broadcast(EmptySlotIndex,
									true);
	HighlightedSlotIndex = EmptySlotIndex;
}

EPhysicalSurface AShooterCharacter::GetSurfaceType() {
	FHitResult HitResult;
	const FVector Start{ GetActorLocation() };
	const FVector End{ Start + FVector(0.0f,
									   0.0f,
									   -400.0f) };

	FCollisionQueryParams QueryParams;
	QueryParams.bReturnPhysicalMaterial = true;

	GetWorld()->LineTraceSingleByChannel(HitResult,
										 Start,
										 End,
										 ECollisionChannel::ECC_Visibility,
										 QueryParams);

	return UPhysicalMaterial::DetermineSurfaceType(HitResult.PhysMaterial.Get());
}

void AShooterCharacter::FinishDeath() { 
	GetMesh()->bPauseAnims = true;

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this,
																				0);
	check(PlayerController);
	DisableInput(PlayerController);
}

void AShooterCharacter::UnhighlightInventorySlot() { 
	HighlightIconDelegate.Broadcast(HighlightedSlotIndex,
									false);
	HighlightedSlotIndex = -1;
}

float AShooterCharacter::TakeDamage(float DamageAmount, 
									const FDamageEvent& DamageEvent, 
									AController* EventInstigator, 
									AActor* DamageCauser) {
	if (Health - DamageAmount <= 0.0f) {
		Health = 0.0f;

		Die(EventInstigator);
	} else {
		Health -= DamageAmount;
	}

	if (MeleeImpactSound) {
		UGameplayStatics::PlaySoundAtLocation(this,
											  MeleeImpactSound,
											  GetActorLocation());
	}

	return DamageAmount;
}

void AShooterCharacter::SpawnMeleeImpactParticles(const FTransform& Transform) { 
	if (MeleeImpactParticles == nullptr) {
		return;
	}

	UGameplayStatics::SpawnEmitterAtLocation(GetWorld(),
											 MeleeImpactParticles,
											 Transform);
}

void AShooterCharacter::TryToStun() { 
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr || 
		HitReactMontage == nullptr ||
		IsDead()) {
		return;
	}

	const float Stun{ FMath::FRandRange(0.0f,
										1.0f) };
	if (Stun <= StunChance) {
		CombatState = ECombatState::ECS_Stunned;
		AnimInstance->Montage_Play(HitReactMontage);
		AnimInstance->Montage_JumpToSection(FName("HitReact"));
	}	
}

void AShooterCharacter::Tick(float DeltaTime) {
	Super::Tick(DeltaTime);

	UpdateCameraFOV(DeltaTime);

	UpdateCrosshairSpreadMultiplier(DeltaTime);
	
	TraceForItems();

	InterpCapsuleHalfHeight(DeltaTime);
}

void AShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) {
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	check(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward",
								   this,
								   &AShooterCharacter::MoveForward);

	PlayerInputComponent->BindAxis("MoveRight",
								   this,
								   &AShooterCharacter::MoveRight);

	PlayerInputComponent->BindAxis("Yaw",
								   this,
								   &AShooterCharacter::MouseYaw);

	PlayerInputComponent->BindAxis("Pitch",
								   this,
								   &AShooterCharacter::MousePitch);

	PlayerInputComponent->BindAction("Jump",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::Jump);

	PlayerInputComponent->BindAction("Jump",
									 IE_Released,
									 this,
									 &ACharacter::StopJumping);

	PlayerInputComponent->BindAction("FireButton",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::FireButtonPressed);

	PlayerInputComponent->BindAction("FireButton",
									 IE_Released,
									 this,
									 &AShooterCharacter::FireButtonReleased);

	PlayerInputComponent->BindAction("ReloadButton",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::ReloadButtonPressed);

	PlayerInputComponent->BindAction("AimButton",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::AimButtonPressed);

	PlayerInputComponent->BindAction("AimButton",
									 IE_Released,
									 this,
									 &AShooterCharacter::AimButtonReleased);

	PlayerInputComponent->BindAction("Select",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::SelectButtonPressed);

	PlayerInputComponent->BindAction("Select",
									 IE_Released,
									 this,
									 &AShooterCharacter::SelectButtonReleased);

	PlayerInputComponent->BindAction("Crouch",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::CrouchButtonPressed);

	PlayerInputComponent->BindAction("Crouch",
									 IE_Released,
									 this,
									 &AShooterCharacter::CrouchButtonReleased);

	PlayerInputComponent->BindAction("FKey",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::FKeyPressed);

	PlayerInputComponent->BindAction("1Key",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::OneKeyPressed);

	PlayerInputComponent->BindAction("2Key",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::TwoKeyPressed);

	PlayerInputComponent->BindAction("3Key",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::ThreeKeyPressed);

	PlayerInputComponent->BindAction("4Key",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::FourKeyPressed);

	PlayerInputComponent->BindAction("5Key",
									 IE_Pressed,
									 this,
									 &AShooterCharacter::FiveKeyPressed);
}

float AShooterCharacter::GetCrosshairSpreadMultiplier() const {
	return CrosshairSpreadMultiplier;
}
