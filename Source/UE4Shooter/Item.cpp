#include "Item.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Curves/CurveVector.h"
#include "Kismet/GameplayStatics.h"
#include "ShooterCharacter.h"
#include "Sound/SoundCue.h"

AItem::AItem() {
 	PrimaryActorTick.bCanEverTick = true;

	ItemMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ItemMesh"));
	SetRootComponent(ItemMesh);

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->SetupAttachment(GetRootComponent());
	CollisionBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	CollisionBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility,
												ECollisionResponse::ECR_Block);

	PickupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PickupWidget"));
	PickupWidget->SetupAttachment(GetRootComponent());	

	AreaSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AreaSphere"));
	AreaSphere->SetupAttachment(GetRootComponent());	


}

void AItem::StartItemInterpCurve(AShooterCharacter* ShooterCharacter,
								 const bool bForcePlaySound) {
	if (bInterping) {
		return;
	}

	check(ShooterCharacter);
	CharacterRef = ShooterCharacter;

	InterpLocationIndex = CharacterRef->GetItemInterpLocationIndex();

	ItemInterpStartLocation = GetActorLocation();
	bInterping = true;
	SetItemState(EItemState::EIS_EquipInterping);

	GetWorldTimerManager().ClearTimer(PulseCurveTimer);

	GetWorldTimerManager().SetTimer(ItemInterpTimer,
									this,
									&AItem::FinishItemInterp,
									ZCurveTimeDuration);

	// Compute delta yaw between camera and item
	const float CameraYaw{ CharacterRef->GetFollowCamera()->GetComponentRotation().Yaw };
	const float ItemYaw{ GetActorRotation().Yaw };
	CameraToItemDeltaYaw = ItemYaw - CameraYaw;

	PlayPickupSound(bForcePlaySound);

	bCanChangeCustomDepth = false;
}

void AItem::EnableWidgetVisibility() { 
	if (PickupWidget == nullptr) {
		return;
	}

	PickupWidget->SetVisibility(true);
	EnableCustomDepth();
}

void AItem::DisableWidgetVisibility() { 
	if (PickupWidget == nullptr) {
		return;
	}

	PickupWidget->SetVisibility(false);
	DisableCustomDepth();
}

void AItem::BeginPlay() {
	Super::BeginPlay();

	PickupWidget->SetVisibility(false);	

	AreaSphere->OnComponentBeginOverlap.AddDynamic(this,
												   &AItem::OnAreaSphereBeginOverlap);
	AreaSphere->OnComponentEndOverlap.AddDynamic(this,
												 &AItem::OnAreaSphereEndOverlap);

	InitActiveStars();

	SetItemProperties(ItemState);

	InitCustomDepth();

	StartPulseTimer();
}

void AItem::OnConstruction(const FTransform& Transform) { 
	Super::OnConstruction(Transform);

	InitDataTables();

	InitMaterials();	
}

void AItem::InitCustomDepth() { 
	DisableCustomDepth();
}

void AItem::EnableCustomDepth() {
	if (bCanChangeCustomDepth) {
		ItemMesh->SetRenderCustomDepth(true);
	}	
}

void AItem::DisableCustomDepth() { 
	if (bCanChangeCustomDepth) {
		ItemMesh->SetRenderCustomDepth(false);
	}
}

void AItem::InitMaterials() { 
	if (MaterialInstance == nullptr) {
		return;
	}

	DynamicMaterialInstance = UMaterialInstanceDynamic::Create(MaterialInstance,
															   this);
	DynamicMaterialInstance->SetVectorParameterValue(TEXT("FresnelColor"),
													 GlowColor);

	ItemMesh->SetMaterial(MaterialIndex,
						  DynamicMaterialInstance);

	EnableGlowMaterial();
}

