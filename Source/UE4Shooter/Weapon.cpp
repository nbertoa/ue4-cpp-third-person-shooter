#include "Weapon.h"

AWeapon::AWeapon() {
    PrimaryActorTick.bCanEverTick = true;

    ItemType = EItemType::EIT_Weapon;
}

void AWeapon::Tick(float DeltaTime) {
    Super::Tick(DeltaTime);

    if (GetItemState() == EItemState::EIS_Falling &&
        bFalling) {
        const float MeshYaw = GetItemMesh()->GetComponentRotation().Yaw;
        const FRotator MeshRotation{ 0.0f, MeshYaw, 0.0f };
        GetItemMesh()->SetWorldRotation(MeshRotation,
                                        false,
                                        nullptr,
                                        ETeleportType::TeleportPhysics);
    }

    UpdateSlideDisplacementAndRecoilRotation();
}

void AWeapon::ThrowWeapon() { 
    USkeletalMeshComponent* MeshItem = GetItemMesh();
    check(MeshItem);
    const float MeshYaw = MeshItem->GetComponentRotation().Yaw;
    const FRotator MeshRotation{0.0f, MeshYaw, 0.0f};

    MeshItem->SetWorldRotation(MeshRotation,
                               false,
                               nullptr,
                               ETeleportType::TeleportPhysics);

    // Weapon throw direction
    const FVector MeshForward{ MeshItem->GetForwardVector() };
    FVector ImpulseDirection{ MeshItem->GetRightVector() };
    ImpulseDirection = ImpulseDirection.RotateAngleAxis(-20.0f,
                                                        MeshForward);
    const float RandomRotation{ FMath::FRandRange(0.0f,
                                                  30.0f) };
    const FVector UpVector{ 0.0f, 0.0f, 1.0f };
    ImpulseDirection = ImpulseDirection.RotateAngleAxis(RandomRotation,
                                                        UpVector);
    ImpulseDirection *= 20'000.0f;

    MeshItem->AddImpulse(ImpulseDirection);

    bFalling = true;
    GetWorldTimerManager().SetTimer(ThrowWeaponTimer,
                                    this,
                                    &AWeapon::StopFalling,
                                    ThrowWeaponTime);

    EnableGlowMaterial();
}

void AWeapon::DecrementAmmo() { 
    check(AmmoCount >= 0);

    if (AmmoCount != 0) {
        --AmmoCount;
    }
}

void AWeapon::ReloadAmmo(const int32 AmmoAmount) { 
    check(AmmoCount + AmmoAmount <= MagazineCapacity);
    AmmoCount += AmmoAmount;
}

void AWeapon::StartSlideTimer() { 
    if (WeaponType != EWeaponType::EWT_Pistol) {
        return;
    }

    bMovingSlide = true;

    GetWorldTimerManager().SetTimer(SlideTimer,
                                    this,
                                    &AWeapon::FinishMovingSlide,
                                    SlideDisplacementTime);
}

void AWeapon::BeginPlay() {
    Super::BeginPlay();

    if (BoneToHide != FName("")) {
        GetItemMesh()->HideBoneByName(BoneToHide,
                                      EPhysBodyOp::PBO_None);
    }
}

void AWeapon::StopFalling() {
    bFalling = false;
    SetItemState(EItemState::EIS_Pickup);

    StartPulseTimer();
}

void AWeapon::OnConstruction(const FTransform& Transform) { 
    Super::OnConstruction(Transform);

    InitDataTables();
}

void AWeapon::FinishMovingSlide() { 
    bMovingSlide = false;
}

void AWeapon::UpdateSlideDisplacementAndRecoilRotation() {
    if (WeaponType != EWeaponType::EWT_Pistol ||
        SlideDisplacementCurve == nullptr ||
        bMovingSlide == false) {
        return;
    }

    const float ElapsedTime{GetWorldTimerManager().GetTimerElapsed(SlideTimer)};
    const float CurveValue{SlideDisplacementCurve->GetFloatValue(ElapsedTime)};
    SlideDisplacement = CurveValue * MaxSlideDisplacement;
    RecoilRotation = CurveValue * MaxRecoilRotation;
}

void AWeapon::InitDataTables() { 
    const FString WeaponTablePath{ TEXT("DataTable'/Game/_Game/DataTable/DT_Weapon.DT_Weapon'") };
    UObject* NewObject = StaticLoadObject(UDataTable::StaticClass(),
                                          nullptr,
                                          *WeaponTablePath);
    UDataTable* WeaponTableObject = Cast<UDataTable>(NewObject);
    if (WeaponTableObject == nullptr) {
        return;
    }

    FWeaponDataTable* WeaponDataRow = nullptr;
    switch (WeaponType) {
    case EWeaponType::EWT_SubmachineGun:
        WeaponDataRow = WeaponTableObject->FindRow<FWeaponDataTable>(FName("SubmachineGun"),
                                                                     TEXT(""));
        break;
    case EWeaponType::EWT_AssaultRifle:
        WeaponDataRow = WeaponTableObject->FindRow<FWeaponDataTable>(FName("AssaultRifle"),
                                                                     TEXT(""));
        break;
    case EWeaponType::EWT_Pistol:
        WeaponDataRow = WeaponTableObject->FindRow<FWeaponDataTable>(FName("Pistol"),
                                                                     TEXT(""));
        break;
    }

    check(WeaponDataRow);

    SetInventoryAmmoIconItem(WeaponDataRow->AmmoIcon);
    AmmoType = WeaponDataRow->AmmoType;
    SetEquipSound(WeaponDataRow->EquipSound);
    SetInventoryIconItem(WeaponDataRow->InventoryIcon);
    GetItemMesh()->SetSkeletalMesh(WeaponDataRow->ItemMesh);
    SetItemName(WeaponDataRow->ItemName);
    MagazineCapacity = WeaponDataRow->MagazineCapacity;
    SetPickupSound(WeaponDataRow->PickupSound);
    AmmoCount = WeaponDataRow->WeaponAmmo;
    SetMaterialInstance(WeaponDataRow->MaterialInstance);
    ClipBoneName = WeaponDataRow->ClipBoneName;
    ReloadMontageSection = WeaponDataRow->ReloadMontageSection;
    GetItemMesh()->SetAnimInstanceClass(WeaponDataRow->AnimBP);
    CrosshairsMiddle = WeaponDataRow->CrosshairsMiddle;
    CrosshairsTop = WeaponDataRow->CrosshairsTop;
    CrosshairsBottom = WeaponDataRow->CrosshairsBottom;
    CrosshairsLeft = WeaponDataRow->CrosshairsLeft;
    CrosshairsRight = WeaponDataRow->CrosshairsRight;
    AutoFireRate = WeaponDataRow->AutoFireRate;
    MuzzleFlash = WeaponDataRow->MuzzleFlash;
    FireSound = WeaponDataRow->FireSound;
    BoneToHide = WeaponDataRow->BoneToHide;
    bAutomatic = WeaponDataRow->bAutomatic;
    Damage = WeaponDataRow->Damage;
    HeadShotDamage = WeaponDataRow->HeadShotDamage;

    // Clear previous material index
    GetItemMesh()->SetMaterial(GetMaterialIndex(),
                               nullptr);
    SetMaterialIndex(WeaponDataRow->MaterialIndex);

    InitMaterials();
}
