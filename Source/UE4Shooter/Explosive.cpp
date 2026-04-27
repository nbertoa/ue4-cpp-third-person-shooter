#include "Explosive.h"

#include "Components/SphereComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "UE4Shooter.h"

AExplosive::AExplosive()
{
    // This actor has no per-frame logic — disable Tick to avoid unnecessary overhead.
    // All gameplay is event-driven through BulletHit_Implementation.
    PrimaryActorTick.bCanEverTick = false;

    ExplosiveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExplosiveMesh"));
    SetRootComponent(ExplosiveMesh);

    OverlapSphere = CreateDefaultSubobject<USphereComponent>(TEXT("OverlapSphere"));
    OverlapSphere->SetupAttachment(GetRootComponent());
}

void AExplosive::BeginPlay()
{
    Super::BeginPlay();
}

void AExplosive::SpawnExplosionParticles(const FVector& Location)
{
    if (ExplosionParticles == nullptr)
    {
        UE_LOG(LogShooter, Warning, TEXT("AExplosive::SpawnExplosionParticles — ExplosionParticles not set on %s"),
               *GetNameSafe(this));
        return;
    }

    UGameplayStatics::SpawnEmitterAtLocation(this,
                                             ExplosionParticles,
                                             Location,
                                             FRotator(0.0f),
                                             true);
}

void AExplosive::PlayExplosionSound()
{
    if (ExplosionSound == nullptr)
    {
        UE_LOG(LogShooter, Warning, TEXT("AExplosive::PlayExplosionSound — ExplosionSound not set on %s"),
               *GetNameSafe(this));
        return;
    }

    UGameplayStatics::PlaySoundAtLocation(this,
                                          ExplosionSound,
                                          GetActorLocation());
}

void AExplosive::BulletHit_Implementation(const FHitResult& HitResult,
                                          AActor* Shooter,
                                          AController* HitInstigator)
{
    UE_LOG(LogShooter, Log, TEXT("AExplosive::BulletHit — %s exploding at %s"),
           *GetNameSafe(this), *HitResult.Location.ToString());

    PlayExplosionSound();
    SpawnExplosionParticles(HitResult.Location);

    // Apply damage to every ACharacter overlapping the blast sphere.
    TArray<AActor*> OverlappingActors;
    GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());

    for (AActor* Actor : OverlappingActors)
    {
        if (Actor == nullptr)
        {
            continue;
        }

        UGameplayStatics::ApplyDamage(Actor,
                                      Damage,
                                      HitInstigator,
                                      Shooter,
                                      UDamageType::StaticClass());
    }

    Destroy();
}
