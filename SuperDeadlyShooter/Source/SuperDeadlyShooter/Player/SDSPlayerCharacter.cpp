#include "Player/SDSPlayerCharacter.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/SDSCameraComponent.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Combat/SDSAimAssistComponent.h"
#include "Combat/SDSDamageHandlerComponent.h"
#include "Combat/SDSPlayerMeleeComponent.h"
#include "Core/SDSGameInstance.h"
#include "Core/SDSGameUserSettings.h"
#include "Core/SDSGameplayTags.h"
#include "Interaction/SDSInteractionScannerComponent.h"
#include "Inventory/SDSInventoryComponent.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"
#include "Weapons/SDSWeaponFlashlightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "SuperDeadlyShooter.h"
#include "UObject/ConstructorHelpers.h"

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
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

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

	ThirdPersonVisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ThirdPersonVisualRoot"));
	ThirdPersonVisualRoot->SetupAttachment(GetCapsuleComponent());

	FirstPersonWeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonWeaponMesh"));
	FirstPersonWeaponMesh->SetupAttachment(FirstPersonCamera);
	FirstPersonWeaponMesh->SetRelativeLocation(FVector(45.f, 20.f, -18.f));
	FirstPersonWeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonWeaponMesh->SetCastShadow(false);
	FirstPersonWeaponMesh->SetOnlyOwnerSee(true);

	ThirdPersonWeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonWeaponMesh"));
	ThirdPersonWeaponMesh->SetupAttachment(GetMesh() ? Cast<USceneComponent>(GetMesh()) : ThirdPersonVisualRoot.Get(), TEXT("hand_r"));
	ThirdPersonWeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> HeroMesh(TEXT("/Game/Art/Characters/SK_Hero_Bob.SK_Hero_Bob"));
	if (HeroMesh.Succeeded() && GetMesh())
	{
		GetMesh()->SetSkeletalMeshAsset(HeroMesh.Object);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
		GetMesh()->SetRelativeRotation(FRotator::ZeroRotator);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> SharedAnimBP(TEXT("/Game/Art/Characters/Animations/ABP_SDS_Character"));
	if (SharedAnimBP.Succeeded())
	{
		SharedAnimBPClass = SharedAnimBP.Class;
		if (GetMesh())
		{
			GetMesh()->SetAnimInstanceClass(SharedAnimBPClass);
		}
	}

	static ConstructorHelpers::FObjectFinder<UAnimMontage> FireRifleFinder(TEXT("/Game/Art/Characters/Animations/AM_Fire_Rifle.AM_Fire_Rifle"));
	if (FireRifleFinder.Succeeded()) { FireRifleMontage = FireRifleFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> FirePistolFinder(TEXT("/Game/Art/Characters/Animations/AM_Fire_Pistol.AM_Fire_Pistol"));
	if (FirePistolFinder.Succeeded()) { FirePistolMontage = FirePistolFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> MeleeFinder(TEXT("/Game/Art/Characters/Animations/AM_Melee.AM_Melee"));
	if (MeleeFinder.Succeeded()) { MeleeMontage = MeleeFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> HitReactFinder(TEXT("/Game/Art/Characters/Animations/AM_HitReact.AM_HitReact"));
	if (HitReactFinder.Succeeded()) { HitReactMontage = HitReactFinder.Object; }

	static ConstructorHelpers::FObjectFinder<UAnimMontage> DeathFinder(TEXT("/Game/Art/Characters/Animations/AM_Death.AM_Death"));
	if (DeathFinder.Succeeded()) { DeathMontage = DeathFinder.Object; }

	InteractionScannerComponent = CreateDefaultSubobject<USDSInteractionScannerComponent>(TEXT("InteractionScannerComponent"));

	WeaponEquipmentComponent = CreateDefaultSubobject<USDSWeaponEquipmentComponent>(TEXT("WeaponEquipmentComponent"));

	MeleeComponent = CreateDefaultSubobject<USDSPlayerMeleeComponent>(TEXT("MeleeComponent"));

	AimAssistComponent = CreateDefaultSubobject<USDSAimAssistComponent>(TEXT("AimAssistComponent"));

	InventoryComponent = CreateDefaultSubobject<USDSInventoryComponent>(TEXT("InventoryComponent"));

	WeaponFlashlightComponent = CreateDefaultSubobject<USDSWeaponFlashlightComponent>(TEXT("WeaponFlashlightComponent"));

	WeaponFlashlightSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("WeaponFlashlightSpotLight"));
	WeaponFlashlightSpotLight->SetupAttachment(FirstPersonWeaponMesh);
	WeaponFlashlightSpotLight->SetVisibility(false);
	WeaponFlashlightSpotLight->SetCastShadows(false);
	WeaponFlashlightSpotLight->SetAffectTranslucentLighting(false);
	WeaponFlashlightSpotLight->SetMobility(EComponentMobility::Movable);
}

void ASDSPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (USDSGameInstance* GI = Cast<USDSGameInstance>(GetGameInstance()))
	{
		const bool bHasSelectedArchetype = (GI->SelectedPlayerArchetype != nullptr);
		if (DefaultArchetype == nullptr || bHasSelectedArchetype)
		{
			if (USDSCharacterArchetypeDataAsset* Selected = GI->GetOrLoadSelectedArchetype())
			{
				ApplyArchetype(Selected);
			}
		}
	}

	if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		BaseWalkSpeed = MoveComp->MaxWalkSpeed;
	}

	if (FirstPersonWeaponMesh)
	{
		FirstPersonWeaponBaseLocation = FirstPersonWeaponMesh->GetRelativeLocation();
		FirstPersonWeaponBaseRotation = FirstPersonWeaponMesh->GetRelativeRotation();
	}

	EnsureDefaultInputAssets();
	EnsureProceduralThirdPersonVisuals();
	if (FirstPersonCamera)
	{
		FirstPersonCamera->OnCameraPerspectiveChanged.AddDynamic(this, &ASDSPlayerCharacter::HandleCameraPerspectiveChanged);
		FirstPersonCamera->ApplyCameraProfile();
		UpdateThirdPersonVisualVisibility(FirstPersonCamera->GetCurrentPerspective());
	}

	if (SharedAnimBPClass && GetMesh() && GetMesh()->GetAnimInstance() == nullptr)
	{
		GetMesh()->SetAnimInstanceClass(SharedAnimBPClass);
	}

	if (WeaponEquipmentComponent)
	{
		WeaponEquipmentComponent->OnWeaponFired.AddDynamic(this, &ASDSPlayerCharacter::HandleWeaponFired);
		WeaponEquipmentComponent->OnActiveWeaponChanged.AddDynamic(this, &ASDSPlayerCharacter::HandleActiveWeaponChanged);
		WeaponEquipmentComponent->OnReloadStateChanged.AddDynamic(this, &ASDSPlayerCharacter::HandleReloadStateChanged);
		UpdateWeaponVisuals(WeaponEquipmentComponent->GetActiveWeaponData());
	}
	if (MeleeComponent)
	{
		MeleeComponent->OnMeleeExecuted.AddDynamic(this, &ASDSPlayerCharacter::HandleMeleeExecuted);
	}
	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->OnDamageTaken.AddDynamic(this, &ASDSPlayerCharacter::HandlePlayerDamageTaken);
		DamageHandler->OnCharacterDied.AddDynamic(this, &ASDSPlayerCharacter::HandlePlayerDied);
	}
	if (WeaponFlashlightComponent)
	{
		WeaponFlashlightComponent->OnFlashlightStateChanged.AddDynamic(this, &ASDSPlayerCharacter::HandleFlashlightStateChanged);
	}
	UpdateWeaponFlashlightVisuals();
}

void ASDSPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (FirstPersonCamera)
	{
		FirstPersonCamera->OnCameraPerspectiveChanged.RemoveDynamic(this, &ASDSPlayerCharacter::HandleCameraPerspectiveChanged);
	}
	if (WeaponEquipmentComponent)
	{
		WeaponEquipmentComponent->OnWeaponFired.RemoveDynamic(this, &ASDSPlayerCharacter::HandleWeaponFired);
		WeaponEquipmentComponent->OnActiveWeaponChanged.RemoveDynamic(this, &ASDSPlayerCharacter::HandleActiveWeaponChanged);
		WeaponEquipmentComponent->OnReloadStateChanged.RemoveDynamic(this, &ASDSPlayerCharacter::HandleReloadStateChanged);
	}
	if (MeleeComponent)
	{
		MeleeComponent->OnMeleeExecuted.RemoveDynamic(this, &ASDSPlayerCharacter::HandleMeleeExecuted);
	}
	if (USDSDamageHandlerComponent* DamageHandler = GetDamageHandlerComponent())
	{
		DamageHandler->OnDamageTaken.RemoveDynamic(this, &ASDSPlayerCharacter::HandlePlayerDamageTaken);
		DamageHandler->OnCharacterDied.RemoveDynamic(this, &ASDSPlayerCharacter::HandlePlayerDied);
	}
	if (WeaponFlashlightComponent)
	{
		WeaponFlashlightComponent->OnFlashlightStateChanged.RemoveDynamic(this, &ASDSPlayerCharacter::HandleFlashlightStateChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void ASDSPlayerCharacter::EnsureDefaultInputAssets()
{
	if (!MoveAction) { MoveAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D); }
	if (!LookAction) { LookAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D); }
	if (!GamepadLookAction) { GamepadLookAction = SDSInputHelpers::MakeAction(this, TEXT("IA_GamepadLook"), EInputActionValueType::Axis2D); }
	if (!JumpAction) { JumpAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean); }
	if (!FireAction) { FireAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Fire"), EInputActionValueType::Boolean); }
	if (!ReloadAction) { ReloadAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Reload"), EInputActionValueType::Boolean); }
	if (!InteractAction) { InteractAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean); }
	if (!MeleeAction) { MeleeAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Melee"), EInputActionValueType::Boolean); }
	if (!SwitchWeaponAction) { SwitchWeaponAction = SDSInputHelpers::MakeAction(this, TEXT("IA_SwitchWeapon"), EInputActionValueType::Axis1D); }
	if (!CycleWeaponAction) { CycleWeaponAction = SDSInputHelpers::MakeAction(this, TEXT("IA_CycleWeapon"), EInputActionValueType::Boolean); }
	if (!EquipItemAction) { EquipItemAction = SDSInputHelpers::MakeAction(this, TEXT("IA_EquipItem"), EInputActionValueType::Boolean); }
	if (!ToggleCameraAction) { ToggleCameraAction = SDSInputHelpers::MakeAction(this, TEXT("IA_ToggleCamera"), EInputActionValueType::Boolean); }
	if (!SwapShoulderAction) { SwapShoulderAction = SDSInputHelpers::MakeAction(this, TEXT("IA_SwapShoulder"), EInputActionValueType::Boolean); }
	if (!AimAction) { AimAction = SDSInputHelpers::MakeAction(this, TEXT("IA_Aim"), EInputActionValueType::Boolean); }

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
		SDSInputHelpers::MapKey(DefaultMappingContext, SwapShoulderAction, EKeys::Tab);
		SDSInputHelpers::MapKey(DefaultMappingContext, AimAction, EKeys::RightMouseButton);

		// Gamepad Movement & Look
		SDSInputHelpers::MapKey(DefaultMappingContext, MoveAction, EKeys::Gamepad_Left2D);
		{
			FEnhancedActionKeyMapping& GamepadLookMapping = DefaultMappingContext->MapKey(GamepadLookAction, EKeys::Gamepad_Right2D);
			UInputModifierDeadZone* DeadZone = NewObject<UInputModifierDeadZone>(DefaultMappingContext);
			DeadZone->LowerThreshold = GamepadStickDeadzone;
			GamepadLookMapping.Modifiers.Add(DeadZone);

			UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(DefaultMappingContext);
			NegateY->bX = false;
			NegateY->bY = true;
			NegateY->bZ = false;
			GamepadLookMapping.Modifiers.Add(NegateY);
		}

		// Gamepad Actions
		SDSInputHelpers::MapKey(DefaultMappingContext, JumpAction, EKeys::Gamepad_FaceButton_Bottom);
		SDSInputHelpers::MapKey(DefaultMappingContext, FireAction, EKeys::Gamepad_RightTrigger);
		SDSInputHelpers::MapKey(DefaultMappingContext, AimAction, EKeys::Gamepad_LeftTrigger);
		SDSInputHelpers::MapKey(DefaultMappingContext, ReloadAction, EKeys::Gamepad_FaceButton_Left);
		SDSInputHelpers::MapKey(DefaultMappingContext, InteractAction, EKeys::Gamepad_FaceButton_Right);
		SDSInputHelpers::MapKey(DefaultMappingContext, MeleeAction, EKeys::Gamepad_RightThumbstick);
		SDSInputHelpers::MapKey(DefaultMappingContext, CycleWeaponAction, EKeys::Gamepad_FaceButton_Top);
		SDSInputHelpers::MapKey(DefaultMappingContext, EquipItemAction, EKeys::Gamepad_LeftShoulder);
		SDSInputHelpers::MapKey(DefaultMappingContext, ToggleCameraAction, EKeys::Gamepad_DPad_Left);
		SDSInputHelpers::MapKey(DefaultMappingContext, SwapShoulderAction, EKeys::Gamepad_RightShoulder);
	}
}

void ASDSPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		BaseWalkSpeed = MoveComp->MaxWalkSpeed;
	}

	if (FirstPersonWeaponMesh)
	{
		FirstPersonWeaponBaseLocation = FirstPersonWeaponMesh->GetRelativeLocation();
		FirstPersonWeaponBaseRotation = FirstPersonWeaponMesh->GetRelativeRotation();
	}

	EnsureDefaultInputAssets();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		SDS_LOG(Warning, TEXT("ASDSPlayerCharacter requires EnhancedInputComponent."));
		return;
	}

	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleMove);
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleLook);
	EnhancedInput->BindAction(GamepadLookAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleGamepadLook);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

	EnhancedInput->BindAction(FireAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleFireStarted);
	EnhancedInput->BindAction(FireAction, ETriggerEvent::Completed, this, &ASDSPlayerCharacter::HandleFireCompleted);
	EnhancedInput->BindAction(ReloadAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleReload);
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleInteract);
	EnhancedInput->BindAction(MeleeAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleMelee);
	EnhancedInput->BindAction(SwitchWeaponAction, ETriggerEvent::Triggered, this, &ASDSPlayerCharacter::HandleSwitchWeapon);
	EnhancedInput->BindAction(CycleWeaponAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::CycleWeaponSlot);
	EnhancedInput->BindAction(EquipItemAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleEquipItem);
	EnhancedInput->BindAction(ToggleCameraAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleToggleCamera);
	EnhancedInput->BindAction(SwapShoulderAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleSwapShoulder);
	EnhancedInput->BindAction(AimAction, ETriggerEvent::Started, this, &ASDSPlayerCharacter::HandleAimStarted);
	EnhancedInput->BindAction(AimAction, ETriggerEvent::Completed, this, &ASDSPlayerCharacter::HandleAimCompleted);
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

	if (AimAssistComponent)
	{
		AimAssistComponent->SetActiveInputDevice(ESDSAimInputDevice::MouseKeyboard);
	}

	float Sensitivity = FirstPersonCamera ? FirstPersonCamera->GetLookSensitivity() : 1.0f;
	float InvertYMultiplier = 1.0f;
	if (const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings())
	{
		Sensitivity *= Settings->GetMouseSensitivity();
		if (bIsAiming)
		{
			Sensitivity *= Settings->GetAimSensitivityMultiplier();
		}
		InvertYMultiplier = Settings->GetInvertY() ? -1.0f : 1.0f;
	}
	AddControllerYawInput(LookAxis.X * Sensitivity);
	AddControllerPitchInput(LookAxis.Y * Sensitivity * InvertYMultiplier);

	PendingLookSway.X = FMath::Clamp(LookAxis.X * Sensitivity, -3.0f, 3.0f);
	PendingLookSway.Y = FMath::Clamp(LookAxis.Y * Sensitivity * InvertYMultiplier, -3.0f, 3.0f);
}

