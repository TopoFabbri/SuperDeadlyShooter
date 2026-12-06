#include "Tools/SDSBuildMainMenuCommandlet.h"

#include "Core/SDSMainMenuGameMode.h"
#include "SuperDeadlyShooter.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

USDSBuildMainMenuCommandlet::USDSBuildMainMenuCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 USDSBuildMainMenuCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const FString MainMenuMapPath = TEXT("/Game/Maps/L_MainMenu");
	UPackage* MapPkg = CreatePackage(*MainMenuMapPath);
	if (!MapPkg)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to create package for %s."), *MainMenuMapPath);
		return 1;
	}
	MapPkg->FullyLoad();

	UWorld* World = UWorld::CreateWorld(EWorldType::Editor, false, FName(TEXT("L_MainMenu")), MapPkg, false);
	if (!World)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to create L_MainMenu UWorld."));
		return 1;
	}

	World->SetFlags(RF_Public | RF_Standalone);
	World->AddToRoot();

	if (AWorldSettings* WorldSettings = World->GetWorldSettings())
	{
		WorldSettings->DefaultGameMode = ASDSMainMenuGameMode::StaticClass();
	}

	FAssetRegistryModule::AssetCreated(World);
	MapPkg->MarkPackageDirty();

	const FString Filename = FPackageName::LongPackageNameToFilename(MainMenuMapPath, FPackageName::GetMapPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SaveArgs.SaveFlags = SAVE_NoError;
	const bool bSaved = UPackage::SavePackage(MapPkg, World, *Filename, SaveArgs);

	World->RemoveFromRoot();
	World->DestroyWorld(false);

	if (!bSaved)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to save %s to %s."), *MainMenuMapPath, *Filename);
		return 1;
	}

	UE_LOG(LogSuperDeadlyShooter, Log, TEXT("Saved %s successfully."), *MainMenuMapPath);
	return 0;
#else
	UE_LOG(LogSuperDeadlyShooter, Warning, TEXT("USDSBuildMainMenuCommandlet requires WITH_EDITOR."));
	return 1;
#endif
}
