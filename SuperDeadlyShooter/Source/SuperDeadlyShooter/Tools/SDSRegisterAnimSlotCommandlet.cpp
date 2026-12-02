// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tools/SDSRegisterAnimSlotCommandlet.h"

#include "Animation/Skeleton.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

USDSRegisterAnimSlotCommandlet::USDSRegisterAnimSlotCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
	ShowErrorCount = true;
}

int32 USDSRegisterAnimSlotCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const TCHAR* SkeletonPath = TEXT("/Game/Art/Characters/SK_Hero_Bob_Skeleton.SK_Hero_Bob_Skeleton");
	USkeleton* Skeleton = LoadObject<USkeleton>(nullptr, SkeletonPath);
	if (!Skeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to load Skeleton: %s"), SkeletonPath);
		return 1;
	}

	const FName UpperBodySlot(TEXT("UpperBody"));
	Skeleton->Modify();
	Skeleton->RegisterSlotNode(UpperBodySlot);
	Skeleton->SetSlotGroupName(UpperBodySlot, FAnimSlotGroup::DefaultGroupName);

	if (!Skeleton->ContainsSlotName(UpperBodySlot))
	{
		UE_LOG(LogTemp, Error, TEXT("ContainsSlotName(UpperBody) returned false after registration."));
		return 1;
	}

	UPackage* Package = Skeleton->GetOutermost();
	Package->MarkPackageDirty();
	const FString Filename = FPackageName::LongPackageNameToFilename(
		Package->GetName(), FPackageName::GetAssetPackageExtension());

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	if (!UPackage::SavePackage(Package, Skeleton, *Filename, SaveArgs))
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to save Skeleton package: %s"), *Filename);
		return 1;
	}

	UE_LOG(LogTemp, Display, TEXT("REGISTERED_SLOT_OK: UpperBody in %s on %s"),
		*Skeleton->GetSlotGroupName(UpperBodySlot).ToString(), *Filename);
	return 0;
#else
	return 0;
#endif
}
