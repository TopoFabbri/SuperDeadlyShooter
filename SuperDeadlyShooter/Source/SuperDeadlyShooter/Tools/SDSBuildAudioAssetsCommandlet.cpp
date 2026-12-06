// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSBuildAudioAssetsCommandlet.h"

#include "Pickups/SDSPickupDataAsset.h"
#include "SuperDeadlyShooter.h"
#include "Weapons/SDSWeaponDataAsset.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Factories/SoundFactory.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundCue.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundNodeModulator.h"
#include "Sound/SoundNodeWavePlayer.h"
#include "Sound/SoundWave.h"
#include "Tools/SDSCommandletAssetUtils.h"
#include "UObject/SavePackage.h"
#endif

USDSBuildAudioAssetsCommandlet::USDSBuildAudioAssetsCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
	ShowErrorCount = true;
}

#if WITH_EDITOR
namespace SDSAudioGen
{
	constexpr int32 SampleRate = 44100;

	using SDSCommandletAssetUtils::SaveAssetPackage;

	float ExpDecay(float t, float Tau)
	{
		return FMath::Exp(-t / FMath::Max(0.0001f, Tau));
	}

	void ApplyLowPass(TArray<float>& Samples, float Alpha)
	{
		float Y = 0.0f;
		for (float& X : Samples)
		{
			Y = Y + Alpha * (X - Y);
			X = Y;
		}
	}

	void WriteWavFile(const FString& FilePath, const TArray<float>& Samples, float Peak = 0.85f)
	{
		float MaxAbs = 0.0f;
		for (float S : Samples)
		{
			MaxAbs = FMath::Max(MaxAbs, FMath::Abs(S));
		}
		const float Scale = (MaxAbs > KINDA_SMALL_NUMBER) ? (Peak / MaxAbs) : 1.0f;

		const uint32 NumSamples = static_cast<uint32>(Samples.Num());
		const uint32 DataSize = NumSamples * 2;
		const uint32 RiffSize = 36 + DataSize;

		TArray<uint8> Bytes;
		Bytes.Reserve(44 + DataSize);

		auto AppendBytes = [&Bytes](const void* Ptr, int32 Count)
		{
			const uint8* P = static_cast<const uint8*>(Ptr);
			Bytes.Append(P, Count);
		};
		auto AppendU32 = [&AppendBytes](uint32 V) { AppendBytes(&V, 4); };
		auto AppendU16 = [&AppendBytes](uint16 V) { AppendBytes(&V, 2); };

		AppendBytes("RIFF", 4);
		AppendU32(RiffSize);
		AppendBytes("WAVE", 4);
		AppendBytes("fmt ", 4);
		AppendU32(16);
		AppendU16(1); // PCM
		AppendU16(1); // Mono
		AppendU32(SampleRate);
		AppendU32(SampleRate * 2);
		AppendU16(2);
		AppendU16(16);
		AppendBytes("data", 4);
		AppendU32(DataSize);

		for (float S : Samples)
		{
			const int16 Sample16 = static_cast<int16>(FMath::Clamp(FMath::RoundToInt(S * Scale * 32767.0f), -32767, 32767));
			AppendU16(static_cast<uint16>(Sample16));
		}

		FFileHelper::SaveArrayToFile(Bytes, *FilePath);
	}

