#pragma once

#include "CoreMinimal.h"
#include "AmmoType.h"
#include "GameFramework/Character.h"
#include "ShooterCharacter.generated.h"

/** Tracks what the character is currently doing, used to gate actions (fire, reload, equip). */
UENUM(BlueprintType)
enum class ECombatState : uint8
{
    ECS_Unoccupied           UMETA(DisplayName = "Unoccupied"),
    ECS_FireTimerInProgress  UMETA(DisplayName = "Fire Timer In Progress"),
    ECS_Reloading            UMETA(DisplayName = "Reloading"),
    ECS_Equipping            UMETA(DisplayName = "Equipping"),
    ECS_Stunned              UMETA(DisplayName = "Stunned"),
};

/**
 * Pairs a USceneComponent (camera-space anchor) with an item count.
 * Used by the item-pickup interpolation system to spread animated pickups
 * across multiple screen positions without colliding.
 */
USTRUCT(BlueprintType)
struct FInterpLocation
{
    GENERATED_BODY()

    /** Scene component that defines the world-space interp target for this slot. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
        class USceneComponent* SceneComponent{ nullptr };

    /** Number of items currently interpolating toward this component. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
        int32 ItemCount{ 0 };
};

/** Broadcast when the equipped weapon slot changes so the UI can animate the icons. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEquipItemDelegate, int32, CurrentSlotIndex, int32, NewSlotIndex);

/** Broadcast when a weapon is aimed at so the inventory UI can highlight the target slot. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHighlightIconDelegate, int32, SlotIndex, bool, bStartAnimation);

/**
 * The player-controlled third-person shooter character.
 *
 * Handles:
 * - Movement, camera, crouch, and jump
 * - Weapon firing (single + automatic), aim zoom, crosshair spread
 * - Weapon pickup interpolation (animated equip curve)
 * - Inventory management (up to 6 slots, hotkey-driven swap)
 * - Ammo tracking per EAmmoType and automatic reload on empty clip pickup
 * - Damage reception, stun reaction, and death
 * - Surface-type detection for footstep sound variation
 */
UCLASS()
class UE4SHOOTER_API AShooterCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AShooterCharacter();

    void Tick(float DeltaTime) override;

    void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    /** Returns the current combat state (unoccupied, firing, reloading, equipping, stunned). */
    FORCEINLINE ECombatState GetCombatState() const { return CombatState; }

    //
    // Camera
    //

    FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
    FORCEINLINE class UCameraComponent*   GetFollowCamera() const { return FollowCamera; }

    //
    // Weapon
    //

    FORCEINLINE bool           GetAiming()         const { return bAiming; }
    FORCEINLINE class AWeapon* GetEquippedWeapon() const { return EquippedWeapon; }

    //
    // Crosshair
    //

    /**
     * Returns the current crosshair spread multiplier (0 = closed, higher = wider spread).
     * Read by the HUD widget to scale crosshair textures.
     */
    UFUNCTION(BlueprintCallable)
        float GetCrosshairSpreadMultiplier() const;

    //
    // Items
    //

    FORCEINLINE int8 GetOverlappedItemCount() const { return OverlappedItemCount; }

    /** Called by AItem::AreaSphere when an item enters the detection radius. */
    void IncrementOverlappedItemCount(const uint8 Amount);

    /** Called by AItem::AreaSphere when an item leaves the detection radius. */
    void DecrementOverlappedItemCount(const uint8 Amount);

    /**
     * Routes a picked-up item to the correct handler:
     * - AWeapon  → inventory or swap
     * - AAmmo    → ammo count update
     */
    void PickItem(class AItem* Item);

    /** Returns the world-space location of the interp slot at Index. */
    FVector GetInterpLocation(const int32 Index) const;

    /**
     * Returns the index of the interp location slot with the fewest active items
     * and increments its counter.  Index 0 is reserved for weapons.
     */
    int32 GetItemInterpLocationIndex();

    /** Decrements the item count for the given interp location slot. */
    void SubtractInterpLocationItemCount(const int32 InterpLocationIndex);

