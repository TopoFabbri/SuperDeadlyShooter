// Copyright Epic Games, Inc. All Rights Reserved.

#include "Inventory/SDSInventoryItemDataAsset.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/StaticMesh.h"
#include "UObject/Package.h"

USDSInventoryItemDataAsset* USDSInventoryItemDataAsset::CreateDefaultRustyCogPreset(UObject* Outer)
{
	UObject* TargetOuter = Outer ? Outer : GetTransientPackage();
	USDSInventoryItemDataAsset* Asset = NewObject<USDSInventoryItemDataAsset>(TargetOuter);
	Asset->ItemTag = SDSGameplayTags::Item_Puzzle_Cog;
	Asset->ItemName = FText::FromString(TEXT("Rusty Cog"));
	Asset->WorldMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Asset->VisualTint = FLinearColor(0.8f, 0.45f, 0.15f, 1.0f);
	Asset->bConsumeOnUse = true;
	return Asset;
}

USDSInventoryItemDataAsset* USDSInventoryItemDataAsset::CreateDefaultAncientFusePreset(UObject* Outer)
{
	UObject* TargetOuter = Outer ? Outer : GetTransientPackage();
	USDSInventoryItemDataAsset* Asset = NewObject<USDSInventoryItemDataAsset>(TargetOuter);
	Asset->ItemTag = SDSGameplayTags::Item_Puzzle_Fuse;
	Asset->ItemName = FText::FromString(TEXT("Ancient Fuse"));
	Asset->WorldMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")));
	Asset->VisualTint = FLinearColor(0.2f, 0.85f, 1.0f, 1.0f);
	Asset->bConsumeOnUse = true;
	return Asset;
}

USDSInventoryItemDataAsset* USDSInventoryItemDataAsset::CreateDefaultKey0001Preset(UObject* Outer)
{
	UObject* TargetOuter = Outer ? Outer : GetTransientPackage();
	USDSInventoryItemDataAsset* Asset = NewObject<USDSInventoryItemDataAsset>(TargetOuter);
	Asset->ItemTag = SDSGameplayTags::Item_Key_0001;
	Asset->ItemName = FText::FromString(TEXT("Key_0001"));
	Asset->WorldMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
	Asset->VisualTint = FLinearColor(1.0f, 0.85f, 0.1f, 1.0f);
	Asset->bConsumeOnUse = false;
	return Asset;
}
