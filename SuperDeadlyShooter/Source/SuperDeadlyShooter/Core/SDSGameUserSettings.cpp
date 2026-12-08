#include "Core/SDSGameUserSettings.h"

#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

USDSGameUserSettings::USDSGameUserSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

USDSGameUserSettings* USDSGameUserSettings::GetSDSGameUserSettings()
{
	return GEngine ? Cast<USDSGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void USDSGameUserSettings::SetMasterVolume(float NewVolume)
{
	MasterVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
}

void USDSGameUserSettings::SetMusicVolume(float NewVolume)
{
	MusicVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
}

void USDSGameUserSettings::SetSFXVolume(float NewVolume)
{
	SFXVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
}

void USDSGameUserSettings::SetMouseSensitivity(float NewSensitivity)
{
	MouseSensitivity = FMath::Clamp(NewSensitivity, 0.1f, 3.0f);
}

void USDSGameUserSettings::SetInvertY(bool bNewInvertY)
{
	bInvertY = bNewInvertY;
}

void USDSGameUserSettings::SetAimSensitivityMultiplier(float NewMultiplier)
{
	AimSensitivityMultiplier = FMath::Clamp(NewMultiplier, 0.1f, 2.0f);
}

void USDSGameUserSettings::SetToggleAim(bool bNewToggleAim)
{
	bToggleAim = bNewToggleAim;
}

void USDSGameUserSettings::SetTouchSensitivity(float NewSensitivity)
{
	TouchSensitivity = FMath::Clamp(NewSensitivity, 0.2f, 3.0f);
}

void USDSGameUserSettings::SetTouchAutoFire(bool bNewAutoFire)
{
	bTouchAutoFire = bNewAutoFire;
}

void USDSGameUserSettings::SetAimAssistEnabled(bool bNewAimAssistEnabled)
{
	bAimAssistEnabled = bNewAimAssistEnabled;
}

void USDSGameUserSettings::SetAimAssistStrength(float NewStrength)
{
	AimAssistStrength = FMath::Clamp(NewStrength, 0.0f, 1.0f);
}

void USDSGameUserSettings::ApplyAudioSettings(const UObject* WorldContextObject) const
{
	if (!GEngine || !WorldContextObject)
	{
		return;
	}

	if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull))
	{
		if (FAudioDeviceHandle AudioDevice = World->GetAudioDevice())
		{
			AudioDevice->SetTransientPrimaryVolume(MasterVolume);
		}

		USoundMix* AudioMix = LoadObject<USoundMix>(nullptr, TEXT("/Game/Audio/SM_SDS_AudioSettings.SM_SDS_AudioSettings"));
		USoundClass* MusicClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/SC_SDS_Music.SC_SDS_Music"));
		USoundClass* SFXClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/SC_SDS_SFX.SC_SDS_SFX"));
		if (AudioMix)
		{
			if (MusicClass)
			{
				UGameplayStatics::SetSoundMixClassOverride(World, AudioMix, MusicClass, MusicVolume, 1.0f, 0.0f, true);
			}
			if (SFXClass)
			{
				UGameplayStatics::SetSoundMixClassOverride(World, AudioMix, SFXClass, SFXVolume, 1.0f, 0.0f, true);
			}
			UGameplayStatics::PushSoundMixModifier(World, AudioMix);
		}
	}
}

void USDSGameUserSettings::ApplyAllSettings(const UObject* WorldContextObject)
{
	ApplySettings(false);
	SaveSettings();
	ApplyAudioSettings(WorldContextObject);
}

void USDSGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	MasterVolume = 1.0f;
	MusicVolume = 1.0f;
	SFXVolume = 1.0f;
	MouseSensitivity = 1.0f;
	bInvertY = false;
	AimSensitivityMultiplier = 0.6f;
	bToggleAim = false;
	TouchSensitivity = 1.0f;
	bTouchAutoFire = false;
	bAimAssistEnabled = true;
	AimAssistStrength = 0.7f;
	bShowFPS = false;
}