    /** Returns the world location of the weapon-specific interp slot (index 0). */
    FVector GetWeaponInterpLocation() const;

    /**
     * Tries to start the pickup sound cooldown timer.
     * Returns true if the sound can play; false if the cooldown is still active.
     */
    bool TryToStartPickupSoundTimer();

    /**
     * Tries to start the equip sound cooldown timer.
     * Returns true if the sound can play; false if the cooldown is still active.
     */
    bool TryToStartEquipSoundTimer();

    //
    // Crouching
    //

    FORCEINLINE bool GetCrouching() const { return bCrouching; }

    //
    // Inventory
    //

    /** Clears the currently highlighted inventory slot and broadcasts the delegate. */
    void UnhighlightInventorySlot();

    //
    // Damage
    //

    float TakeDamage(float DamageAmount,
                     const FDamageEvent& DamageEvent,
                     AController* EventInstigator,
                     AActor* DamageCauser) override;

    /** Spawns the melee impact particles at the given socket transform. */
    void SpawnMeleeImpactParticles(const FTransform& Transform);

    /**
     * Rolls against StunChance and, if successful, transitions the character
     * into ECS_Stunned and plays the hit-react montage.
     */
    void TryToStun();

    /** Returns true when Health has reached zero. */
    UFUNCTION(BlueprintCallable)
        FORCEINLINE bool IsDead() const { return Health <= 0.0f; }

protected:
    void BeginPlay() override;

    //
    // Movement
    //

    void MoveForward(const float Value);
    void MoveRight(const float Value);
    void MouseYaw(const float Value);
    void MousePitch(const float Value);
    void Jump() override;

    /** Smoothly interpolates the capsule half-height between standing and crouching values. */
    void InterpCapsuleHalfHeight(const float DeltaTime);

    //
    // Weapon
    //

    void FireWeapon();
    void AimButtonPressed();
    void AimButtonReleased();
    void BeginAiming();
    void EndAiming();
    void UpdateCameraFOV(const float DeltaTime);
    void SpawnDefaultWeapon();
    void EquipWeapon(class AWeapon* NewWeapon, const bool bSwapping = false);
    void DropWeapon();
    void SelectButtonPressed();
    void SelectButtonReleased();
    void SwapWeapon(class AWeapon* WeaponToSwap);
    void PickupAmmo(class AAmmo* AmmoToPickup);
    void ReloadButtonPressed();
    void ReloadWeapon();

    //
    // Crosshair
    //

    void UpdateCrosshairSpreadMultiplier(const float DeltaTime);

    //
    // Items
    //

    void TraceForItems();

    //
    // Reload animation callbacks (called from AnimNotify via Blueprint)
    //

    UFUNCTION(BlueprintCallable)
        void GrabClip();

    UFUNCTION(BlueprintCallable)
        void ReleaseClip();

    //
    // Crouching
    //

    void CrouchButtonPressed();
    void CrouchButtonReleased();

    /** Called from the stun hit-react montage end notify — restores ECS_Unoccupied. */
    UFUNCTION(BlueprintCallable)
        void EndStun();

private:
    //
    // Weapon fire helpers
    //

    void PlayFireSound();

    void SpawnBeamParticles(const FTransform& ParticlesTransform,
                            const FVector& BeamEndLocation);

    void SpawnMuzzleFlashParticles(const FTransform& ParticlesTransform);
    void SpawnFireImpactPointParticles(const FVector& ParticlesLocation);
    void PlayHipFireAnimationMontage();
    void PlayReloadAnimationMontage();
    void PlayDeathMontage();

    /** Transitions to dead state and notifies the enemy's Blackboard. */
    void Die(AController* EventInstigator);

    /**
     * Performs two line traces: one from the crosshair, one from the barrel.
     * Returns the FHitResult for whichever object the barrel trace hits first.
     */
    FHitResult GetFireImpactHitResult(const FVector& CrosshairWorldLocation,
                                      const FVector& CrosshairWorldDirection,
                                      const FTransform& BarrelSocketTransform) const;

    /** Called from reload montage end notify — replenishes ammo and restores combat state. */
    UFUNCTION(BlueprintCallable)
        void FinishReloading();