	USoundClass* CreateSoundClass(const FString& PackagePath, const FString& AssetName)
	{
		UPackage* Package = CreatePackage(*PackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();
		USoundClass* SoundClass = NewObject<USoundClass>(Package, FName(*AssetName), RF_Public | RF_Standalone);
		if (!SoundClass)
		{
			return nullptr;
		}
		SaveAssetPackage(SoundClass, PackagePath);
		return SoundClass;
	}

	USoundMix* CreateSoundMix(const FString& PackagePath, const FString& AssetName)
	{
		UPackage* Package = CreatePackage(*PackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();
		USoundMix* SoundMix = NewObject<USoundMix>(Package, FName(*AssetName), RF_Public | RF_Standalone);
		if (!SoundMix)
		{
			return nullptr;
		}
		SaveAssetPackage(SoundMix, PackagePath);
		return SoundMix;
	}

	USoundWave* ImportWavAsSoundWave(const FString& WavPath, const FString& WavePackagePath, const FString& WaveAssetName, USoundClass* SoundClass = nullptr)
	{
		UPackage* Package = CreatePackage(*WavePackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();

		USoundFactory* SoundFactory = NewObject<USoundFactory>();
		SoundFactory->bAutoCreateCue = false;

		bool bCancelled = false;
		UObject* Imported = SoundFactory->ImportObject(
			USoundWave::StaticClass(),
			Package,
			FName(*WaveAssetName),
			RF_Public | RF_Standalone,
			WavPath,
			nullptr,
			bCancelled);

		USoundWave* SoundWave = Cast<USoundWave>(Imported);
		if (SoundWave)
		{
			if (SoundClass)
			{
				SoundWave->SoundClassObject = SoundClass;
			}
			SaveAssetPackage(SoundWave, WavePackagePath);
		}
		return SoundWave;
	}

	USoundAttenuation* CreateSpatialAttenuation(const FString& PackagePath, const FString& AssetName)
	{
		UPackage* Package = CreatePackage(*PackagePath);
		if (!Package)
		{
			return nullptr;
		}
		USoundAttenuation* Attenuation = NewObject<USoundAttenuation>(Package, FName(*AssetName), RF_Public | RF_Standalone);
		if (!Attenuation)
		{
			return nullptr;
		}
		Attenuation->Attenuation.bAttenuate = true;
		Attenuation->Attenuation.bSpatialize = true;
		Attenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		Attenuation->Attenuation.AttenuationShapeExtents = FVector(350.0f, 0.0f, 0.0f);
		Attenuation->Attenuation.FalloffDistance = 3200.0f;
		SaveAssetPackage(Attenuation, PackagePath);
		return Attenuation;
	}

	USoundCue* CreateModulatedSoundCue(USoundWave* SoundWave, USoundAttenuation* Attenuation, const FString& CuePackagePath, const FString& CueAssetName, float PitchMin, float PitchMax, float VolumeMin, float VolumeMax, USoundClass* SoundClass = nullptr)
	{
		if (!SoundWave)
		{
			return nullptr;
		}

		UPackage* Package = CreatePackage(*CuePackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();

		USoundCue* SoundCue = NewObject<USoundCue>(Package, FName(*CueAssetName), RF_Public | RF_Standalone);
		if (!SoundCue)
		{
			return nullptr;
		}

		SoundCue->AttenuationSettings = Attenuation;
		if (SoundClass)
		{
			SoundCue->SoundClassObject = SoundClass;
		}

		USoundNodeWavePlayer* WavePlayer = SoundCue->ConstructSoundNode<USoundNodeWavePlayer>();
		WavePlayer->SetSoundWave(SoundWave);

		USoundNodeModulator* Modulator = SoundCue->ConstructSoundNode<USoundNodeModulator>();
		Modulator->PitchMin = PitchMin;
		Modulator->PitchMax = PitchMax;
		Modulator->VolumeMin = VolumeMin;
		Modulator->VolumeMax = VolumeMax;
		Modulator->CreateStartingConnectors();
		Modulator->ChildNodes[0] = WavePlayer;

		SoundCue->FirstNode = Modulator;
		SoundCue->LinkGraphNodesFromSoundNodes();

		SaveAssetPackage(SoundCue, CuePackagePath);
		return SoundCue;
	}

	USoundCue* CreateLoopingMusicCue(USoundWave* SoundWave, const FString& CuePackagePath, const FString& CueAssetName, float VolumeMultiplier, USoundClass* SoundClass = nullptr)
	{
		if (!SoundWave)
		{
			return nullptr;
		}

		SoundWave->bLooping = true;
		if (SoundClass)
		{
			SoundWave->SoundClassObject = SoundClass;
		}
		if (UPackage* WavePkg = SoundWave->GetOutermost())
		{
			WavePkg->FullyLoad();
			SaveAssetPackage(SoundWave, WavePkg->GetName());
		}

		UPackage* Package = CreatePackage(*CuePackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();

		USoundCue* SoundCue = NewObject<USoundCue>(Package, FName(*CueAssetName), RF_Public | RF_Standalone);
		if (!SoundCue)
		{
			return nullptr;
		}

		SoundCue->VolumeMultiplier = VolumeMultiplier;
		if (SoundClass)
		{
			SoundCue->SoundClassObject = SoundClass;
		}

		USoundNodeWavePlayer* WavePlayer = SoundCue->ConstructSoundNode<USoundNodeWavePlayer>();
		WavePlayer->SetSoundWave(SoundWave);
		WavePlayer->bLooping = true;

		SoundCue->FirstNode = WavePlayer;
		SoundCue->LinkGraphNodesFromSoundNodes();
		SaveAssetPackage(SoundCue, CuePackagePath);
		return SoundCue;
	}

	struct FSfxSpec
	{
		FString WaveName;
		FString CueName;
		float PitchMin = 0.94f;
		float PitchMax = 1.06f;
		TFunction<TArray<float>(FRandomStream&)> Generator;
	};
}
#endif

int32 USDSBuildAudioAssetsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace SDSAudioGen;

	const FString TempWavDir = FPaths::ProjectSavedDir() / TEXT("AudioGen");
	IFileManager::Get().MakeDirectory(*TempWavDir, true);

	FRandomStream Rng(42);

	TArray<FSfxSpec> Specs;

	// 1. Rifle Fire
	Specs.Add({ TEXT("SW_Weapon_Rifle_Fire"), TEXT("SC_Weapon_Rifle_Fire"), 0.93f, 1.07f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.22f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 180.f * ExpDecay(t, 0.03f) + 55.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = 0.6f * FMath::Sin(Phase) * ExpDecay(t, 0.04f) + 0.8f * R.FRandRange(-1.f, 1.f) * ExpDecay(t, 0.045f);
		}
		ApplyLowPass(S, 0.45f);
		return S;
	}});

	// 2. Shotgun Fire
	Specs.Add({ TEXT("SW_Weapon_Shotgun_Fire"), TEXT("SC_Weapon_Shotgun_Fire"), 0.93f, 1.05f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.38f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 130.f * ExpDecay(t, 0.05f) + 40.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = 0.8f * FMath::Sin(Phase) * ExpDecay(t, 0.09f) + 0.9f * R.FRandRange(-1.f, 1.f) * ExpDecay(t, 0.11f);
		}
		ApplyLowPass(S, 0.35f);
		return S;
	}});

