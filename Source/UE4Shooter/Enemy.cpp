#include "Enemy.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "EnemyController.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "ShooterCharacter.h"
#include "Sound/SoundCue.h"
#include "UE4Shooter.h"

AEnemy::AEnemy()
{
    PrimaryActorTick.bCanEverTick = true;

    CreateAgroSphere();
    CreateCombatSphere();
    CreateWeaponBoxes();
}

void AEnemy::BeginPlay()
{
    Super::BeginPlay();

    AgroSphere->OnComponentBeginOverlap.AddDynamic(this, &AEnemy::OnAgroSphereBeginOverlap);
    AgroSphere->OnComponentEndOverlap.AddDynamic(this, &AEnemy::OnAgroSphereEndOverlap);

    CombatSphere->OnComponentBeginOverlap.AddDynamic(this, &AEnemy::OnCombatSphereBeginOverlap);
    CombatSphere->OnComponentEndOverlap.AddDynamic(this, &AEnemy::OnCombatSphereEndOverlap);

    LeftWeaponBox->OnComponentBeginOverlap.AddDynamic(this, &AEnemy::OnLeftWeaponBoxBeginOverlap);
    RightWeaponBox->OnComponentBeginOverlap.AddDynamic(this, &AEnemy::OnRightWeaponBoxBeginOverlap);

    GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility,
                                             ECollisionResponse::ECR_Block);
    GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera,
                                             ECollisionResponse::ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera,
                                                         ECollisionResponse::ECR_Ignore);

    EnemyController = Cast<AEnemyController>(GetController());
    if (EnemyController == nullptr)
    {
        UE_LOG(LogShooter, Error,
               TEXT("AEnemy::BeginPlay — %s has no AEnemyController. Assign it in the Blueprint AIController class."),
               *GetNameSafe(this));
        return;
    }

    InitBlackboard();
}

void AEnemy::ShowHealthBar_Implementation()
{
    GetWorldTimerManager().ClearTimer(HealthBarTimer);
    GetWorldTimerManager().SetTimer(HealthBarTimer,
                                    this,
                                    &AEnemy::HideHealthBar,
                                    HealthBarDisplayTime);
}

void AEnemy::Die()
{
    if (bDying)
    {
        return;
    }

    bDying = true;

    HideHealthBar();
    PlayDeathMontage();
}

void AEnemy::PlayHitMontage(const FName& SectionName, const float PlayRate)
{
    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
    if (bCanHitReact == false || AnimInstance == nullptr || HitMontage == nullptr)
    {
        return;
    }

    AnimInstance->Montage_Play(HitMontage, PlayRate);
    AnimInstance->Montage_JumpToSection(SectionName, HitMontage);

    StartHitReactTimer();
}

void AEnemy::StartHitReactTimer()
{
    bCanHitReact = false;

    const float HitReactTime{ FMath::FRandRange(HitReactMinTime, HitReactMaxTime) };
    GetWorldTimerManager().SetTimer(HitReactTimer,
                                    this,
                                    &AEnemy::ResetHitReact,
                                    HitReactTime);
}

void AEnemy::ResetHitReact()
{
    bCanHitReact = true;
}

void AEnemy::StoreHitNumberWidgetAndLocation(UUserWidget* HitNumberWidget,
                                             const FVector& HitLocation)
{
    HitLocationByHitNumberWidget.Add(HitNumberWidget, HitLocation);
    SetTimerToDestroyHitNumberWidget(HitNumberWidget);
}

void AEnemy::DestroyHitNumberWidget(UUserWidget* HitNumberWidget)
{
    HitLocationByHitNumberWidget.Remove(HitNumberWidget);
    HitNumberWidget->RemoveFromParent();
}

