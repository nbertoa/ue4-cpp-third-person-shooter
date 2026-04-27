#include "Ammo.h"

#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "ShooterCharacter.h"

AAmmo::AAmmo() {
    // Ammo Mesh
    AmmoMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AmmoMesh"));
    SetRootComponent(AmmoMesh);

    GetCollisionBox()->SetupAttachment(GetRootComponent());
    GetPickupWidget()->SetupAttachment(GetRootComponent());
    GetAreaSphere()->SetupAttachment(GetRootComponent());

	// Ammo sphere component
	AmmoCollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AmmoCollisionSphere"));
	AmmoCollisionSphere->SetupAttachment(GetRootComponent());
	AmmoCollisionSphere->SetSphereRadius(50.0f);

	ItemType = EItemType::EIT_Ammo;
}

void AAmmo::Tick(float DeltaTime) { 
    Super::Tick(DeltaTime);
}

void AAmmo::BeginPlay() { 
    Super::BeginPlay();

	AmmoCollisionSphere->OnComponentBeginOverlap.AddDynamic(this,
															&AAmmo::OnAmmoSphereBeginOverlap);
}

void AAmmo::SetItemProperties(const EItemState NewItemState) { 
    Super::SetItemProperties(NewItemState);

	switch (GetItemState()) {
	case EItemState::EIS_Pickup:
		// Mesh properties
		AmmoMesh->SetSimulatePhysics(false);
		AmmoMesh->SetVisibility(true);
		AmmoMesh->SetEnableGravity(false);
		AmmoMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		AmmoMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	case EItemState::EIS_Equipped:
		// Mesh properties
		AmmoMesh->SetSimulatePhysics(false);
		AmmoMesh->SetVisibility(true);
		AmmoMesh->SetEnableGravity(false);
		AmmoMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		AmmoMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	case EItemState::EIS_EquipInterping:
		// Mesh properties
		AmmoMesh->SetSimulatePhysics(false);
		AmmoMesh->SetVisibility(true);
		AmmoMesh->SetEnableGravity(false);
		AmmoMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		AmmoMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	case EItemState::EIS_Falling:
		// Mesh properties
		AmmoMesh->SetSimulatePhysics(true);
		AmmoMesh->SetVisibility(true);
		AmmoMesh->SetEnableGravity(true);
		AmmoMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		AmmoMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic,
												ECollisionResponse::ECR_Block);
		AmmoMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		break;
	}
}

void AAmmo::EnableCustomDepth() {
	AmmoMesh->SetRenderCustomDepth(true);
}

void AAmmo::DisableCustomDepth() { 
	AmmoMesh->SetRenderCustomDepth(false);
}

void AAmmo::OnAmmoSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, 
									 AActor* OtherActor, 
									 UPrimitiveComponent* OtherComp, 
									 int32 OtherBodyIndex, 
									 bool bFromSweep, 
									 const FHitResult& SweepResult) { 
	AShooterCharacter* OverlappingCharacter = Cast<AShooterCharacter>(OtherActor);
	if (OverlappingCharacter == nullptr) {
		return;
	}

	StartItemInterpCurve(OverlappingCharacter);
	AmmoCollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