void AItem::InitDataTables() { 
	const FString RarityTablePath(TEXT("DataTable'/Game/_Game/DataTable/DT_ItemRarity.DT_ItemRarity'"));
	UObject* NewObject = StaticLoadObject(UDataTable::StaticClass(),
										  nullptr,
										  *RarityTablePath);
	UDataTable* RarityTableObject = Cast<UDataTable>(NewObject);
	if (RarityTableObject == nullptr) {
		return;
	}

	FItemRarityTable* RarityRow = nullptr;
	switch (ItemRarity) {
	case EItemRarity::EIR_Damaged:
		RarityRow = RarityTableObject->FindRow<FItemRarityTable>(FName("Damaged"),
																 TEXT(""));
		break;
	case EItemRarity::EIR_Common:
		RarityRow = RarityTableObject->FindRow<FItemRarityTable>(FName("Common"),
																 TEXT(""));
		break;
	case EItemRarity::EIR_Uncommon:
		RarityRow = RarityTableObject->FindRow<FItemRarityTable>(FName("Uncommon"),
																 TEXT(""));
		break;
	case EItemRarity::EIR_Rare:
		RarityRow = RarityTableObject->FindRow<FItemRarityTable>(FName("Rare"),
																 TEXT(""));
		break;
	case EItemRarity::EIR_Legendary:
		RarityRow = RarityTableObject->FindRow<FItemRarityTable>(FName("Legendary"),
																 TEXT(""));
		break;
	}

	check(RarityRow);

	GlowColor = RarityRow->GlowColor;
	LightColor = RarityRow->LightColor;
	DarkColor = RarityRow->DarkColor;
	StarCount = RarityRow->StarCount;
	InventoryIconBackground = RarityRow->IconBackground;

	if (GetItemMesh()) {
		GetItemMesh()->SetCustomDepthStencilValue(RarityRow->CustomDepthStencil);
	}
}

void AItem::StartPulseTimer() { 
	if (ItemState != EItemState::EIS_Pickup) {
		return;
	}

	GetWorldTimerManager().SetTimer(PulseCurveTimer,
									this,
									&AItem::ResetPulseCurveTimer,
									PulseCurveTime);
}

void AItem::ResetPulseCurveTimer() {
	if (ItemState != EItemState::EIS_Pickup) {
		return;
	}

	StartPulseTimer();
}

void AItem::UpdatePulse() { 
	if (PulseCurve == nullptr ||
		InterpPulseCurve == nullptr || 
		DynamicMaterialInstance == nullptr) {
		return;
	}

	FVector CurveValue{};
	switch (ItemState) {
	case EItemState::EIS_Pickup:
	{
		const float ElapsedTime{ GetWorldTimerManager().GetTimerElapsed(PulseCurveTimer) };
		CurveValue = PulseCurve->GetVectorValue(ElapsedTime);
	}
		break;
	case EItemState::EIS_EquipInterping:
	{
		const float ElapsedTime{ GetWorldTimerManager().GetTimerElapsed(ItemInterpTimer) };
		CurveValue = InterpPulseCurve->GetVectorValue(ElapsedTime);
	}
		break;
	}

	const float GlowAmountParamValue = CurveValue.X * GlowAmount;
	const float FresnelExponentParamValue = CurveValue.Y * FresnelExponent;
	const float FresnelReflectFractionParamValue = CurveValue.Z * FresnelReflectFraction;

	DynamicMaterialInstance->SetScalarParameterValue(TEXT("GlowAmount"),
													 GlowAmountParamValue);
	DynamicMaterialInstance->SetScalarParameterValue(TEXT("FresnelExponent"),
													 FresnelExponentParamValue);
	DynamicMaterialInstance->SetScalarParameterValue(TEXT("FresnelReflectFraction"),
													 FresnelReflectFractionParamValue);
}

void AItem::EnableGlowMaterial() { 
	if (DynamicMaterialInstance == nullptr) {
		return;
	}

	DynamicMaterialInstance->SetScalarParameterValue(TEXT("GlowBlendAlpha"),
													 0.0f);
}

void AItem::DisableGlowMaterial() { 
	if (DynamicMaterialInstance == nullptr) {
		return;
	}

	DynamicMaterialInstance->SetScalarParameterValue(TEXT("GlowBlendAlpha"),
													 1.0f);
}

void AItem::OnAreaSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
									 AActor* OtherActor, 
									 UPrimitiveComponent* OtherComp, 
									 int32 OtherBodyIndex, 
									 bool bFromSweep, 
									 const FHitResult& SweepResult) { 
	AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(OtherActor);
	if (ShooterCharacter) {
		ShooterCharacter->IncrementOverlappedItemCount(1);
	}
}

