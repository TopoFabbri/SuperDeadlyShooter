#pragma once

#include "CoreMinimal.h"
#include "Camera/SDSCameraProfileDataAsset.h"
#include "Character/SDSBaseCharacter.h"
#include "InputActionValue.h"
#include "SDSPlayerCharacter.generated.h"

class UAnimInstance;
class UAnimMontage;
class UInputAction;
class UInputMappingContext;
class USDSAimAssistComponent;
class USDSCameraComponent;
class USDSInteractionScannerComponent;
class USDSInventoryComponent;
class USDSPlayerMeleeComponent;
class USDSWeaponDataAsset;
class USDSWeaponEquipmentComponent;
class USDSWeaponFlashlightComponent;
class USpotLightComponent;
class USpringArmComponent;
struct FSDSWeaponFireResult;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSDSAimStateChanged, bool, bIsAiming);

/**
 * Playable protagonist ("Bob") for SuperDeadlyShooter.
 * Auto-constructs Enhanced Input assets at runtime if none are assigned,
 * and exposes virtual input hook handlers for Sessions 05-20.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSPlayerCharacter : public ASDSBaseCharacter
{
	GENERATED_BODY()

public:
	ASDSPlayerCharacter();

	/** Ensures DefaultMappingContext and all InputActions exist (creates transient defaults if null). */
	void EnsureDefaultInputAssets();

	UFUNCTION(BlueprintPure, Category = "Input")
	UInputMappingContext* GetDefaultMappingContext() const { return DefaultMappingContext; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	USDSCameraComponent* GetSDSCameraComponent() const { return FirstPersonCamera; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	UFUNCTION(BlueprintPure, Category = "Combat|Weapon")
	USDSWeaponEquipmentComponent* GetWeaponEquipmentComponent() const { return WeaponEquipmentComponent; }

	UFUNCTION(BlueprintPure, Category = "Interaction")
	USDSInteractionScannerComponent* GetInteractionScannerComponent() const { return InteractionScannerComponent; }

	UFUNCTION(BlueprintPure, Category = "Combat|Melee")
	USDSPlayerMeleeComponent* GetMeleeComponent() const { return MeleeComponent; }

	UFUNCTION(BlueprintPure, Category = "Inventory")
	USDSInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

	UFUNCTION(BlueprintCallable, Category = "Combat|Aiming")
	void SetAiming(bool bNewAiming);

	UFUNCTION(BlueprintPure, Category = "Combat|Aiming")
	bool IsAiming() const { return bIsAiming; }

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void SetSprinting(bool bNewSprinting);

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSprinting() const { return bIsSprinting; }

	UFUNCTION(BlueprintCallable, Category = "Input|Touch")
	void AddTouchLookInput(const FVector2D& TouchDelta);

	UFUNCTION(BlueprintCallable, Category = "Combat|Weapon")
	void CycleWeaponSlot();

	UPROPERTY(BlueprintAssignable, Category = "Combat|Aiming")
	FOnSDSAimStateChanged OnAimStateChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USDSCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<USceneComponent> ThirdPersonVisualRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Weapon")
	TObjectPtr<UStaticMeshComponent> FirstPersonWeaponMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Weapon")
	TObjectPtr<UStaticMeshComponent> ThirdPersonWeaponMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Weapon")
	TObjectPtr<USDSWeaponEquipmentComponent> WeaponEquipmentComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Weapon")
	TObjectPtr<USDSWeaponFlashlightComponent> WeaponFlashlightComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Weapon")
	TObjectPtr<USpotLightComponent> WeaponFlashlightSpotLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<USDSInteractionScannerComponent> InteractionScannerComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Melee")
	TObjectPtr<USDSPlayerMeleeComponent> MeleeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USDSAimAssistComponent> AimAssistComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<USDSInventoryComponent> InventoryComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> GamepadLookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Input|Gamepad")
	float GamepadLookSensitivity = 120.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Input|Gamepad")
	float GamepadStickDeadzone = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	// Extensibility input hooks for Sessions 05-20
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> MeleeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> SwitchWeaponAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> CycleWeaponAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> EquipItemAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> ToggleCameraAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> SwapShoulderAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Hooks")
	TObjectPtr<UInputAction> AimAction;

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleGamepadLook(const FInputActionValue& Value);

	// Virtual hooks for future sessions
	virtual void HandleFireStarted(const FInputActionValue& Value);
	virtual void HandleFireCompleted(const FInputActionValue& Value);
	virtual void HandleReload(const FInputActionValue& Value);
	virtual void HandleInteract(const FInputActionValue& Value);
	virtual void HandleMelee(const FInputActionValue& Value);
	virtual void HandleSwitchWeapon(const FInputActionValue& Value);
	virtual void HandleEquipItem(const FInputActionValue& Value);
	virtual void HandleToggleCamera(const FInputActionValue& Value);
	virtual void HandleSwapShoulder(const FInputActionValue& Value);
	virtual void HandleAimStarted(const FInputActionValue& Value);
	virtual void HandleAimCompleted(const FInputActionValue& Value);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> SharedAnimBPClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> FireRifleMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> FirePistolMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> MeleeMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> DeathMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> ReloadMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel")
	FVector FirstPersonADSLocationOffset = FVector(-6.0f, -14.0f, 4.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float WeaponRecoilKickBack = 6.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float WeaponRecoilPitchUp = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float WeaponRecoilRecoverySpeed = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraRecoilPitch = 0.85f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float CameraRecoilYawJitter = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "1.0", ClampMax = "25.0"))
	float WalkBobFrequency = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WalkBobAmplitude = 1.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSwayAmount = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float WeaponSwaySpeed = 10.0f;

	UFUNCTION()
	void HandleCameraPerspectiveChanged(ESDSCameraPerspective NewPerspective);

	UFUNCTION()
	void HandleWeaponFired(USDSWeaponDataAsset* WeaponData, const FSDSWeaponFireResult& FireResult);

	UFUNCTION()
	void HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData);

	UFUNCTION()
	void HandleReloadStateChanged(bool bIsReloading, float ReloadDuration);

	UFUNCTION()
	void HandleMeleeExecuted(bool bHitTarget, float DamageDealt);

	UFUNCTION()
	void HandlePlayerDamageTaken(AActor* Victim, float DamageAmount, FGameplayTag DamageTypeTag, AActor* InstigatorActor);

	UFUNCTION()
	void HandlePlayerDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag);

	UFUNCTION()
	void HandleFlashlightStateChanged(bool bIsOn);

