#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SDSTouchControlsWidget.generated.h"

class ASDSPlayerCharacter;
class UBorder;
class UButton;
class UCanvasPanel;
class USafeZone;
class USDSInteractionScannerComponent;
class UTextBlock;

/**
 * Mobile touch controls overlay (left virtual joystick + sprint, right-half drag look,
 * and safe-area action buttons). Built procedurally in C++ to avoid extra WBP assets.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSTouchControlsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static bool ShouldShowTouchControls();

	UFUNCTION(BlueprintCallable, Category = "Input|Touch")
	void BindToPlayer(ASDSPlayerCharacter* InPlayer);

	UFUNCTION(BlueprintCallable, Category = "Input|Touch")
	void ResetTouchState();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;

private:
	UButton* CreateTouchButton(UCanvasPanel* ParentCanvas, const FName& Name, const FString& Label,
		const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position, const FVector2D& Size,
		const FLinearColor& BgColor = FLinearColor(0.08f, 0.09f, 0.11f, 0.65f));

	void UpdateJoystickVisuals();
	void ResetJoystick();
	void NotifyTouchActivity();

	UFUNCTION()
	void HandleFirePressed();
	UFUNCTION()
	void HandleFireReleased();
	UFUNCTION()
	void HandleADSPressed();
	UFUNCTION()
	void HandleADSReleased();
	UFUNCTION()
	void HandleJumpPressed();
	UFUNCTION()
	void HandleJumpReleased();
	UFUNCTION()
	void HandleReloadClicked();
	UFUNCTION()
	void HandleMeleeClicked();
	UFUNCTION()
	void HandleInteractClicked();
	UFUNCTION()
	void HandleWeaponSwitchClicked();
	UFUNCTION()
	void HandleCameraToggleClicked();
	UFUNCTION()
	void HandlePauseClicked();

	UFUNCTION()
	void HandleFocusedInteractableChanged(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt);

	UPROPERTY()
	TObjectPtr<USafeZone> RootSafeZone;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY()
	TObjectPtr<UBorder> JoystickBase;

	UPROPERTY()
	TObjectPtr<UBorder> JoystickThumb;

	UPROPERTY()
	TObjectPtr<UTextBlock> SprintIndicatorText;

	UPROPERTY()
	TObjectPtr<UButton> FireButton;

	UPROPERTY()
	TObjectPtr<UButton> ADSButton;

	UPROPERTY()
	TObjectPtr<UButton> JumpButton;

	UPROPERTY()
	TObjectPtr<UButton> ReloadButton;

	UPROPERTY()
	TObjectPtr<UButton> MeleeButton;

	UPROPERTY()
	TObjectPtr<UButton> InteractButton;

	UPROPERTY()
	TObjectPtr<UButton> WeaponSwitchButton;

	UPROPERTY()
	TObjectPtr<UButton> CameraToggleButton;

	UPROPERTY()
	TObjectPtr<UButton> PauseButton;

	TWeakObjectPtr<ASDSPlayerCharacter> BoundPlayer;
	TWeakObjectPtr<USDSInteractionScannerComponent> BoundScanner;

	int32 MovePointerIndex = INDEX_NONE;
	int32 LookPointerIndex = INDEX_NONE;
	FVector2D JoystickOriginLocal = FVector2D::ZeroVector;
	FVector2D CurrentMoveAxis = FVector2D::ZeroVector;
	FVector2D LastLookPosLocal = FVector2D::ZeroVector;

	static constexpr float JoystickMaxRadius = 70.0f;
	static constexpr float SprintThreshold = 0.85f;
	static constexpr float TouchFadeDelaySeconds = 2.0f;
	static constexpr float TouchFadeInterpSpeed = 6.0f;

	float TimeSinceLastTouchInput = 0.0f;
	float CurrentTouchOpacity = 1.0f;
};