void AItem::OnAreaSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, 
								   AActor* OtherActor, 
								   UPrimitiveComponent* OtherComp, 
								   int32 OtherBodyIndex) { 
	AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(OtherActor);
	if (ShooterCharacter) {
		ShooterCharacter->DecrementOverlappedItemCount(1);
		ShooterCharacter->UnhighlightInventorySlot();
	}
}

void AItem::InitActiveStars() { 
	switch (ItemRarity) {
	case EItemRarity::EIR_Damaged:
		ActiveStars[0] = true;
		break;
	case EItemRarity::EIR_Common:
		ActiveStars[0] = true;
		ActiveStars[1] = true;
		break;
	case EItemRarity::EIR_Uncommon:
		ActiveStars[0] = true;
		ActiveStars[1] = true;
		ActiveStars[2] = true;
		break;
	case EItemRarity::EIR_Rare:
		ActiveStars[0] = true;
		ActiveStars[1] = true;
		ActiveStars[2] = true;
		ActiveStars[3] = true;
		break;
	case EItemRarity::EIR_Legendary:
		ActiveStars[0] = true;
		ActiveStars[1] = true;
		ActiveStars[2] = true;
		ActiveStars[3] = true;
		ActiveStars[4] = true;
		break;
	}
}

void AItem::SetItemProperties(const EItemState NewItemState) {
	ItemState = NewItemState;

	switch (ItemState) {
	case EItemState::EIS_Pickup:
		// Mesh properties
		ItemMesh->SetSimulatePhysics(false);
		ItemMesh->SetVisibility(true);
		ItemMesh->SetEnableGravity(false);
		ItemMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Area sphere
		AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

		// Collision box
		CollisionBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		CollisionBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility,
													ECollisionResponse::ECR_Block);
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		break;
	case EItemState::EIS_Equipped:
		check(PickupWidget);
		PickupWidget->SetVisibility(false);

		// Mesh properties
		ItemMesh->SetSimulatePhysics(false);
		ItemMesh->SetVisibility(true);
		ItemMesh->SetEnableGravity(false);
		ItemMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Area sphere
		AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Collision box
		CollisionBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		DisableGlowMaterial();
		DisableCustomDepth();

		break;
	case EItemState::EIS_EquipInterping:
		check(PickupWidget);
		PickupWidget->SetVisibility(false);

		// Mesh properties
		ItemMesh->SetSimulatePhysics(false);
		ItemMesh->SetVisibility(true);
		ItemMesh->SetEnableGravity(false);
		ItemMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Area sphere
		AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Collision box
		CollisionBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	case EItemState::EIS_Falling:
		// Mesh properties
		ItemMesh->SetSimulatePhysics(true);
		ItemMesh->SetVisibility(true);
		ItemMesh->SetEnableGravity(true);
		ItemMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		ItemMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic,
												ECollisionResponse::ECR_Block);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

		// Area sphere
		AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Collision box
		CollisionBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	case EItemState::EIS_PickedUp:
		check(PickupWidget);
		PickupWidget->SetVisibility(false);

		// Mesh properties
		ItemMesh->SetSimulatePhysics(false);
		ItemMesh->SetVisibility(false);
		ItemMesh->SetEnableGravity(false);
		ItemMesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
		ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Area sphere
		AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

		// Collision box
		CollisionBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		break;
	}
}

void AItem::FinishItemInterp() {
	bInterping = false;

	check(CharacterRef);
	CharacterRef->PickItem(this);
	CharacterRef->SubtractInterpLocationItemCount(InterpLocationIndex);
	CharacterRef->UnhighlightInventorySlot();

	SetActorScale3D(FVector(1.0f, 1.0f, 1.0f));

	DisableGlowMaterial();

	bCanChangeCustomDepth = true;
	DisableCustomDepth();
}

