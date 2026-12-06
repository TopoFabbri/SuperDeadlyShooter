#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace SDSCommandletAssetUtils
{
	template <typename TAsset>
	TAsset* CreateOrReplaceAsset(const FString& PackagePath, bool& bOutSuccess)
	{
		bOutSuccess = false;
		UPackage* Package = CreatePackage(*PackagePath);
		if (!Package)
		{
			return nullptr;
		}
		Package->FullyLoad();

		const FName AssetName = FPackageName::GetShortFName(*PackagePath);
		TAsset* Existing = FindObject<TAsset>(Package, *AssetName.ToString());
		TAsset* Asset = Existing ? Existing : NewObject<TAsset>(Package, AssetName, RF_Public | RF_Standalone);
		if (Asset)
		{
			Asset->SetFlags(RF_Public | RF_Standalone);
			if (!Existing)
			{
				FAssetRegistryModule::AssetCreated(Asset);
			}
			bOutSuccess = true;
		}
		return Asset;
	}

	inline bool SaveAssetPackage(UObject* Asset, const FString& PackagePath)
	{
		if (!Asset)
		{
			return false;
		}
		UPackage* Package = Asset->GetOutermost();
		Package->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(Asset);

		const FString Extension = Asset->IsA<UWorld>()
			? FPackageName::GetMapPackageExtension()
			: FPackageName::GetAssetPackageExtension();
		const FString Filename = FPackageName::LongPackageNameToFilename(PackagePath, Extension);

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;
		return UPackage::SavePackage(Package, Asset, *Filename, SaveArgs);
	}

	inline bool SaveAssetPackage(UObject* Asset)
	{
		if (!Asset)
		{
			return false;
		}
		return SaveAssetPackage(Asset, Asset->GetOutermost()->GetName());
	}
}

#endif // WITH_EDITOR