void AEnemy::OnAgroSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                      AActor* OtherActor,
                                      UPrimitiveComponent* OtherComp,
                                      int32 OtherBodyIndex,
                                      bool bFromSweep,
                                      const FHitResult& SweepResult)
{
    AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(OtherActor);
    if (ShooterCharacter == nullptr || EnemyController == nullptr)
    {
        return;
    }

    UBlackboardComponent* BlackboardComponent = EnemyController->GetBlackboardComponent();
    check(BlackboardComponent);

    BlackboardComponent->SetValueAsObject(TEXT("Target"), ShooterCharacter);
}

void AEnemy::OnAgroSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
                                    AActor* OtherActor,
                                    UPrimitiveComponent* OtherComp,
                                    int32 OtherBodyIndex)
{
    AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(OtherActor);
    if (ShooterCharacter == nullptr || EnemyController == nullptr)
    {
        return;
    }

    UBlackboardComponent* BlackboardComponent = EnemyController->GetBlackboardComponent();
    check(BlackboardComponent);

    BlackboardComponent->SetValueAsObject(TEXT("Target"), nullptr);
}

void AEnemy::OnCombatSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                        AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp,
                                        int32 OtherBodyIndex,
                                        bool bFromSweep,
                                        const FHitResult& SweepResult)
{
    AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(OtherActor);
    if (ShooterCharacter == nullptr || EnemyController == nullptr)
    {
        return;
    }

    bInAttackRange = true;

    UBlackboardComponent* BlackboardComponent = EnemyController->GetBlackboardComponent();
    check(BlackboardComponent);

    BlackboardComponent->SetValueAsBool(TEXT("InAttackRange"), bInAttackRange);
}

void AEnemy::OnCombatSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
                                      AActor* OtherActor,
                                      UPrimitiveComponent* OtherComp,
                                      int32 OtherBodyIndex)
{
    AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(OtherActor);
    if (ShooterCharacter == nullptr || EnemyController == nullptr)
    {
        return;
    }

    bInAttackRange = false;

    UBlackboardComponent* BlackboardComponent = EnemyController->GetBlackboardComponent();
    check(BlackboardComponent);

    BlackboardComponent->SetValueAsBool(TEXT("InAttackRange"), bInAttackRange);
}

void AEnemy::OnLeftWeaponBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                         AActor* OtherActor,
                                         UPrimitiveComponent* OtherComp,
                                         int32 OtherBodyIndex,
                                         bool bFromSweep,
                                         const FHitResult& SweepResult)
{
    const USkeletalMeshSocket* TipSocket{ GetMesh()->GetSocketByName(LeftWeaponSocketName) };
    check(TipSocket);

    DoDamage(OtherActor, TipSocket->GetSocketTransform(GetMesh()));
}

void AEnemy::OnRightWeaponBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                          AActor* OtherActor,
                                          UPrimitiveComponent* OtherComp,
                                          int32 OtherBodyIndex,
                                          bool bFromSweep,
                                          const FHitResult& SweepResult)
{
    const USkeletalMeshSocket* TipSocket{ GetMesh()->GetSocketByName(RightWeaponSocketName) };
    check(TipSocket);

    DoDamage(OtherActor, TipSocket->GetSocketTransform(GetMesh()));
}

void AEnemy::DoDamage(AActor* DamagedActor, const FTransform& Transform)
{
    AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(DamagedActor);
    if (ShooterCharacter == nullptr)
    {
        return;
    }

    UGameplayStatics::ApplyDamage(ShooterCharacter,
                                  BaseDamage,
                                  EnemyController,
                                  this,
                                  UDamageType::StaticClass());

    ShooterCharacter->SpawnMeleeImpactParticles(Transform);
    ShooterCharacter->TryToStun();
}

void AEnemy::SetStunned(const bool Stunned)
{
    bStunned = Stunned;

    if (EnemyController == nullptr)
    {
        return;
    }

    EnemyController->GetBlackboardComponent()->SetValueAsBool(TEXT("Stunned"), bStunned);
}