    /** Called from equip montage end notify — restores combat state. */
    UFUNCTION(BlueprintCallable)
        void FinishEquipping();

    /**
     * If the hit result actor implements IBulletHitInterface or is an AEnemy,
     * applies damage and spawns hit particles.  Returns true if a valid target was hit.
     */
    bool TryToSpawnBulletHitParticles(const FHitResult& FireImpactHitResult);

    // Automatic fire
    void FireButtonPressed();
    void FireButtonReleased();
    void StartAutomaticFireTimer();
    void ResetAutomaticFire();

    //
    // Crosshair helpers
    //

    bool GetCrosshairWorldLocationAndDirection(FVector& WorldLocation,
                                               FVector& WorldDirection) const;

    void UpdateCrosshairMovingFactor(const float DeltaTime);
    void UpdateCrosshairInAirFactor(const float DeltaTime);
    void UpdateCrosshairAimingFactor(const float DeltaTime);
    void UpdateCrosshairShootingFactor(const float DeltaTime);

    /**
     * Traces under the screen crosshair.
     * If a blocking hit is found, HitResult is filled and HitLocation = HitResult.Location.
     * Otherwise, HitLocation is the end of the trace line.
     */
    void TraceUnderCrosshair(FHitResult& HitResult, FVector& HitLocation) const;

    UFUNCTION()
        void FinishCrosshairBulletFire();

    void StartCrosshairBulletFire();

    //
    // Item interaction
    //

    void UpdateItemsInSight();
    void InitInterpLocations();
    void AddInterpLocationItemCount(const int32 InterpLocationIndex);
    void ResetPickupSoundTimer();
    void ResetEquipSoundTimer();
    void StartPickupSoundTimer();
    void StartEquipSoundTimer();

    //
    // Ammo
    //

    void InitAmmo();
    bool WeaponHasAmmo() const;
    bool CarryingEquippedWeaponAmmo() const;

    //
    // Inventory
    //

    void InventoryKeyPressed(const int32 DestSlotIndex);
    void FKeyPressed();
    void OneKeyPressed();
    void TwoKeyPressed();
    void ThreeKeyPressed();
    void FourKeyPressed();
    void FiveKeyPressed();

    void ExchangeInventoryItems(const int32 CurrentItemIndex, const int32 NewItemIndex);

    /** Returns the index of the first empty slot, or Inventory.Num() if slots remain, or -1 if full. */
    int32 GetEmptyInventorySlotIndex() const;

    /** Highlights the first available inventory slot via the HighlightIconDelegate. */
    void HighlightInventorySlot();

    /** Performs a short downward line trace and returns the physical surface type underfoot. */
    UFUNCTION(BlueprintCallable)
        EPhysicalSurface GetSurfaceType();

    /** Called from the death montage end notify — freezes the mesh and disables input. */
    UFUNCTION(BlueprintCallable)
        void FinishDeath();

    //
    // Camera
    //

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
        class USpringArmComponent* CameraBoom{ nullptr };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
        class UCameraComponent* FollowCamera{ nullptr };

    //
    // Combat
    //

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UAnimMontage* HipFireMontage{ nullptr };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UAnimMontage* ReloadMontage{ nullptr };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UAnimMontage* EquipMontage{ nullptr };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UParticleSystem* FireImpactPointParticles{ nullptr };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UParticleSystem* BeamParticles{ nullptr };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        bool bAiming{ false };