	// 3. Pistol Fire
	Specs.Add({ TEXT("SW_Weapon_Pistol_Fire"), TEXT("SC_Weapon_Pistol_Fire"), 0.95f, 1.08f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.16f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 280.f * ExpDecay(t, 0.02f) + 80.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = 0.5f * FMath::Sin(Phase) * ExpDecay(t, 0.025f) + 0.85f * R.FRandRange(-1.f, 1.f) * ExpDecay(t, 0.03f);
		}
		ApplyLowPass(S, 0.55f);
		return S;
	}});

	// 4. Grenade Launcher Fire
	Specs.Add({ TEXT("SW_Weapon_Launcher_Fire"), TEXT("SC_Weapon_Launcher_Fire"), 0.94f, 1.06f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.32f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 160.f * ExpDecay(t, 0.06f) + 55.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = FMath::Sin(Phase) * ExpDecay(t, 0.08f) + 0.4f * R.FRandRange(-1.f, 1.f) * ExpDecay(t, 0.05f);
		}
		ApplyLowPass(S, 0.25f);
		return S;
	}});

	// 5. Explosion
	Specs.Add({ TEXT("SW_Weapon_Explosion"), TEXT("SC_Weapon_Explosion"), 0.90f, 1.08f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.85f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 90.f * ExpDecay(t, 0.12f) + 28.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = 0.75f * FMath::Sin(Phase) * ExpDecay(t, 0.22f) + 0.9f * R.FRandRange(-1.f, 1.f) * ExpDecay(t, 0.28f);
		}
		ApplyLowPass(S, 0.18f);
		return S;
	}});

	// 6. Reload
	Specs.Add({ TEXT("SW_Weapon_Reload"), TEXT("SC_Weapon_Reload"), 0.96f, 1.04f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.35f);
		TArray<float> S; S.SetNumZeroed(N);
		auto AddClick = [&](float OffsetSec, float Freq)
		{
			const int32 Start = static_cast<int32>(OffsetSec * SampleRate);
			const int32 Len = static_cast<int32>(0.06f * SampleRate);
			for (int32 i = 0; i < Len && (Start + i) < N; ++i)
			{
				const float t = static_cast<float>(i) / SampleRate;
				S[Start + i] += (FMath::Sin(2.f * PI * Freq * t) + 0.5f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.012f);
			}
		};
		AddClick(0.02f, 950.f);
		AddClick(0.18f, 1350.f);
		ApplyLowPass(S, 0.6f);
		return S;
	}});

	// 7. Empty / Dry Fire
	Specs.Add({ TEXT("SW_Weapon_Empty"), TEXT("SC_Weapon_Empty"), 0.95f, 1.05f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.08f);
		TArray<float> S; S.SetNumZeroed(N);
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			S[i] = (FMath::Sin(2.f * PI * 1600.f * t) + 0.6f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.008f);
		}
		return S;
	}});

	// 8. Equip
	Specs.Add({ TEXT("SW_Weapon_Equip"), TEXT("SC_Weapon_Equip"), 0.95f, 1.05f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.18f);
		TArray<float> S; S.SetNumZeroed(N);
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			S[i] = (0.6f * FMath::Sin(2.f * PI * (600.f + 800.f * t) * t) + 0.4f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.03f);
		}
		ApplyLowPass(S, 0.5f);
		return S;
	}});

	// 9. Melee Swing
	Specs.Add({ TEXT("SW_Melee_Swing"), TEXT("SC_Melee_Swing"), 0.92f, 1.08f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.22f);
		TArray<float> S; S.SetNumZeroed(N);
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Env = FMath::Pow(FMath::Sin(PI * FMath::Min(1.f, t / 0.22f)), 1.5f);
			S[i] = R.FRandRange(-1.f, 1.f) * Env;
		}
		ApplyLowPass(S, 0.15f);
		return S;
	}});

	// 10. Melee Hit
	Specs.Add({ TEXT("SW_Melee_Hit"), TEXT("SC_Melee_Hit"), 0.92f, 1.08f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.20f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 190.f * ExpDecay(t, 0.025f) + 45.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = (FMath::Sin(Phase) + 0.5f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.04f);
		}
		ApplyLowPass(S, 0.30f);
		return S;
	}});

	// 11. Pickup Health
	Specs.Add({ TEXT("SW_Pickup_Health"), TEXT("SC_Pickup_Health"), 0.98f, 1.02f, [](FRandomStream&)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.35f);
		TArray<float> S; S.SetNumZeroed(N);
		const float Offs[3] = { 0.0f, 0.09f, 0.18f };
		const float Freqs[3] = { 523.25f, 659.25f, 783.99f };
		for (int32 k = 0; k < 3; ++k)
		{
			const int32 St = static_cast<int32>(Offs[k] * SampleRate);
			for (int32 i = 0; St + i < N; ++i)
			{
				const float t = static_cast<float>(i) / SampleRate;
				S[St + i] += 0.5f * FMath::Sin(2.f * PI * Freqs[k] * t) * ExpDecay(t, 0.09f);
			}
		}
		return S;
	}});

	// 12. Pickup Ammo
	Specs.Add({ TEXT("SW_Pickup_Ammo"), TEXT("SC_Pickup_Ammo"), 0.96f, 1.04f, [](FRandomStream&)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.22f);
		TArray<float> S; S.SetNumZeroed(N);
		const float Offs[2] = { 0.0f, 0.055f };
		const float Freqs[2] = { 1100.f, 1480.f };
		for (int32 k = 0; k < 2; ++k)
		{
			const int32 St = static_cast<int32>(Offs[k] * SampleRate);
			for (int32 i = 0; St + i < N; ++i)
			{
				const float t = static_cast<float>(i) / SampleRate;
				S[St + i] += (FMath::Sin(2.f * PI * Freqs[k] * t) + 0.3f * FMath::Sin(2.f * PI * Freqs[k] * 2.3f * t)) * ExpDecay(t, 0.035f);
			}
		}
		return S;
	}});

	// 13. Pickup Item
	Specs.Add({ TEXT("SW_Pickup_Item"), TEXT("SC_Pickup_Item"), 0.98f, 1.02f, [](FRandomStream&)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.50f);
		TArray<float> S; S.SetNumZeroed(N);
		const float Offs[3] = { 0.0f, 0.08f, 0.16f };
		const float Freqs[3] = { 440.f, 659.25f, 880.f };
		for (int32 k = 0; k < 3; ++k)
		{
			const int32 St = static_cast<int32>(Offs[k] * SampleRate);
			for (int32 i = 0; St + i < N; ++i)
			{
				const float t = static_cast<float>(i) / SampleRate;
				S[St + i] += 0.5f * (FMath::Sin(2.f * PI * Freqs[k] * t) + 0.25f * FMath::Sin(4.f * PI * Freqs[k] * t)) * ExpDecay(t, 0.14f);
			}
		}
		return S;
	}});

	// 14. Interact Success
	Specs.Add({ TEXT("SW_Interact_Success"), TEXT("SC_Interact_Success"), 0.96f, 1.04f, [](FRandomStream&)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.24f);
		TArray<float> S; S.SetNumZeroed(N);
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			S[i] = (FMath::Sin(2.f * PI * 420.f * t) + 0.5f * FMath::Sin(2.f * PI * 840.f * t)) * ExpDecay(t, 0.05f);
		}
		return S;
	}});

	// 15. Interact Fail
	Specs.Add({ TEXT("SW_Interact_Fail"), TEXT("SC_Interact_Fail"), 0.96f, 1.04f, [](FRandomStream&)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.22f);
		TArray<float> S; S.SetNumZeroed(N);
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			S[i] = (FMath::Sin(2.f * PI * 130.f * t) + FMath::Sin(2.f * PI * 142.f * t)) * ExpDecay(t, 0.07f);
		}
		ApplyLowPass(S, 0.4f);
		return S;
	}});

	// 16. Enemy Melee Attack
	Specs.Add({ TEXT("SW_Enemy_MeleeAttack"), TEXT("SC_Enemy_MeleeAttack"), 0.90f, 1.10f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.25f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 220.f * ExpDecay(t, 0.06f) + 70.f;
			Phase += 2.f * PI * Freq / SampleRate;
			const float Saw = 2.f * FMath::Fmod(Phase / (2.f * PI), 1.f) - 1.f;
			S[i] = (0.6f * Saw + 0.4f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.065f);
		}
		ApplyLowPass(S, 0.28f);
		return S;
	}});

	// 17. Enemy Ranged Fire
	Specs.Add({ TEXT("SW_Enemy_RangedFire"), TEXT("SC_Enemy_RangedFire"), 0.92f, 1.08f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.20f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 850.f * ExpDecay(t, 0.04f) + 160.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = (FMath::Sin(Phase) + 0.4f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.05f);
		}
		ApplyLowPass(S, 0.5f);
		return S;
	}});

	// 18. Enemy Hurt
	Specs.Add({ TEXT("SW_Enemy_Hurt"), TEXT("SC_Enemy_Hurt"), 0.90f, 1.12f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.16f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 160.f * ExpDecay(t, 0.04f) + 65.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = (FMath::Sin(Phase) + 0.5f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.045f);
		}
		ApplyLowPass(S, 0.35f);
		return S;
	}});

	// 19. Enemy Death
	Specs.Add({ TEXT("SW_Enemy_Death"), TEXT("SC_Enemy_Death"), 0.90f, 1.10f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.48f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 220.f * ExpDecay(t, 0.15f) + 35.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = (0.7f * FMath::Sin(Phase) + 0.5f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.16f);
		}
		ApplyLowPass(S, 0.22f);
		return S;
	}});

	// 20. Player Hurt
	Specs.Add({ TEXT("SW_Player_Hurt"), TEXT("SC_Player_Hurt"), 0.94f, 1.06f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.18f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 140.f * ExpDecay(t, 0.03f) + 50.f;
			Phase += 2.f * PI * Freq / SampleRate;
			S[i] = (0.8f * FMath::Sin(Phase) + 0.4f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.05f);
		}
		ApplyLowPass(S, 0.30f);
		return S;
	}});

	// 21. Door Locked
	Specs.Add({ TEXT("SW_Door_Locked"), TEXT("SC_Door_Locked"), 0.96f, 1.04f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.28f);
		TArray<float> S; S.SetNumZeroed(N);
		for (float Off : { 0.0f, 0.09f })
		{
			const int32 St = static_cast<int32>(Off * SampleRate);
			const int32 Len = static_cast<int32>(0.08f * SampleRate);
			for (int32 i = 0; i < Len && (St + i) < N; ++i)
			{
				const float t = static_cast<float>(i) / SampleRate;
				S[St + i] += (FMath::Sin(2.f * PI * 95.f * t) + 0.6f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.025f);
			}
		}
		ApplyLowPass(S, 0.30f);
		return S;
	}});

	// 22. Door Unlock
	Specs.Add({ TEXT("SW_Door_Unlock"), TEXT("SC_Door_Unlock"), 0.98f, 1.02f, [](FRandomStream&)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.70f);
		TArray<float> S; S.SetNumZeroed(N);
		const float Offs[4] = { 0.0f, 0.12f, 0.24f, 0.36f };
		const float Freqs[4] = { 220.f, 329.63f, 440.f, 659.25f };
		for (int32 k = 0; k < 4; ++k)
		{
			const int32 St = static_cast<int32>(Offs[k] * SampleRate);
			for (int32 i = 0; St + i < N; ++i)
			{
				const float t = static_cast<float>(i) / SampleRate;
				S[St + i] += 0.45f * FMath::Sin(2.f * PI * Freqs[k] * t) * ExpDecay(t, 0.20f);
			}
		}
		return S;
	}});

	// 23. Door Open
	Specs.Add({ TEXT("SW_Door_Open"), TEXT("SC_Door_Open"), 0.96f, 1.04f, [](FRandomStream& R)
	{
		const int32 N = static_cast<int32>(SampleRate * 0.65f);
		TArray<float> S; S.SetNumZeroed(N);
		float Phase = 0.f;
		for (int32 i = 0; i < N; ++i)
		{
			const float t = static_cast<float>(i) / SampleRate;
			const float Freq = 110.f + 35.f * FMath::Sin(2.f * PI * 6.0f * t);
			Phase += 2.f * PI * Freq / SampleRate;
			const float Creak = FMath::Sin(Phase) * (0.5f + 0.5f * FMath::Sin(2.f * PI * 18.f * t));
			S[i] = (0.7f * Creak + 0.3f * R.FRandRange(-1.f, 1.f)) * ExpDecay(t, 0.25f);
		}
		ApplyLowPass(S, 0.25f);
		return S;
	}});

	CreateSoundMix(TEXT("/Game/Audio/SM_SDS_AudioSettings"), TEXT("SM_SDS_AudioSettings"));
	USoundClass* MusicClass = CreateSoundClass(TEXT("/Game/Audio/SC_SDS_Music"), TEXT("SC_SDS_Music"));
	USoundClass* SFXClass = CreateSoundClass(TEXT("/Game/Audio/SC_SDS_SFX"), TEXT("SC_SDS_SFX"));

	USoundAttenuation* SpatialAttenuation = CreateSpatialAttenuation(TEXT("/Game/Audio/SA_SDS_World3D"), TEXT("SA_SDS_World3D"));

	TMap<FString, USoundCue*> CreatedCues;
	for (const FSfxSpec& Spec : Specs)
	{
		const FString WavPath = TempWavDir / (Spec.WaveName + TEXT(".wav"));
		const TArray<float> Samples = Spec.Generator(Rng);
		WriteWavFile(WavPath, Samples);

		const FString WavePkgPath = FString::Printf(TEXT("/Game/Audio/SFX/%s"), *Spec.WaveName);
		USoundWave* Wave = ImportWavAsSoundWave(WavPath, WavePkgPath, Spec.WaveName, SFXClass);
		if (!Wave)
		{
			UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to import SoundWave %s"), *WavePkgPath);
			continue;
		}

		const FString CuePkgPath = FString::Printf(TEXT("/Game/Audio/Cues/%s"), *Spec.CueName);
		USoundCue* Cue = CreateModulatedSoundCue(Wave, SpatialAttenuation, CuePkgPath, Spec.CueName, Spec.PitchMin, Spec.PitchMax, 0.92f, 1.0f, SFXClass);
		if (Cue)
		{
			CreatedCues.Add(Spec.CueName, Cue);
			UE_LOG(LogSuperDeadlyShooter, Log, TEXT("Created SoundWave + SoundCue: %s"), *CuePkgPath);
		}
	}

	UE_LOG(LogSuperDeadlyShooter, Log, TEXT("SDSBuildAudioAssetsCommandlet complete: %d SoundCues created."), CreatedCues.Num());

	struct FMusicSpec
	{
		const TCHAR* WavFileName;
		const TCHAR* WaveAssetName;
		const TCHAR* CueAssetName;
		float VolumeMultiplier;
	};
	const FMusicSpec MusicSpecs[] = {
		{ TEXT("SW_Music_PurgatoryCombat.wav"), TEXT("SW_Music_PurgatoryCombat"), TEXT("SC_Music_PurgatoryCombat"), 0.65f },
		{ TEXT("SW_Amb_PurgatoryDrone.wav"),    TEXT("SW_Amb_PurgatoryDrone"),    TEXT("SC_Amb_PurgatoryDrone"),    0.45f }
	};
	const FString MusicSourceDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../ArtSource/Audio"));
	for (const FMusicSpec& Music : MusicSpecs)
	{
		const FString WavPath = MusicSourceDir / Music.WavFileName;
		const FString WavePkgPath = FString::Printf(TEXT("/Game/Audio/Music/%s"), Music.WaveAssetName);
		const FString CuePkgPath = FString::Printf(TEXT("/Game/Audio/Music/%s"), Music.CueAssetName);

		if (!FPaths::FileExists(WavPath))
		{
			UE_LOG(LogSuperDeadlyShooter, Warning, TEXT("Music WAV not found, assigning SoundClass on existing assets: %s"), *WavPath);
			if (MusicClass)
			{
				if (USoundBase* ExistingWave = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("%s.%s"), *WavePkgPath, Music.WaveAssetName)))
				{
					ExistingWave->SoundClassObject = MusicClass;
					SaveAssetPackage(ExistingWave, WavePkgPath);
				}
				if (USoundBase* ExistingCue = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("%s.%s"), *CuePkgPath, Music.CueAssetName)))
				{
					ExistingCue->SoundClassObject = MusicClass;
					SaveAssetPackage(ExistingCue, CuePkgPath);
				}
			}
			continue;
		}

		USoundWave* Wave = ImportWavAsSoundWave(WavPath, WavePkgPath, Music.WaveAssetName, MusicClass);
		if (!Wave)
		{
			UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to import music SoundWave %s"), *WavePkgPath);
			continue;
		}

		if (USoundCue* Cue = CreateLoopingMusicCue(Wave, CuePkgPath, Music.CueAssetName, Music.VolumeMultiplier, MusicClass))
		{
			UE_LOG(LogSuperDeadlyShooter, Log, TEXT("Created looping music SoundWave + SoundCue: %s"), *CuePkgPath);
		}
	}
#endif
	return 0;
}
