// Copyright © 2026 Helen Allien Poe. See LICENSE.

using UnrealBuildTool;

public class ThroughArcaneEyes : ModuleRules
{
	public ThroughArcaneEyes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		// Engine core
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });

		// Input
		PublicDependencyModuleNames.AddRange(new string[] { "EnhancedInput" });

		// UI
		PublicDependencyModuleNames.AddRange(new string[] { "UMG", "CommonUI", "ModelViewViewModel" });

		// VFX
		PublicDependencyModuleNames.AddRange(new string[] { "Niagara" });

		// GAS
		PublicDependencyModuleNames.AddRange(new string[] { "GameplayAbilities", "GameplayTags", "GameplayTasks" });
		
		// Project Settings pages (UDeveloperSettings)
		PublicDependencyModuleNames.AddRange(new string[] { "DeveloperSettings" });

		// Geometry Script (procedural islands)
		PublicDependencyModuleNames.AddRange(new string[] { "GeometryFramework", "GeometryScriptingCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "GeometryCore" });

		// Slate brushes for code-built widgets
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