void ASDSPlayerCharacter::HandleGamepadLook(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	if (!Controller || LookAxis.IsNearlyZero() || !GetWorld())
	{
		return;
	}

	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();
	float Scale = GamepadLookSensitivity * DeltaSeconds;
	if (AimAssistComponent)
	{
		AimAssistComponent->SetActiveInputDevice(ESDSAimInputDevice::Gamepad);
		Scale *= AimAssistComponent->GetFrictionMultiplier();
	}
	float InvertYMultiplier = 1.0f;
	if (const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings())
	{
		Scale *= Settings->GetMouseSensitivity();
		if (bIsAiming)
		{
			Scale *= Settings->GetAimSensitivityMultiplier();
		}
		InvertYMultiplier = Settings->GetInvertY() ? -1.0f : 1.0f;
	}
	AddControllerYawInput(LookAxis.X * Scale);
	AddControllerPitchInput(LookAxis.Y * Scale * InvertYMultiplier);

	if (AimAssistComponent)
	{
		const FRotator MagnetismDelta = AimAssistComponent->ComputeMagnetismDelta(DeltaSeconds, LookAxis);
		ApplyAimAssistRotationDelta(MagnetismDelta);
	}
}

void ASDSPlayerCharacter::AddTouchLookInput(const FVector2D& TouchDelta)
{
	if (!Controller || TouchDelta.IsNearlyZero())
	{
		return;
	}

	// Convert screen-space pixel delta into controller rotation degrees
	constexpr float TouchPixelsToDegrees = 0.14f;
	float Sensitivity = (FirstPersonCamera ? FirstPersonCamera->GetLookSensitivity() : 1.0f) * TouchPixelsToDegrees;
	if (AimAssistComponent)
	{
		AimAssistComponent->SetActiveInputDevice(ESDSAimInputDevice::Touch);
		Sensitivity *= AimAssistComponent->GetFrictionMultiplier();
	}
	float InvertYMultiplier = 1.0f;
	if (const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings())
	{
		Sensitivity *= Settings->GetTouchSensitivity();
		if (bIsAiming)
		{
			Sensitivity *= Settings->GetAimSensitivityMultiplier();
		}
		InvertYMultiplier = Settings->GetInvertY() ? -1.0f : 1.0f;
	}

	const float YawInput = TouchDelta.X * Sensitivity;
	const float PitchInput = TouchDelta.Y * Sensitivity * InvertYMultiplier;
	AddControllerYawInput(YawInput);
	AddControllerPitchInput(PitchInput);

	if (AimAssistComponent && GetWorld())
	{
		const FRotator MagnetismDelta = AimAssistComponent->ComputeMagnetismDelta(GetWorld()->GetDeltaSeconds(), TouchDelta);
		ApplyAimAssistRotationDelta(MagnetismDelta);
	}

	PendingLookSway.X = FMath::Clamp(YawInput, -3.0f, 3.0f);
	PendingLookSway.Y = FMath::Clamp(PitchInput, -3.0f, 3.0f);
}

