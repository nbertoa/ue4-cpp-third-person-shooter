#pragma once

#include "CoreMinimal.h"
#include "AmmoType.h"
#include "Engine/DataTable.h"
#include "Item.h"
#include "WeaponType.h"
#include "Weapon.generated.h"

USTRUCT(BlueprintType)
struct FWeaponDataTable : public FTableRowBase {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		EAmmoType AmmoType;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		int32 WeaponAmmo{ 0 };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		int32 MagazineCapacity{ 0 };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		class USoundCue* PickupSound{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		class USoundCue* EquipSound{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		USkeletalMesh* ItemMesh{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FString ItemName;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* InventoryIcon{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* AmmoIcon{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UMaterialInstance* MaterialInstance{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		int32 MaterialIndex { 0 };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FName ClipBoneName;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FName ReloadMontageSection;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		TSubclassOf<UAnimInstance> AnimBP;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* CrosshairsMiddle { nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* CrosshairsLeft { nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* CrosshairsRight { nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* CrosshairsBottom { nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* CrosshairsTop { nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		float AutoFireRate{0.0f};

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		class UParticleSystem* MuzzleFlash{nullptr};

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		USoundCue* FireSound {nullptr};

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FName BoneToHide;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		bool bAutomatic{true};

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		float Damage{ 0.0f };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		float HeadShotDamage{ 0.0f };
};

UCLASS()
class UE4SHOOTER_API AWeapon : public AItem {
	GENERATED_BODY()
public:
	AWeapon();

	void Tick(float DeltaTime) override;

	//
	// Throw Weapon
	//

	void ThrowWeapon();

	//
	// Ammo
	//

	FORCEINLINE int32 GetAmmoCount() const { return AmmoCount; }

	FORCEINLINE int32 GetMagazineCapacity() const { return MagazineCapacity; }

	FORCEINLINE int32 GetMagazineEmptySpace() const { return MagazineCapacity - AmmoCount; }

	void DecrementAmmo();

	FORCEINLINE EWeaponType GetWeaponType() const { return WeaponType; }

	FORCEINLINE EAmmoType GetAmmoType() const { return AmmoType; }

	FORCEINLINE float GetDamage() const { return Damage; }

	FORCEINLINE float GetHeadShotDamage() const { return HeadShotDamage; }

	//
	// Reload
	//

	FORCEINLINE const FName& GetReloadMontageSection() const { return ReloadMontageSection; }

	void ReloadAmmo(const int32 AmmoAmount);

	FORCEINLINE const FName& GetClipBoneName() const { return ClipBoneName; }

	FORCEINLINE void SetMovingClip(const bool MovingClip) { bMovingClip = MovingClip; }

	FORCEINLINE bool IsClipFull() const { return AmmoCount == MagazineCapacity; }

	FORCEINLINE bool IsClipEmpty() const { return AmmoCount == 0; }

	//
	// Data tables
	//

	FORCEINLINE float GetAutoFireRate() const { return AutoFireRate; }
	FORCEINLINE class UParticleSystem* GetMuzzleFlash() const { return MuzzleFlash; }
	FORCEINLINE USoundCue* GetFireSound() const { return FireSound; }

	void StartSlideTimer();

	//
	// Properties
	//

	FORCEINLINE bool IsAutomatic() const { return bAutomatic; }

protected:
	void BeginPlay() override;

	//
	// Throw weapon
	//

	void StopFalling();

	void OnConstruction(const FTransform& Transform) override;

	void FinishMovingSlide();

	void UpdateSlideDisplacementAndRecoilRotation();

private:
	//
	// Data tables
	//

	void InitDataTables();

	//
	// Throw weapon
	//

	FTimerHandle ThrowWeaponTimer;

	float ThrowWeaponTime{ 0.7f };

	bool bFalling{ false };

	//
	// Ammo
	//

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
		int32 AmmoCount { 30 };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
		int32 MagazineCapacity { 30 };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
	EWeaponType WeaponType{ EWeaponType::EWT_SubmachineGun };

		UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
	EAmmoType AmmoType{ EAmmoType::EAT_9mm };

	UPROPERTY(EditAnywhere,
				BlueprintReadWrite,
				Category = "Weapon Properties",
				meta = (AllowPrivateAccess = "true"))
		float Damage{ 0.0f };

	UPROPERTY(EditAnywhere,
				BlueprintReadWrite,
				Category = "Weapon Properties",
				meta = (AllowPrivateAccess = "true"))
		float HeadShotDamage{ 0.0f };

	// 
	// Reload
	//

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
		FName ReloadMontageSection { TEXT("ReloadSMG") };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
		bool bMovingClip{ false };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Weapon Properties",
			  meta = (AllowPrivateAccess = "true"))
		FName ClipBoneName{ TEXT("smg_clip") };
	
	//
	// Data tables
	//

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		UDataTable* WeaponDataTable{ nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* CrosshairsMiddle { nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* CrosshairsLeft { nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* CrosshairsRight { nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* CrosshairsBottom { nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* CrosshairsTop { nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		float AutoFireRate{ 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		class UParticleSystem* MuzzleFlash{ nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		USoundCue* FireSound { nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		FName BoneToHide;

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		bool bAutomatic{ true };

	//
	// Weapon
	//

	// Slide and recoil

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
		float SlideDisplacement{ 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
		float RecoilRotation{ 0.0f };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
		UCurveFloat* SlideDisplacementCurve { nullptr };

	FTimerHandle SlideTimer;

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
		float SlideDisplacementTime{0.2f};

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
	bool bMovingSlide{ false };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
	float MaxSlideDisplacement{0.4f};

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Pistol",
			  meta = (AllowPrivateAccess = "true"))
		float MaxRecoilRotation{ 20.0f };
};
