using UnrealBuildTool;

public class Ombolix : ModuleRules
{
	public Ombolix(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"DeveloperSettings"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Engine",
				"UnrealEd",
				"Slate",
				"SlateCore",
				"InputCore",
				"ToolMenus",
				"HTTP",
				"Json",
				"AssetRegistry",
				"ContentBrowser",
				"Projects",
				"BlueprintGraph",
				"ImageWrapper"
			}
		);
	}
}