void ASDSPlayerCharacter::SetSprinting(bool bNewSprinting)
{
	if (bIsSprinting == bNewSprinting)
	{
		return;
	}
	bIsSprinting = bNewSprinting;
	UpdateMovementSpeed();
}

void ASDSPlayerCharacter::CycleWeaponSlot()
{
	if (!WeaponEquipmentComponent)
	{
		return;
	}

	const FGameplayTag CurrentSlot = WeaponEquipmentComponent->GetActiveSlotTag();
	const FGameplayTag NextSlot = (CurrentSlot == SDSGameplayTags::Weapon_Slot_MainArm)
		? SDSGameplayTags::Weapon_Slot_SideArm
		: SDSGameplayTags::Weapon_Slot_MainArm;
	WeaponEquipmentComponent->SwitchToSlot(NextSlot);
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
	SetAiming(false);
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

void ASDSPlayerCharacter::HandleSwapShoulder(const FInputActionValue& Value)
{
	if (FirstPersonCamera)
	{
		FirstPersonCamera->SwapShoulder();
	}
}

void ASDSPlayerCharacter::HandleCameraPerspectiveChanged(ESDSCameraPerspective NewPerspective)
{
	UpdateThirdPersonVisualVisibility(NewPerspective);
	UpdateWeaponFlashlightVisuals();
}

void ASDSPlayerCharacter::HandleWeaponFired(USDSWeaponDataAsset* WeaponData, const FSDSWeaponFireResult& FireResult)
{
	if (ISDSDamageableInterface::Execute_IsDead(this))
	{
		return;
	}

	UAnimMontage* MontageToPlay = FireRifleMontage;
	if (WeaponData && WeaponData->SlotTag == SDSGameplayTags::Weapon_Slot_SideArm && FirePistolMontage)
	{
		MontageToPlay = FirePistolMontage;
	}

	if (MontageToPlay)
	{
		PlayAnimMontage(MontageToPlay);
	}

	const float RecoilScale = bIsAiming ? (WeaponData ? WeaponData->ADSRecoilMultiplier : 0.55f) : 1.0f;
	CurrentRecoilKickBack = FMath::Min(CurrentRecoilKickBack + WeaponRecoilKickBack * RecoilScale, WeaponRecoilKickBack * 1.75f);
	CurrentRecoilPitchUp = FMath::Min(CurrentRecoilPitchUp + WeaponRecoilPitchUp * RecoilScale, WeaponRecoilPitchUp * 1.75f);

	const float CameraScale = RecoilScale;
	AddControllerPitchInput(-CameraRecoilPitch * CameraScale);
	AddControllerYawInput(FMath::FRandRange(-CameraRecoilYawJitter, CameraRecoilYawJitter) * CameraScale);
}

void ASDSPlayerCharacter::HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData)
{
	if (!NewWeaponData)
	{
		SetAiming(false);
	}
	else
	{
		EquipRaiseAlpha = 1.0f;
	}
	UpdateWeaponVisuals(NewWeaponData);
	UpdateWeaponFlashlightVisuals();
}

void ASDSPlayerCharacter::HandleMeleeExecuted(bool bHitTarget, float DamageDealt)
{
	if (MeleeMontage && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		PlayAnimMontage(MeleeMontage);
	}
}

void ASDSPlayerCharacter::HandlePlayerDamageTaken(AActor* Victim, float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor)
{
	if (HitReactMontage && !ISDSDamageableInterface::Execute_IsDead(this))
	{
		PlayAnimMontage(HitReactMontage);
	}
}

void ASDSPlayerCharacter::HandlePlayerDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	SetAiming(false);
	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}
}

void ASDSPlayerCharacter::HandleFlashlightStateChanged(bool bIsOn)
{
	UpdateWeaponFlashlightVisuals();
}