private:
	void EnsureProceduralThirdPersonVisuals();
	void UpdateThirdPersonVisualVisibility(ESDSCameraPerspective Perspective);
	void UpdateWeaponVisuals(USDSWeaponDataAsset* WeaponData);
	void UpdateWeaponFlashlightVisuals();
	void UpdateMovementSpeed();
	void UpdateTouchAutoFire(float DeltaTime);
	void ApplyAimAssistRotationDelta(const FRotator& Delta);

	bool bIsAiming = false;
	bool bIsSprinting = false;
	bool bIsAutoFiring = false;
	float AutoFireTraceElapsed = 0.0f;
	float BaseWalkSpeed = 600.0f;
	static constexpr float SprintSpeedMultiplier = 1.35f;

	FVector FirstPersonWeaponBaseLocation = FVector(45.f, 20.f, -18.f);
	FRotator FirstPersonWeaponBaseRotation = FRotator::ZeroRotator;
	float ADSBlendAlpha = 0.0f;
	float CurrentRecoilKickBack = 0.0f;
	float CurrentRecoilPitchUp = 0.0f;
	float EquipRaiseAlpha = 0.0f;
	bool bIsReloadingVisual = false;
	float ReloadVisualElapsed = 0.0f;
	float ReloadVisualDuration = 1.0f;
	float WalkBobTime = 0.0f;
	FVector2D PendingLookSway = FVector2D::ZeroVector;
	FVector2D CurrentWeaponSway = FVector2D::ZeroVector;
};
