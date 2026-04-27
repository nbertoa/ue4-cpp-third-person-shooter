#pragma once

#include "BulletHitInterface.h"
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Enemy.generated.h"

/**
 * Base class for all enemy characters in the shooter.
 *
 * Enemies use a two-sphere aggro model:
 * - AgroSphere  — when the player enters, the enemy chases.
 * - CombatSphere — when the player enters, the enemy attacks.
 *
 * Melee hit detection is done through UBoxComponents attached to weapon
 * bones (LeftWeaponBox / RightWeaponBox), activated only during attack
 * animation windows via Blueprint AnimNotify calls.
 *
 * AI is driven by a UBehaviorTree asset assigned per Blueprint subclass.
 * The AEnemyController initialises the Blackboard; this class writes
 * patrol points and runtime state flags into it.
 */
UCLASS()
class UE4SHOOTER_API AEnemy : public ACharacter, public IBulletHitInterface
{
    GENERATED_BODY()

public:
    AEnemy();

    void Tick(float DeltaTime) override;

    void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    /** IBulletHitInterface — plays impact VFX/SFX on bullet hit. */
    void BulletHit_Implementation(const FHitResult& HitResult,
                                  AActor* Shooter,
                                  AController* HitInstigator) override;

    /**
     * Returns the name of the head bone used to detect headshot hits.
     * Read-only: set in the editor, consumed by AShooterCharacter damage logic.
     */
    FORCEINLINE const FString& GetHeadBoneName() const { return HeadBoneName; }

    /** AActor::TakeDamage override — applies damage, triggers hit react and death. */
    float TakeDamage(float DamageAmount,
                     const FDamageEvent& DamageEvent,
                     AController* EventInstigator,
                     AActor* DamageCauser) override;

    /**
     * Spawns a floating damage number widget at the hit world location.
     * Implemented in Blueprint.
     */
    UFUNCTION(BlueprintImplementableEvent)
        void ShowHitNumber(const int32 Damage,
                           const FVector& HitLocation,
                           const bool IsHeadShot);

    /** Returns the BehaviorTree asset to be run by AEnemyController. */
    FORCEINLINE class UBehaviorTree* GetBehaviorTree() const { return BehaviorTree; }

protected:
    void BeginPlay() override;

    //
    // Health bar
    //

    /** Shows the health bar and resets the auto-hide timer. Blueprint-implementable. */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
        void ShowHealthBar();
    void ShowHealthBar_Implementation();

    /** Hides the health bar. Implemented in Blueprint. */
    UFUNCTION(BlueprintImplementableEvent)
        void HideHealthBar();

    //
    // Death
    //

    void Die();

    //
    // Hit react
    //

    /** Plays the hit react montage at the given section name and rate. */
    void PlayHitMontage(const FName& SectionName, const float PlayRate = 1.0f);

    void StartHitReactTimer();
    void ResetHitReact();

    //
    // Hit number widgets
    //

    /** Stores the widget/location pair so it can be repositioned each frame. */
    UFUNCTION(BlueprintCallable)
        void StoreHitNumberWidgetAndLocation(UUserWidget* HitNumberWidget,
                                             const FVector& HitLocation);

    UFUNCTION()
        void DestroyHitNumberWidget(UUserWidget* HitNumberWidget);

    //
    // Overlap callbacks
    //

    UFUNCTION()
        void OnAgroSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                      AActor* OtherActor,
                                      UPrimitiveComponent* OtherComp,
                                      int32 OtherBodyIndex,
                                      bool bFromSweep,
                                      const FHitResult& SweepResult);

    UFUNCTION()
        void OnAgroSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
                                    AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp,
                                    int32 OtherBodyIndex);

    UFUNCTION()
        void OnCombatSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                        AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp,
                                        int32 OtherBodyIndex,
                                        bool bFromSweep,
                                        const FHitResult& SweepResult);

    UFUNCTION()
        void OnCombatSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
                                      AActor* OtherActor,
                                      UPrimitiveComponent* OtherComp,
                                      int32 OtherBodyIndex);

    UFUNCTION()
        void OnLeftWeaponBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                         AActor* OtherActor,
                                         UPrimitiveComponent* OtherComp,
                                         int32 OtherBodyIndex,
                                         bool bFromSweep,
                                         const FHitResult& SweepResult);

    UFUNCTION()
        void OnRightWeaponBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                          AActor* OtherActor,
                                          UPrimitiveComponent* OtherComp,
                                          int32 OtherBodyIndex,
                                          bool bFromSweep,
                                          const FHitResult& SweepResult);

    /** Applies BaseDamage to DamagedActor and triggers a melee impact on the player. */
    void DoDamage(AActor* DamagedActor, const FTransform& Transform);

    //
    // Stun / attack state — called from Blueprint AnimNotifies
    //

    UFUNCTION(BlueprintCallable)
        void SetStunned(const bool Stunned);

    UFUNCTION(BlueprintCallable)
        void PlayAttackMontage(const FName& SectionName, const float PlayRate = 1.0f);

    /** Picks a random attack section name from the four available variants. */
    UFUNCTION(BlueprintPure)
        FName GetAttackSectionName() const;

    UFUNCTION(BlueprintCallable)
        void ActivateLeftWeapon();

    UFUNCTION(BlueprintCallable)
        void DeactivateLeftWeapon();

    UFUNCTION(BlueprintCallable)
        void ActivateRightWeapon();

    UFUNCTION(BlueprintCallable)
        void DeactivateRightWeapon();

    /** Called from the death montage notify — freezes the mesh and schedules actor destruction. */
    UFUNCTION(BlueprintCallable)
        void FinishDeath();