void ASDSPlayerCharacter::UpdateWeaponFlashlightVisuals()
{
	if (!WeaponFlashlightSpotLight)
	{
		return;
	}

	const bool bShowThirdPerson = (FirstPersonCamera && FirstPersonCamera->GetCurrentPerspective() == ESDSCameraPerspective::ThirdPerson);
	UStaticMeshComponent* TargetMesh = bShowThirdPerson ? ThirdPersonWeaponMesh.Get() : FirstPersonWeaponMesh.Get();
	if (TargetMesh && WeaponFlashlightSpotLight->GetAttachParent() != TargetMesh)
	{
		WeaponFlashlightSpotLight->AttachToComponent(TargetMesh, FAttachmentTransformRules::KeepRelativeTransform);
	}

	if (const USDSWeaponDataAsset* ActiveWeapon = WeaponEquipmentComponent ? WeaponEquipmentComponent->GetActiveWeaponData() : nullptr)
	{
		const FSDSWeaponFlashlightConfig& Config = ActiveWeapon->FlashlightConfig;
		WeaponFlashlightSpotLight->SetRelativeLocation(Config.LocalOffset);
		WeaponFlashlightSpotLight->SetRelativeRotation(FRotator::ZeroRotator);
		WeaponFlashlightSpotLight->SetIntensity(Config.Intensity);
		WeaponFlashlightSpotLight->SetAttenuationRadius(Config.AttenuationRadius);
		WeaponFlashlightSpotLight->SetInnerConeAngle(Config.InnerConeAngle);
		WeaponFlashlightSpotLight->SetOuterConeAngle(Config.OuterConeAngle);
		WeaponFlashlightSpotLight->SetLightColor(Config.LightColor);
	}

	const bool bShouldBeVisible = (WeaponFlashlightComponent && WeaponFlashlightComponent->IsFlashlightOn());
	WeaponFlashlightSpotLight->SetVisibility(bShouldBeVisible);
}

void ASDSPlayerCharacter::HandleReloadStateChanged(bool bIsReloading, float ReloadDuration)
{
	bIsReloadingVisual = bIsReloading;
	ReloadVisualElapsed = 0.0f;
	ReloadVisualDuration = FMath::Max(ReloadDuration, 0.1f);

	if (bIsReloading)
	{
		SetAiming(false);
		if (ReloadMontage)
		{
			const float MontageLength = ReloadMontage->GetPlayLength();
			const float PlayRate = (MontageLength > 0.0f) ? (MontageLength / ReloadVisualDuration) : 1.0f;
			PlayAnimMontage(ReloadMontage, PlayRate);
		}
	}
	else if (ReloadMontage)
	{
		StopAnimMontage(ReloadMontage);
	}
}

void ASDSPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (AimAssistComponent && Controller)
	{
		const FRotator SnapDelta = AimAssistComponent->ConsumeADSSnapDelta(DeltaTime);
		ApplyAimAssistRotationDelta(SnapDelta);
	}

	UpdateTouchAutoFire(DeltaTime);

	ADSBlendAlpha = FMath::FInterpTo(ADSBlendAlpha, bIsAiming ? 1.0f : 0.0f, DeltaTime, 12.0f);
	CurrentRecoilKickBack = FMath::FInterpTo(CurrentRecoilKickBack, 0.0f, DeltaTime, WeaponRecoilRecoverySpeed);
	CurrentRecoilPitchUp = FMath::FInterpTo(CurrentRecoilPitchUp, 0.0f, DeltaTime, WeaponRecoilRecoverySpeed);
	EquipRaiseAlpha = FMath::FInterpTo(EquipRaiseAlpha, 0.0f, DeltaTime, 8.0f);

	float ReloadAlpha = 0.0f;
	if (bIsReloadingVisual)
	{
		ReloadVisualElapsed += DeltaTime;
		const float NormalizedReload = FMath::Clamp(ReloadVisualElapsed / ReloadVisualDuration, 0.0f, 1.0f);
		ReloadAlpha = FMath::Sin(PI * NormalizedReload);
	}

	float BobY = 0.0f;
	float BobZ = 0.0f;
	if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const float HorizontalSpeed = GetVelocity().Size2D();
		if (HorizontalSpeed > 10.0f && !MoveComp->IsFalling())
		{
			const float SpeedAlpha = FMath::Clamp(HorizontalSpeed / FMath::Max(BaseWalkSpeed, 1.0f), 0.0f, 1.0f);
			const float ADSBobScale = FMath::Lerp(1.0f, 0.35f, ADSBlendAlpha);
			WalkBobTime += DeltaTime * WalkBobFrequency * SpeedAlpha;
			BobY = FMath::Cos(WalkBobTime) * WalkBobAmplitude * 0.6f * SpeedAlpha * ADSBobScale;
			BobZ = FMath::Sin(WalkBobTime * 2.0f) * WalkBobAmplitude * SpeedAlpha * ADSBobScale;
		}
		else
		{
			WalkBobTime = 0.0f;
		}
	}

	CurrentWeaponSway = FMath::Vector2DInterpTo(CurrentWeaponSway, PendingLookSway, DeltaTime, WeaponSwaySpeed);
	PendingLookSway = FMath::Vector2DInterpTo(PendingLookSway, FVector2D::ZeroVector, DeltaTime, WeaponSwaySpeed * 1.5f);
	const float SwayScale = WeaponSwayAmount * FMath::Lerp(1.0f, 0.4f, ADSBlendAlpha);

	if (FirstPersonWeaponMesh)
	{
		const FVector ADSOffset = FirstPersonADSLocationOffset * ADSBlendAlpha;
		const FVector RecoilOffset(-CurrentRecoilKickBack, 0.0f, 0.0f);
		const FVector ReloadOffset(0.0f, 0.0f, -18.0f * ReloadAlpha);
		const FVector EquipOffset(0.0f, 0.0f, -14.0f * EquipRaiseAlpha);
		const FVector MotionOffset(0.0f, BobY - CurrentWeaponSway.X * SwayScale * 0.5f, BobZ - CurrentWeaponSway.Y * SwayScale * 0.5f);

		FirstPersonWeaponMesh->SetRelativeLocation(
			FirstPersonWeaponBaseLocation + ADSOffset + RecoilOffset + ReloadOffset + EquipOffset + MotionOffset);

		const FRotator SwayRot(-CurrentWeaponSway.Y * SwayScale, -CurrentWeaponSway.X * SwayScale, 0.0f);
		const FRotator ActionRot(
			CurrentRecoilPitchUp - (28.0f * ReloadAlpha) - (18.0f * EquipRaiseAlpha),
			0.0f,
			22.0f * ReloadAlpha);

		FirstPersonWeaponMesh->SetRelativeRotation(FirstPersonWeaponBaseRotation + SwayRot + ActionRot);
	}
}

