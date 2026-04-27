#pragma once

#include "CoreMinimal.h"
#include "AmmoType.h"
#include "Item.h"
#include "Ammo.generated.h"

UCLASS()
class UE4SHOOTER_API AAmmo : public AItem
{
	GENERATED_BODY()

public:
	AAmmo();

	void Tick(float DeltaTime) override;

	FORCEINLINE class UStaticMeshComponent* GetAmmoMesh() const { return AmmoMesh; }

	FORCEINLINE EAmmoType GetAmmoType() const { return AmmoType; }

	FORCEINLINE int32 GetAmmoCount() const { return ItemCount; }

	//
    // Custom depth
    //

	void EnableCustomDepth() override;

	void DisableCustomDepth() override;

protected:
	void BeginPlay() override;

	void SetItemProperties(const EItemState NewItemState) override;

private:
	UFUNCTION()
		void OnAmmoSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
									  AActor* OtherActor,
									  UPrimitiveComponent* OtherComp,
									  int32 OtherBodyIndex,
									  bool bFromSweep,
									  const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere,
			  BlueprintReadOnly,
			  Category = Ammo,
			  meta = (AllowPrivateAccess = "true"))
		class UStaticMeshComponent* AmmoMesh{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = Ammo,
			  meta = (AllowPrivateAccess = "true"))
		EAmmoType AmmoType{ EAmmoType::EAT_9mm };

	UPROPERTY(EditAnywhere,
			  BlueprintReadWrite,
			  Category = Ammo,
			  meta = (AllowPrivateAccess = "true"))
		UTexture2D* AmmoIconTexture{ nullptr };

	UPROPERTY(EditAnywhere,
			  BlueprintReadOnly,
			  Category = Ammo,
			  meta = (AllowPrivateAccess = "true"))
		class USphereComponent* AmmoCollisionSphere{ nullptr };
};
