#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "Item.generated.h"

UENUM(BlueprintType)
enum class EItemRarity : uint8 {
	EIR_Damaged UMETA(DisplayName = "Damaged"),
	EIR_Common UMETA(DisplayName = "Common"),
	EIR_Uncommon UMETA(DisplayName = "Uncommon"),
	EIR_Rare UMETA(DisplayName = "Rare"),
	EIR_Legendary UMETA(DisplayName = "Legendary"),
};

UENUM(BlueprintType)
enum class EItemState : uint8 {
	EIS_Pickup UMETA(DisplayName = "Pickup"),
	EIS_EquipInterping UMETA(DisplayName = "EquipInterping"),
	EIS_PickedUp UMETA(DisplayName = "PickedUp"),
	EIS_Equipped UMETA(DisplayName = "Equipped"),
	EIS_Falling UMETA(DisplayName = "Falling"),
};

UENUM(BlueprintType)
enum class EItemType : uint8 {
	EIT_Ammo UMETA(DisplayName = "Ammo"),
	EIT_Weapon UMETA(DisplayName = "Weapon"),
};

USTRUCT(BlueprintType)
struct FItemRarityTable : public FTableRowBase {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FLinearColor GlowColor;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FLinearColor LightColor;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		FLinearColor DarkColor;

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		int32 StarCount{ 0 };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		UTexture2D* IconBackground{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite)
		int32 CustomDepthStencil { 0 };
};

UCLASS()
class UE4SHOOTER_API AItem : public AActor {
	GENERATED_BODY()
	
public:	
	AItem();

	void Tick(float DeltaTime) override;	

	FORCEINLINE class USphereComponent* GetAreaSphere() const { return AreaSphere; }

	FORCEINLINE class UBoxComponent* GetCollisionBox() const { return CollisionBox; }

	FORCEINLINE EItemState GetItemState() const { return ItemState; }

	FORCEINLINE void SetItemState(const EItemState NewItemState) { SetItemProperties(NewItemState); }

	FORCEINLINE class USkeletalMeshComponent* GetItemMesh() const { return ItemMesh; }

	FORCEINLINE EItemType GetItemType() const { return ItemType; }

	FORCEINLINE void SetCharacter(class AShooterCharacter* ShooterCharacter) { CharacterRef = ShooterCharacter; }

	FORCEINLINE void SetInventoryFull(const bool bFull) { bIsInventoryFull = bFull; }

	void StartItemInterpCurve(class AShooterCharacter* ShooterCharacter,
							  const bool bForcePlaySound = false);

	void EnableWidgetVisibility();

	void DisableWidgetVisibility();

	FORCEINLINE void SetItemName(const FString& Name) { ItemName = Name; }

	//
	// Sound
	//

	void PlayPickupSound(const bool bForcePlaySound = false);

	void PlayEquipSound(const bool bForcePlaySound = false);

	FORCEINLINE void SetPickupSound(class USoundCue* Sound) { PickupSound = Sound; }

	FORCEINLINE void SetEquipSound(class USoundCue* Sound) { EquipSound = Sound; }

	//
	// Inventory
	//

	FORCEINLINE int32 GetSlotIndex() const { return SlotIndex; }

	FORCEINLINE void SetSlotIndex(const int32 NewSlotIndex) { SlotIndex = NewSlotIndex; }

	FORCEINLINE void SetInventoryAmmoIconItem(UTexture2D* Item) { InventoryAmmoIconItem = Item; }

	FORCEINLINE void SetInventoryIconItem(UTexture2D* Item) { InventoryIconItem = Item; }

	//
	// Materials
	//

	FORCEINLINE void SetMaterialInstance(UMaterialInstance* MaterialInst) { MaterialInstance = MaterialInst; }

	FORCEINLINE void SetMaterialIndex(const int32 Index) { MaterialIndex = Index; }
	FORCEINLINE int32 GetMaterialIndex() const { return MaterialIndex; }

protected:
	void BeginPlay() override;

	void OnConstruction(const FTransform& Transform) override;

	FORCEINLINE class UWidgetComponent* GetPickupWidget() const { return PickupWidget; }

	virtual void SetItemProperties(const EItemState NewItemState);

	//
	// Widget item info
	//

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		int32 ItemCount { 0 };

	//
	// Item Properties
	// 

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		EItemType ItemType { EItemType::EIT_Ammo };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		int32 InterpLocationIndex{ 0 };

	//
	// Materials
	//

	void EnableGlowMaterial();

	void DisableGlowMaterial();