private:
    //
    // VFX / SFX
    //

    void SpawnImpactParticles(const FVector& Location);

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class UParticleSystem* ImpactParticles{ nullptr };

    void PlayImpactSound();

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class USoundCue* ImpactSound{ nullptr };

    //
    // Health
    //

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float Health{ 100.0f };

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float MaxHealth{ 100.0f };

    /**
     * Name of the skeletal mesh bone used to identify headshots.
     * Read-only in Blueprint — should only be changed in the editor Details panel.
     * Changing this at runtime from Blueprint would break the damage system silently.
     */
    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        FString HeadBoneName{ "head" };

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float HealthBarDisplayTime{ 4.0f };

    FTimerHandle HealthBarTimer;

    //
    // Hit react
    //

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        UAnimMontage* HitMontage{ nullptr };

    FTimerHandle HitReactTimer;

    bool bCanHitReact{ true };

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float HitReactMinTime{ 0.5f };

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float HitReactMaxTime{ 0.75f };

    //
    // Hit number widgets
    //

    void SetTimerToDestroyHitNumberWidget(UUserWidget* HitNumberWidget);

    /** Repositions all active hit-number widgets to track their world locations. */
    void UpdateHitNumberWidgetLocation();

    /** Maps each active hit-number widget to the world-space location it should follow. */
    UPROPERTY(VisibleAnywhere,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        TMap<UUserWidget*, FVector> HitLocationByHitNumberWidget;

    UPROPERTY(EditAnywhere,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float HitNumberWidgetDestroyTime{ 1.5f };

    //
    // AI / Behavior Tree
    //

    void InitBlackboard();

    UPROPERTY(EditAnywhere,
              Category = "Behavior Tree",
              meta = (AllowPrivateAccess = "true"))
        class UBehaviorTree* BehaviorTree{ nullptr };

    /** First patrol waypoint expressed in actor-local space (editable as an in-viewport widget). */
    UPROPERTY(EditAnywhere,
              Category = "Behavior Tree",
              meta = (AllowPrivateAccess = "true", MakeEditWidget = "true"))
        FVector LocalPatrolPoint1;

    /** Second patrol waypoint expressed in actor-local space. */
    UPROPERTY(EditAnywhere,
              Category = "Behavior Tree",
              meta = (AllowPrivateAccess = "true", MakeEditWidget = "true"))
        FVector LocalPatrolPoint2;

    class AEnemyController* EnemyController{ nullptr };

    //
    // Aggro sphere
    //

    void CreateAgroSphere();

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class USphereComponent* AgroSphere{ nullptr };

    //
    // Stun
    //

    void TryToStun();

    UPROPERTY(VisibleAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        bool bStunned{ false };

    /** Probability (0–1) that a bullet hit will stun this enemy. */
    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float StunChance{ 0.5f };

    //
    // Combat sphere & attack
    //

    UPROPERTY(VisibleAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        bool bInAttackRange{ false };

    void CreateCombatSphere();

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class USphereComponent* CombatSphere{ nullptr };

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        UAnimMontage* AttackMontage{ nullptr };

    // Attack montage section names
    FName AttackLeftFastName{ TEXT("AttackLFast") };
    FName AttackRightFastName{ TEXT("AttackRFast") };
    FName AttackLeftName{ TEXT("AttackL") };
    FName AttackRightName{ TEXT("AttackR") };

    //
    // Weapon collision boxes (melee hit detection)
    //

    void CreateWeaponBoxes();

    UPROPERTY(VisibleAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class UBoxComponent* LeftWeaponBox{ nullptr };

    UPROPERTY(VisibleAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class UBoxComponent* RightWeaponBox{ nullptr };

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float BaseDamage{ 20.0f };

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        FName LeftWeaponSocketName{ TEXT("FX_Trail_L_01") };

    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        FName RightWeaponSocketName{ TEXT("FX_Trail_R_01") };

    void ResetCanAttack();

    UPROPERTY(VisibleAnywhere,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        bool bCanAttack{ true };

    FTimerHandle AttackWaitTimer;

    UPROPERTY(EditAnywhere,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float AttackWaitTime{ 1.0f };

    //
    // Death
    //

    void PlayDeathMontage();

    UPROPERTY(EditAnywhere,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        UAnimMontage* DeathMontage{ nullptr };

    bool bDying{ false };

    void DestroyEnemy();

    FTimerHandle DestroyTimer;

    UPROPERTY(EditAnywhere,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float DestroyTime{ 1.0f };
};