    bool bAimingButtonPressed{ false };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        float CameraDefaultFOV{ 0.0f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        float CameraAimFOV{ 25.0f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        float AimInterpSpeed{ 30.0f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"),
              meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
        float MouseHipYawRate{ 1.0f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"),
              meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
        float MouseHipPitchRate{ 1.0f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"),
              meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
        float MouseAimYawRate{ 0.6f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"),
              meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
        float MouseAimPitchRate{ 0.6f };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class AWeapon* EquippedWeapon{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        TSubclassOf<AWeapon> DefaultWeaponClass;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        ECombatState CombatState{ ECombatState::ECS_Unoccupied };

    float ShootTimeDuration{ 0.05f };
    bool  bFiringBullet{ false };

    // Automatic fire
    bool           bFireButtonPressed{ false };
    bool           bCanFire{ true };
    FTimerHandle   AutomaticFireTimer{};

    //
    // Crosshair
    //

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Crosshair, meta = (AllowPrivateAccess = "true"))
        float CrosshairSpreadMultiplier{ 0.0f };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Crosshair, meta = (AllowPrivateAccess = "true"))
        float CrosshairMovingFactor{ 0.0f };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Crosshair, meta = (AllowPrivateAccess = "true"))
        float CrosshairInAirFactor{ 0.0f };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Crosshair, meta = (AllowPrivateAccess = "true"))
        float CrosshairAimingFactor{ 0.0f };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Crosshair, meta = (AllowPrivateAccess = "true"))
        float CrosshairShootingFactor{ 0.0f };

    FTimerHandle CrosshairShootTimer{};

    //
    // Items
    //

    bool   bShouldTraceForItems{ false };
    uint8  OverlappedItemCount{ 0 };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class AItem* TraceHitItemLastFrame{ nullptr };

    // Interp scene components (camera-space anchors for the pickup animation)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* WeaponInterpComp{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* InterpComp1{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* InterpComp2{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* InterpComp3{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* InterpComp4{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* InterpComp5{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        class USceneComponent* InterpComp6{ nullptr };

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        TArray<FInterpLocation> InterpLocations;

    FTimerHandle PickupSoundTimer;
    FTimerHandle EquipSoundTimer;
    bool         bCanPlayPickupSound{ true };
    bool         bCanPlayEquipSound{ true };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        float PickupSoundResetTime{ 0.2f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        float EquipSoundResetTime{ 0.2f };

    //
    // Ammo
    //

    /** Maps each ammo type to the number of rounds the player is currently carrying. */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        TMap<EAmmoType, int32> AmmoCountByType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Items, meta = (AllowPrivateAccess = "true"))
        int32 Starting9mmAmmoCount{ 90 };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Items, meta = (AllowPrivateAccess = "true"))
        int32 StartingARAmmoCount{ 120 };

    //
    // Reload
    //

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        FTransform ClipTransform;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Items, meta = (AllowPrivateAccess = "true"))
        USceneComponent* HandSceneComponent{ nullptr };

    //
    // Movement
    //

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        bool bCrouching{ false };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        float BaseMovementSpeed{ 650.0f };

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        float CrouchMovementSpeed{ 300.0f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        float StandingCapsuleHalfHeight{ 88.0f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        float CrouchingCapsuleHalfHeight{ 44.0f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        float BaseGroundFriction{ 2.0f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
        float CrouchingGroundFriction{ 100.0f };

    //
    // Inventory
    //

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Inventory, meta = (AllowPrivateAccess = "true"))
        TArray<class AItem*> Inventory;

    const int32 InventoryCapacity{ 6 };

    UPROPERTY(BlueprintAssignable, Category = Delegates, meta = (AllowPrivateAccess = "true"))
        FEquipItemDelegate EquipItemDelegate;

    UPROPERTY(BlueprintAssignable, Category = Delegates, meta = (AllowPrivateAccess = "true"))
        FHighlightIconDelegate HighlightIconDelegate;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Inventory, meta = (AllowPrivateAccess = "true"))
        int32 HighlightedSlotIndex{ -1 };

    //
    // Health / damage reception
    //

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        float Health{ 100.0f };

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Combat, meta = (AllowPrivateAccess = "true"))
        float MaxHealth{ 100.0f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class USoundCue* MeleeImpactSound{ nullptr };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UParticleSystem* MeleeImpactParticles{ nullptr };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UAnimMontage* HitReactMontage{ nullptr };

    /** Probability (0–1) that an incoming melee hit will trigger the stun reaction. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        float StunChance{ 0.25f };

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Combat, meta = (AllowPrivateAccess = "true"))
        class UAnimMontage* DeathMontage{ nullptr };

    /** Called from the death montage end notify — freezes the mesh and disables input. */
    UFUNCTION(BlueprintCallable)
        void FinishDeath();
};