	virtual void EnableCustomDepth();

	virtual void DisableCustomDepth();

	void InitMaterials();

	// Pulse curve

	void StartPulseTimer();

	void ResetPulseCurveTimer();

	void UpdatePulse();

private:
	UFUNCTION()
	void OnAreaSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
								  AActor* OtherActor,
								  UPrimitiveComponent* OtherComp,
								  int32 OtherBodyIndex,
								  bool bFromSweep,
								  const FHitResult& SweepResult);

	UFUNCTION()
	void OnAreaSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
								AActor* OtherActor, 
								UPrimitiveComponent* OtherComp, 
								int32 OtherBodyIndex);

	void InitActiveStars();	

	//
	// Pickup interp
	//

	void FinishItemInterp();

	void HandleEquipItemInterp(const float DeltaTime);

	float GetEquipItemInterpXValue(const float DeltaTime) const;

	float GetEquipItemInterpYValue(const float DeltaTime) const;

	float GetEquipItemInterpZValue() const;

	FVector GetEquipItemInterpScaleValue() const;

	FVector GetInterpLocation() const;

	//
    // Materials
    //

	virtual void InitCustomDepth();	

	//
	// Data tables
	//

	void InitDataTables();

	//
	// Materials
	//

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class AShooterCharacter* CharacterRef{ nullptr };

	//
	// Properties
	//

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class USkeletalMeshComponent* ItemMesh{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UBoxComponent* CollisionBox{ nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		EItemState ItemState { EItemState::EIS_Pickup };

	//
    // Widget 
    //

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UWidgetComponent* PickupWidget{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class USphereComponent* AreaSphere{ nullptr };

	// Widget item info

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		FString ItemName{ "Default " };

	// Rarity

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		EItemRarity ItemRarity{ EItemRarity::EIR_Damaged };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		TArray<bool> ActiveStars{ false, false, false, false, false };

	//
	// Pickup interp
	//

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UCurveFloat* ItemInterpZCurve{ nullptr };

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UCurveFloat* ItemInterpScaleCurve{ nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		FVector ItemInterpStartLocation{ 0.0f, 0.0f, 0.0f };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		FVector CameraTargetLocation { 0.0f, 0.0f, 0.0f	};

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		bool bInterping{ false };

	FTimerHandle ItemInterpTimer;

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
	float ZCurveTimeDuration{ 0.7f };

	float CameraToItemDeltaYaw{ 0.0f };

	//
	// Sound
	//

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class USoundCue* PickupSound{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class USoundCue* EquipSound{ nullptr };

	//
	// Material
	//

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		int32 MaterialIndex{ 0 };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UMaterialInstanceDynamic* DynamicMaterialInstance{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UMaterialInstance* MaterialInstance{ nullptr };

	bool bCanChangeCustomDepth{ true };

	// Pulse curve

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UCurveVector* PulseCurve{ nullptr };

	FTimerHandle PulseCurveTimer;

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		float PulseCurveTime{ 5.0f };

	UPROPERTY(VisibleAnywhere,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		float GlowAmount{ 150.0f };

	UPROPERTY(VisibleAnywhere,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		float FresnelExponent{ 3.0f };

	UPROPERTY(VisibleAnywhere,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		float FresnelReflectFraction{ 4.0f };

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "Item Properties",
			  meta = (AllowPrivateAccess = "true"))
		class UCurveVector* InterpPulseCurve{ nullptr };

	// Inventory

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Inventory",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* InventoryIconBackground { nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Inventory",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* InventoryIconItem {	nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = "Inventory",
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* InventoryAmmoIconItem {	nullptr	};

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Inventory",
			  meta = (AllowPrivateAccess = "true"))
		int32 SlotIndex { 0 };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Inventory",
			  meta = (AllowPrivateAccess = "true"))
		bool bIsInventoryFull{ false };

	//
	// Data table
	//

	UPROPERTY(EditDefaultsOnly,
			  BlueprintReadOnly,
			  Category = "DataTable",
			  meta = (AllowPrivateAccess = "true"))
		class UDataTable* ItemRarityDataTable{ nullptr };

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Rarity",
			  meta = (AllowPrivateAccess = "true"))
		FLinearColor GlowColor;

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Rarity",
			  meta = (AllowPrivateAccess = "true"))
		FLinearColor LightColor;

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Rarity",
			  meta = (AllowPrivateAccess = "true"))
		FLinearColor DarkColor;

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = "Rarity",
			  meta = (AllowPrivateAccess = "true"))
		int32 StarCount{ 0 };
};
