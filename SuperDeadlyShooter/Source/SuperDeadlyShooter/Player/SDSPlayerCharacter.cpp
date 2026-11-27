#include "Player/SDSPlayerCharacter.h"

#include "Camera/SDSCameraComponent.h"
#include "Combat/SDSPlayerMeleeComponent.h"
#include "Core/SDSGameplayTags.h"
#include "Interaction/SDSInteractionScannerComponent.h"
#include "Inventory/SDSInventoryComponent.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "SuperDeadlyShooter.h"

namespace SDSInputHelpers
{
	static UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType ValueType)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = ValueType;
		return Action;
	}

	static void MapKey(UInputMappingContext* IMC, UInputAction* Action, const FKey& Key, bool bNegate = false, bool bSwizzleYXZ = false)
	{
		FEnhancedActionKeyMapping& Mapping = IMC->MapKey(Action, Key);
		if (bSwizzleYXZ)
		{
			UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(IMC);
			Swizzle->Order = EInputAxisSwizzle::YXZ;
			Mapping.Modifiers.Add(Swizzle);
		}
		if (bNegate)
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(IMC);
			Mapping.Modifiers.Add(Negate);
		}
	}
}

ASDSPlayerCharacter::ASDSPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->MaxWalkSpeed = 600.f;
	MoveComp->JumpZVelocity = 480.f;
	MoveComp->AirControl = 0.35f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());
	CameraBoom->TargetArmLength = 0.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;

	FirstPersonCamera = CreateDefaultSubobject<USDSCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FirstPersonCamera->bUsePawnControlRotation = true;

	InteractionScannerComponent = CreateDefaultSubobject<USDSInteractionScannerComponent>(TEXT("InteractionScannerComponent"));

	WeaponEquipmentComponent = CreateDefaultSubobject<USDSWeaponEquipmentComponent>(TEXT("WeaponEquipmentComponent"));

	MeleeComponent = CreateDefaultSubobject<USDSPlayerMeleeComponent>(TEXT("MeleeComponent"));

	InventoryComponent = CreateDefaultSubobject<USDSInventoryComponent>(TEXT("InventoryComponent"));
}

void ASDSPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	EnsureDefaultInputAssets();
	if (FirstPersonCamera)
	{
		FirstPersonCamera->ApplyCameraProfile();
	}
}

void ASDSPlayerCharacter::EnsureDefaultInputAssets()
{
	if (!MoveAction) { MoveAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D); }
	if (!LookAction) { LookAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D); }
	if (!JumpAction) { JumpAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean); }
	if (!FireAction) { FireAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Fire"), EInputActionValueType::Boolean); }
	if (!ReloadAction) { ReloadAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Reload"), EInputActionValueType::Boolean); }
	if (!InteractAction) { InteractAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean); }
	if (!MeleeAction) { MeleeAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Melee"), EInputActionValueType::Boolean); }
	if (!SwitchWeaponAction) { SwitchWeaponAction = SDSInputHelpers::MakeAction(this, TEXT("IA_SwitchWeapon"), EInputActionValueType::Axis1D); }
	if (!EquipItemAction) { EquipItemAction = SDSInputHelpers::MakeAction(this, TEXT("IA_EquipItem"), EInputActionValueType::Boolean); }
	if (!ToggleCameraAction) { ToggleCameraAction = SDSInputHelpers::MakeAction(this, TEXT("IA_ToggleCamera"), EInputActionValueType::Boolean); }

	if (!DefaultMappingContext)
	{
		DefaultMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_SDS_Default"));

		// WASD Movement (X = Right/Left, Y = Forward/Backward)
		SDSInputHelpers::MapKey(DefaultMappingContext, MoveAction, EKeys::W, false, true);
		SDSInputHelpers::MapKey(DefaultMappingContext, MoveAction, EKeys::S, true, true);
		SDSInputHelpers::MapKey(DefaultMappingContext, MoveAction, EKeys::D, false, false);
		SDSInputHelpers::MapKey(DefaultMappingContext, MoveAction, EKeys::A, true, false);

		// Mouse Look (Negate Y so mouse up pitches up)
		{
			FEnhancedActionKeyMapping& LookMapping = DefaultMappingContext->MapKey(LookAction, EKeys::Mouse2D);
			UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(DefaultMappingContext);
			NegateY->bX = false;
			NegateY->bY = true;
			NegateY->bZ = false;
			LookMapping.Modifiers.Add(NegateY);
		}

		// Jump
		SDSInputHelpers::MapKey(DefaultMappingContext, JumpAction, EKeys::SpaceBar);

		// Extensibility Hooks
		SDSInputHelpers::MapKey(DefaultMappingContext, FireAction, EKeys::LeftMouseButton);
		SDSInputHelpers::MapKey(DefaultMappingContext, ReloadAction, EKeys::R);
		SDSInputHelpers::MapKey(DefaultMappingContext, InteractAction, EKeys::E);
		SDSInputHelpers::MapKey(DefaultMappingContext, MeleeAction, EKeys::V);
		SDSInputHelpers::MapKey(DefaultMappingContext, SwitchWeaponAction, EKeys::MouseWheelAxis);
		SDSInputHelpers::MapKey(DefaultMappingContext, SwitchWeaponAction, EKeys::One);
		SDSInputHelpers::MapKey(DefaultMappingContext, SwitchWeaponAction, EKeys::Two, true);
		SDSInputHelpers::MapKey(DefaultMappingContext, EquipItemAction, EKeys::Q);
		SDSInputHelpers::MapKey(DefaultMappingContext, ToggleCameraAction, EKeys::P);
	}
}

void ASDSPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	EnsureDefaultInputAssets();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		SDS_LOG(Warning, TEXT("ASDSPlayerCharacter requires EnhancedInputComponent."));
		return;
	}

	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleMove);
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleLook);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

	EnhancedInput->BindAction(FireAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleFireStarted);
	EnhancedInput->BindAction(FireAction, ETriggerEvent::Completed, this, &ASDSPlayerCharacter::HandleFireCompleted);
	EnhancedInput->BindAction(ReloadAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleReload);
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleInteract);
	EnhancedInput->BindAction(MeleeAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleMelee);
	EnhancedInput->BindAction(SwitchWeaponAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleSwitchWeapon);
	EnhancedInput->BindAction(EquipItemAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleEquipItem);
	EnhancedInput->BindAction(ToggleCameraAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleToggleCamera);
}

void ASDSPlayerCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D MoveAxis = Value.Get<FVector2D>();
	if (!Controller || MoveAxis.IsNearlyZero())
	{
		return;
	}

	const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDir, MoveAxis.Y);
	AddMovementInput(RightDir, MoveAxis.X);
}

void ASDSPlayerCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	if (!Controller || LookAxis.IsNearlyZero())
	{
		return;
	}

	const float Sensitivity = FirstPersonCamera ? FirstPersonCamera->GetLookSensitivity() : 1.0f;
	AddControllerYawInput(LookAxis.X * Sensitivity);
	AddControllerPitchInput(LookAxis.Y * Sensitivity);
}

void ASDSPlayerCharacter::HandleFireStarted(const FInputActionValue& Value)
{
	if (WeaponEquipmentComponent)
	{
		WeaponEquipmentComponent->StartFire();
	}
}

void ASDSPlayerCharacter::HandleFireCompleted(const FInputActionValue& Value)
{
	if (WeaponEquipmentComponent)
	{
		WeaponEquipmentComponent->StopFire();
	}
}

void ASDSPlayerCharacter::HandleReload(const FInputActionValue& Value)
{
	if (WeaponEquipmentComponent)
	{
		WeaponEquipmentComponent->StartReload();
	}
}
void ASDSPlayerCharacter::HandleInteract(const FInputActionValue& Value)
{
	if (InteractionScannerComponent)
	{
		InteractionScannerComponent->TryInteract();
	}
}
void ASDSPlayerCharacter::HandleMelee(const FInputActionValue& Value)
{
	if (MeleeComponent)
	{
		MeleeComponent->TryPerformMelee();
	}
}

void ASDSPlayerCharacter::HandleSwitchWeapon(const FInputActionValue& Value)
{
	if (!WeaponEquipmentComponent)
	{
		return;
	}

	const float AxisValue = Value.Get<float>();
	if (AxisValue > 0.f)
	{
		WeaponEquipmentComponent->SwitchToSlot(SDSGameplayTags::Weapon_Slot_MainArm);
	}
	else if (AxisValue < 0.f)
	{
		WeaponEquipmentComponent->SwitchToSlot(SDSGameplayTags::Weapon_Slot_SideArm);
	}
}
void ASDSPlayerCharacter::HandleEquipItem(const FInputActionValue& Value)
{
	if (InventoryComponent)
	{
		InventoryComponent->CycleCurrentObject();
	}
}

void ASDSPlayerCharacter::HandleToggleCamera(const FInputActionValue& Value)
{
	if (FirstPersonCamera)
	{
		FirstPersonCamera->ToggleCameraPerspective();
	}
}