void ASDSPlayerCharacter::HandleAimStarted(const FInputActionValue& Value)
{
	const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	const bool bToggleAim = Settings ? Settings->GetToggleAim() : false;
	SetAiming(bToggleAim ? !bIsAiming : true);
}

void ASDSPlayerCharacter::HandleAimCompleted(const FInputActionValue& Value)
{
	const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	const bool bToggleAim = Settings ? Settings->GetToggleAim() : false;
	if (!bToggleAim)
	{
		SetAiming(false);
	}
}

void ASDSPlayerCharacter::SetAiming(bool bNewAiming)
{
	const USDSWeaponDataAsset* ActiveWeapon = WeaponEquipmentComponent ? WeaponEquipmentComponent->GetActiveWeaponData() : nullptr;

	if (bNewAiming)
	{
		const bool bDead = Implements<USDSDamageableInterface>() && ISDSDamageableInterface::Execute_IsDead(this);
		const bool bReloading = WeaponEquipmentComponent && WeaponEquipmentComponent->IsReloading();
		if (bDead || bReloading || !ActiveWeapon)
		{
			bNewAiming = false;
		}
	}

	if (bIsAiming == bNewAiming)
	{
		return;
	}

	bIsAiming = bNewAiming;

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (bIsAiming)
		{
			ASC->AddLooseGameplayTag(SDSGameplayTags::State_Aiming);
		}
		else
		{
			ASC->RemoveLooseGameplayTag(SDSGameplayTags::State_Aiming);
		}
	}

	if (FirstPersonCamera)
	{
		FirstPersonCamera->SetAiming(bIsAiming, ActiveWeapon ? ActiveWeapon->ADSFOVOverride : 0.0f);
	}

	UpdateMovementSpeed();

	if (AimAssistComponent)
	{
		AimAssistComponent->OnAimStateChanged(bIsAiming);
	}

	OnAimStateChanged.Broadcast(bIsAiming);
}

void ASDSPlayerCharacter::UpdateMovementSpeed()
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const USDSWeaponDataAsset* ActiveWeapon = WeaponEquipmentComponent ? WeaponEquipmentComponent->GetActiveWeaponData() : nullptr;
		float SpeedMultiplier = 1.0f;
		if (bIsAiming && ActiveWeapon)
		{
			SpeedMultiplier = ActiveWeapon->ADSMovementSpeedMultiplier;
		}
		else if (bIsSprinting)
		{
			SpeedMultiplier = SprintSpeedMultiplier;
		}
		MoveComp->MaxWalkSpeed = BaseWalkSpeed * SpeedMultiplier;
	}
}

