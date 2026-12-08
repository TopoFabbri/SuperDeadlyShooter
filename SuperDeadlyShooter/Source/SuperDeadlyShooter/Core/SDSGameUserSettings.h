#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "SDSGameUserSettings.generated.h"

/**
 * Persistent user settings for SuperDeadlyShooter (Audio, Display, Controls).
 * Stored in GameUserSettings.ini via UPROPERTY(Config).
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	USDSGameUserSettings(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Settings")
	static USDSGameUserSettings* GetSDSGameUserSettings();

	// Audio
	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetMasterVolume() const { return MasterVolume; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetMasterVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetMusicVolume() const { return MusicVolume; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetMusicVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetSFXVolume() const { return SFXVolume; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetSFXVolume(float NewVolume);

	// Controls
	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	float GetMouseSensitivity() const { return MouseSensitivity; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetMouseSensitivity(float NewSensitivity);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	bool GetInvertY() const { return bInvertY; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetInvertY(bool bNewInvertY);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	float GetAimSensitivityMultiplier() const { return AimSensitivityMultiplier; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetAimSensitivityMultiplier(float NewMultiplier);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	bool GetToggleAim() const { return bToggleAim; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetToggleAim(bool bNewToggleAim);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	float GetTouchSensitivity() const { return TouchSensitivity; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetTouchSensitivity(float NewSensitivity);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	bool GetTouchAutoFire() const { return bTouchAutoFire; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetTouchAutoFire(bool bNewAutoFire);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	bool GetAimAssistEnabled() const { return bAimAssistEnabled; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetAimAssistEnabled(bool bNewAimAssistEnabled);

	UFUNCTION(BlueprintPure, Category = "Settings|Controls")
	float GetAimAssistStrength() const { return AimAssistStrength; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Controls")
	void SetAimAssistStrength(float NewStrength);

	// Application & Persistence
	UFUNCTION(BlueprintCallable, Category = "Settings|Audio", meta = (WorldContext = "WorldContextObject"))
	void ApplyAudioSettings(const UObject* WorldContextObject) const;

	UFUNCTION(BlueprintCallable, Category = "Settings", meta = (WorldContext = "WorldContextObject"))
	void ApplyAllSettings(const UObject* WorldContextObject);

	virtual void SetToDefaults() override;

	UPROPERTY(Config, BlueprintReadWrite, Category = "Display")
	bool bShowFPS = false;

protected:
	UPROPERTY(Config)
	float MasterVolume = 1.0f;

	UPROPERTY(Config)
	float MusicVolume = 1.0f;

	UPROPERTY(Config)
	float SFXVolume = 1.0f;

	UPROPERTY(Config)
	float MouseSensitivity = 1.0f;

	UPROPERTY(Config)
	bool bInvertY = false;

	UPROPERTY(Config)
	float AimSensitivityMultiplier = 0.6f;

	UPROPERTY(Config)
	bool bToggleAim = false;

	UPROPERTY(Config)
	float TouchSensitivity = 1.0f;

	UPROPERTY(Config)
	bool bTouchAutoFire = false;

	UPROPERTY(Config)
	bool bAimAssistEnabled = true;

	UPROPERTY(Config)
	float AimAssistStrength = 0.7f;
};
