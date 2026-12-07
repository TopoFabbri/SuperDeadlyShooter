// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class SuperDeadlyShooter : ModuleRules
{
	public SuperDeadlyShooter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayTags",
			"GameplayAbilities",
			"GameplayTasks",
			"UMG",
			"Niagara",
			"AIModule",
			"NavigationSystem",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Slate",
			"SlateCore",
			"AnimGraphRuntime",
			"AssetRegistry"
		});

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"UnrealEd",
				"AudioEditor",
				"AnimGraph",
				"BlueprintGraph",
				"UMGEditor"
			});
		}
	}
}