void ASDSPlayerCharacter::UpdateTouchAutoFire(float DeltaTime)
{
	const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	const bool bAutoFireEnabled = Settings && Settings->GetTouchAutoFire();
	const bool bDead = Implements<USDSDamageableInterface>() && ISDSDamageableInterface::Execute_IsDead(this);

	if (!bAutoFireEnabled || bDead || !WeaponEquipmentComponent || !Controller)
	{
		if (bIsAutoFiring)
		{
			bIsAutoFiring = false;
			if (WeaponEquipmentComponent)
			{
				WeaponEquipmentComponent->StopFire();
			}
		}
		return;
	}

	AutoFireTraceElapsed += DeltaTime;
	if (AutoFireTraceElapsed < 0.1f)
	{
		return;
	}
	AutoFireTraceElapsed = 0.0f;

	FVector ViewLoc;
	FRotator ViewRot;
	Controller->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector TraceEnd = ViewLoc + ViewRot.Vector() * 6000.0f;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SDSTouchAutoFire), false, this);
	bool bHasEnemyTarget = false;
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, TraceEnd, ECC_Visibility, Params))
	{
		if (const ASDSBaseCharacter* HitChar = Cast<ASDSBaseCharacter>(Hit.GetActor()))
		{
			if (HitChar != this && !ISDSDamageableInterface::Execute_IsDead(HitChar))
			{
				bHasEnemyTarget = true;
			}
		}
	}

	if (bHasEnemyTarget && !bIsAutoFiring)
	{
		bIsAutoFiring = true;
		WeaponEquipmentComponent->StartFire();
	}
	else if (!bHasEnemyTarget && bIsAutoFiring)
	{
		bIsAutoFiring = false;
		WeaponEquipmentComponent->StopFire();
	}
}

void ASDSPlayerCharacter::EnsureProceduralThirdPersonVisuals()
{
	if (!ThirdPersonVisualRoot)
	{
		return;
	}

	if (GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr)
	{
		return;
	}

	if (ThirdPersonVisualRoot->GetNumChildrenComponents() > 0)
	{
		return;
	}

	UStaticMesh* CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	if (CylinderMesh)
	{
		UStaticMeshComponent* Torso = NewObject<UStaticMeshComponent>(this, TEXT("ProceduralTorso"));
		Torso->SetupAttachment(ThirdPersonVisualRoot);
		Torso->SetStaticMesh(CylinderMesh);
		Torso->SetRelativeLocation(FVector(0.f, 0.f, -15.f));
		Torso->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.1f));
		Torso->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Torso->RegisterComponent();
	}

	if (SphereMesh)
	{
		UStaticMeshComponent* Head = NewObject<UStaticMeshComponent>(this, TEXT("ProceduralHead"));
		Head->SetupAttachment(ThirdPersonVisualRoot);
		Head->SetStaticMesh(SphereMesh);
		Head->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
		Head->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.32f));
		Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Head->RegisterComponent();
	}
}

void ASDSPlayerCharacter::UpdateThirdPersonVisualVisibility(ESDSCameraPerspective Perspective)
{
	const bool bShowThirdPerson = (Perspective == ESDSCameraPerspective::ThirdPerson);

	if (GetMesh())
	{
		GetMesh()->SetOwnerNoSee(!bShowThirdPerson);
	}

	if (ThirdPersonVisualRoot)
	{
		ThirdPersonVisualRoot->SetVisibility(bShowThirdPerson, true);
	}

	if (FirstPersonWeaponMesh)
	{
		FirstPersonWeaponMesh->SetVisibility(!bShowThirdPerson);
	}

	if (ThirdPersonWeaponMesh)
	{
		ThirdPersonWeaponMesh->SetOwnerNoSee(!bShowThirdPerson);
		ThirdPersonWeaponMesh->SetVisibility(bShowThirdPerson);
	}
}

void ASDSPlayerCharacter::UpdateWeaponVisuals(USDSWeaponDataAsset* WeaponData)
{
	UStaticMesh* MeshAsset = WeaponData ? WeaponData->WeaponMesh.Get() : nullptr;

	if (FirstPersonWeaponMesh)
	{
		FirstPersonWeaponMesh->SetStaticMesh(MeshAsset);
	}

	if (ThirdPersonWeaponMesh)
	{
		if (GetMesh() && GetMesh()->DoesSocketExist(TEXT("hand_r")))
		{
			ThirdPersonWeaponMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
		}
		else if (ThirdPersonVisualRoot)
		{
			ThirdPersonWeaponMesh->AttachToComponent(ThirdPersonVisualRoot, FAttachmentTransformRules::KeepRelativeTransform);
			ThirdPersonWeaponMesh->SetRelativeLocation(FVector(35.f, 20.f, 25.f));
		}
		ThirdPersonWeaponMesh->SetStaticMesh(MeshAsset);
	}
}

void ASDSPlayerCharacter::ApplyAimAssistRotationDelta(const FRotator& Delta)
{
	if (!Controller || Delta.IsNearlyZero())
	{
		return;
	}

	FRotator ControlRot = Controller->GetControlRotation();
	ControlRot.Yaw = FRotator::NormalizeAxis(ControlRot.Yaw + Delta.Yaw);
	ControlRot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(ControlRot.Pitch + Delta.Pitch), -89.0f, 89.0f);
	Controller->SetControlRotation(ControlRot);
}