void AEnemy::PlayAttackMontage(const FName& SectionName, const float PlayRate)
{
    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
    if (AnimInstance == nullptr || AttackMontage == nullptr)
    {
        return;
    }

    AnimInstance->Montage_Play(AttackMontage, PlayRate);
    AnimInstance->Montage_JumpToSection(SectionName, AttackMontage);

    bCanAttack = false;
    GetWorldTimerManager().SetTimer(AttackWaitTimer,
                                    this,
                                    &AEnemy::ResetCanAttack,
                                    AttackWaitTime);

    check(EnemyController);
    check(EnemyController->GetBlackboardComponent());
    EnemyController->GetBlackboardComponent()->SetValueAsBool(FName("CanAttack"), false);
}

FName AEnemy::GetAttackSectionName() const
{
    FName SectionName;
    const int32 Section{ FMath::RandRange(1, 4) };

    switch (Section)
    {
    case 1: SectionName = AttackLeftFastName;  break;
    case 2: SectionName = AttackRightFastName; break;
    case 3: SectionName = AttackLeftName;      break;
    case 4: SectionName = AttackRightName;     break;
    }

    return SectionName;
}

void AEnemy::ActivateLeftWeapon()
{
    LeftWeaponBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AEnemy::DeactivateLeftWeapon()
{
    LeftWeaponBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEnemy::ActivateRightWeapon()
{
    RightWeaponBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AEnemy::DeactivateRightWeapon()
{
    RightWeaponBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEnemy::FinishDeath()
{
    GetMesh()->bPauseAnims = true;

    GetWorldTimerManager().SetTimer(DestroyTimer,
                                    this,
                                    &AEnemy::DestroyEnemy,
                                    DestroyTime);
}

void AEnemy::SpawnImpactParticles(const FVector& Location)
{
    if (ImpactParticles == nullptr)
    {
        return;
    }

    UGameplayStatics::SpawnEmitterAtLocation(this,
                                             ImpactParticles,
                                             Location,
                                             FRotator(0.0f),
                                             true);
}

void AEnemy::PlayImpactSound()
{
    if (ImpactSound == nullptr)
    {
        return;
    }

    UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, GetActorLocation());
}

void AEnemy::SetTimerToDestroyHitNumberWidget(UUserWidget* HitNumberWidget)
{
    FTimerDelegate TimerDelegate;
    TimerDelegate.BindUFunction(this, FName("DestroyHitNumberWidget"), HitNumberWidget);

    FTimerHandle DestroyHitNumberTimer;
    GetWorldTimerManager().SetTimer(DestroyHitNumberTimer,
                                    TimerDelegate,
                                    HitNumberWidgetDestroyTime,
                                    false);
}

void AEnemy::UpdateHitNumberWidgetLocation()
{
    for (auto& HitNumberWidgetAndHitLocation : HitLocationByHitNumberWidget)
    {
        UUserWidget* HitNumberWidget{ HitNumberWidgetAndHitLocation.Key };
        const FVector& HitLocation{ HitNumberWidgetAndHitLocation.Value };

        FVector2D ScreenPosition;
        const bool Succeeded = UGameplayStatics::ProjectWorldToScreen(
            GetWorld()->GetFirstPlayerController(),
            HitLocation,
            ScreenPosition);

        if (Succeeded == false)
        {
            continue;
        }

        HitNumberWidget->SetPositionInViewport(ScreenPosition);
    }
}

void AEnemy::InitBlackboard()
{
    check(EnemyController);

    UBlackboardComponent* BlackboardComponent = EnemyController->GetBlackboardComponent();
    check(BlackboardComponent);

    // Convert local-space patrol points to world space so the BT Tasks can use them directly.
    FVector WorldPatrolPoint = UKismetMathLibrary::TransformLocation(GetActorTransform(),
                                                                     LocalPatrolPoint1);
    BlackboardComponent->SetValueAsVector(TEXT("PatrolPoint1"), WorldPatrolPoint);

    WorldPatrolPoint = UKismetMathLibrary::TransformLocation(GetActorTransform(),
                                                             LocalPatrolPoint2);
    BlackboardComponent->SetValueAsVector(TEXT("PatrolPoint2"), WorldPatrolPoint);

    BlackboardComponent->SetValueAsBool(FName("CanAttack"), true);
    BlackboardComponent->SetValueAsBool(TEXT("Dead"), false);
    BlackboardComponent->SetValueAsBool(TEXT("CharacterDead"), false);

    EnemyController->RunBehaviorTree(BehaviorTree);
}

void AEnemy::CreateAgroSphere()
{
    AgroSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AgroSphere"));
    AgroSphere->SetupAttachment(GetRootComponent());
}

void AEnemy::TryToStun()
{
    const float Stunned = FMath::FRandRange(0.0f, 1.0f);
    if (Stunned <= StunChance)
    {
        PlayHitMontage(FName("HitReactFront"));
        SetStunned(true);
    }
}

void AEnemy::CreateCombatSphere()
{
    CombatSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CombatSphere"));
    CombatSphere->SetupAttachment(GetRootComponent());
}

void AEnemy::CreateWeaponBoxes()
{
    LeftWeaponBox = CreateDefaultSubobject<UBoxComponent>(TEXT("LeftWeaponBox"));
    LeftWeaponBox->SetupAttachment(GetMesh(), FName("LeftWeaponBone"));
    LeftWeaponBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LeftWeaponBox->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
    LeftWeaponBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
    LeftWeaponBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn,
                                                 ECollisionResponse::ECR_Overlap);

    RightWeaponBox = CreateDefaultSubobject<UBoxComponent>(TEXT("RightWeaponBox"));
    RightWeaponBox->SetupAttachment(GetMesh(), FName("RightWeaponBone"));
    RightWeaponBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RightWeaponBox->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
    RightWeaponBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
    RightWeaponBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn,
                                                  ECollisionResponse::ECR_Overlap);
}

void AEnemy::ResetCanAttack()
{
    bCanAttack = true;

    check(EnemyController);
    check(EnemyController->GetBlackboardComponent());
    EnemyController->GetBlackboardComponent()->SetValueAsBool(FName("CanAttack"), true);
}

void AEnemy::PlayDeathMontage()
{
    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
    if (AnimInstance == nullptr || DeathMontage == nullptr)
    {
        return;
    }

    AnimInstance->Montage_Play(DeathMontage);

    check(EnemyController);
    UBlackboardComponent* BlackboardComponent = EnemyController->GetBlackboardComponent();
    check(BlackboardComponent);

    BlackboardComponent->SetValueAsBool(TEXT("Dead"), true);

    EnemyController->StopMovement();
}

void AEnemy::DestroyEnemy()
{
    Destroy();
}

void AEnemy::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    UpdateHitNumberWidgetLocation();
}

void AEnemy::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AEnemy::BulletHit_Implementation(const FHitResult& HitResult,
                                      AActor* Shooter,
                                      AController* HitInstigator)
{
    PlayImpactSound();
    SpawnImpactParticles(HitResult.Location);

    // Death is handled by TakeDamage — nothing else to do here if already dying.
    if (bDying)
    {
        return;
    }
}

float AEnemy::TakeDamage(float DamageAmount,
                         const FDamageEvent& DamageEvent,
                         AController* EventInstigator,
                         AActor* DamageCauser)
{
    if (Health - DamageAmount <= 0.0f)
    {
        Health = 0.0f;
        Die();
        return DamageAmount;
    }

    Health -= DamageAmount;

    check(EnemyController);
    check(EnemyController->GetBlackboardComponent());

    // Update the Target key so the enemy pursues whoever shot it,
    // even if the player was outside the AgroSphere.
    EnemyController->GetBlackboardComponent()->SetValueAsObject(FName("Target"), DamageCauser);

    ShowHealthBar();
    TryToStun();

    return DamageAmount;
}