void AItem::HandleEquipItemInterp(const float DeltaTime) {
	if (bInterping == false ||
		CharacterRef == nullptr ||
		ItemInterpZCurve == nullptr) {
		return;
	}
	
	// Interp location
	const FVector NewItemLocation(GetEquipItemInterpXValue(DeltaTime),
								  GetEquipItemInterpYValue(DeltaTime),
								  GetEquipItemInterpZValue());
	SetActorLocation(NewItemLocation,
					 true,
					 nullptr,
					 ETeleportType::TeleportPhysics);

	// Interp rotation
	const float CameraRotationYaw{ CharacterRef->GetFollowCamera()->GetComponentRotation().Yaw };
	FRotator NewItemRotation( 0.0f, 
							 CameraRotationYaw + CameraToItemDeltaYaw,
							 0.0f );
	SetActorRotation(NewItemRotation,
					 ETeleportType::TeleportPhysics);

	// Interp scale
	SetActorScale3D(GetEquipItemInterpScaleValue());
}

float AItem::GetEquipItemInterpXValue(const float DeltaTime) const {
	const FVector CameraInterpLocation{ CharacterRef->GetInterpLocation(InterpLocationIndex) };
	const FVector CurrentLocation{ GetActorLocation() };
	return FMath::FInterpTo(CurrentLocation.X,
							CameraInterpLocation.X,
							DeltaTime,
							30.0f);
}

float AItem::GetEquipItemInterpYValue(const float DeltaTime) const {
	const FVector CameraInterpLocation{ CharacterRef->GetInterpLocation(InterpLocationIndex) };
	const FVector CurrentLocation{ GetActorLocation() };
	return FMath::FInterpTo(CurrentLocation.Y,
							CameraInterpLocation.Y,
							DeltaTime,
							30.0f);
}

float AItem::GetEquipItemInterpZValue() const {
	// Compute the delta in Z axis between the item and the camera	
	const FVector CameraInterpLocation{ CharacterRef->GetInterpLocation(InterpLocationIndex) };
	const FVector ItemToCamera = CameraInterpLocation - ItemInterpStartLocation;
	const FVector ItemToCameraZVector{ FVector(0.0f,
											   0.0f,
											   ItemToCamera.Z) };
	const float ItemToCameraDeltaZ = ItemToCameraZVector.Size();

	// Sample the z curve value and compute the interp z value
	const float TimerElapsedTime = GetWorldTimerManager().GetTimerElapsed(ItemInterpTimer);
	const float ZCurveValue = ItemInterpZCurve->GetFloatValue(TimerElapsedTime);

	return ItemInterpStartLocation.Z + ZCurveValue * ItemToCameraDeltaZ;
}

FVector AItem::GetEquipItemInterpScaleValue() const {
	if (ItemInterpScaleCurve == nullptr) {
		return FVector(1.0f, 1.0f, 1.0f);
	}

	const float TimerElapsedTime = GetWorldTimerManager().GetTimerElapsed(ItemInterpTimer);
	const float ScaleCurveValue{ ItemInterpScaleCurve->GetFloatValue(TimerElapsedTime) };

	return FVector(ScaleCurveValue,
				   ScaleCurveValue,
				   ScaleCurveValue);
}

FVector AItem::GetInterpLocation() const {
	check(CharacterRef);

	switch (ItemType) {
	case EItemType::EIT_Ammo:
		return CharacterRef->GetInterpLocation(InterpLocationIndex);
		break;
	case EItemType::EIT_Weapon:
		return CharacterRef->GetWeaponInterpLocation();
		break;
	default:
		return FVector();
		break;
	}
}

void AItem::PlayPickupSound(const bool bForcePlaySound) {
	check(CharacterRef);

	if (PickupSound && 
		(bForcePlaySound || CharacterRef->TryToStartPickupSoundTimer())) {
		UGameplayStatics::PlaySound2D(this,
									  PickupSound);
	}
}

void AItem::PlayEquipSound(const bool bForcePlaySound) {
	check(CharacterRef);

	if (EquipSound && 
		(bForcePlaySound || CharacterRef->TryToStartEquipSoundTimer())) {
		UGameplayStatics::PlaySound2D(this,
									  EquipSound);
	}
}

void AItem::Tick(float DeltaTime) {
	Super::Tick(DeltaTime);

	HandleEquipItemInterp(DeltaTime);

	UpdatePulse();
}

