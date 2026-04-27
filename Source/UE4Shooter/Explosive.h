#pragma once

#include "BulletHitInterface.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Explosive.generated.h"

/**
 * A destructible world object that explodes when hit by a bullet.
 *
 * Implements IBulletHitInterface so the player's line-trace system can
 * trigger it without casting to a concrete type.  On BulletHit, it
 * spawns explosion VFX/SFX and applies radial damage to all ACharacter
 * actors inside its OverlapSphere, then destroys itself.
 */
UCLASS()
class UE4SHOOTER_API AExplosive : public AActor, public IBulletHitInterface
{
    GENERATED_BODY()

public:
    AExplosive();

    /**
     * IBulletHitInterface implementation.
     * Triggers the explosion: plays sound, spawns particles,
     * applies damage to overlapping characters, and destroys this actor.
     */
    void BulletHit_Implementation(const FHitResult& HitResult,
                                   AActor* Shooter,
                                   AController* HitInstigator) override;

protected:
    void BeginPlay() override;

    //
    // VFX / SFX helpers
    //

    /** Spawns the explosion particle system at the given world location. */
    void SpawnExplosionParticles(const FVector& Location);

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class UParticleSystem* ExplosionParticles{ nullptr };

    /** Plays the explosion sound cue at this actor's location. */
    void PlayExplosionSound();

    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class USoundCue* ExplosionSound{ nullptr };

    /** Visual representation of the explosive in the world. */
    UPROPERTY(VisibleAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class UStaticMeshComponent* ExplosiveMesh{ nullptr };

    /**
     * Sphere used to detect which characters are caught in the blast.
     * Radius should be tuned per-Blueprint to match the visual explosion size.
     */
    UPROPERTY(EditAnywhere,
              BlueprintReadWrite,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        class USphereComponent* OverlapSphere{ nullptr };

    /** Flat damage value applied to every character inside OverlapSphere on explosion. */
    UPROPERTY(EditAnywhere,
              BlueprintReadOnly,
              Category = Combat,
              meta = (AllowPrivateAccess = "true"))
        float Damage{ 100.0f };
};
