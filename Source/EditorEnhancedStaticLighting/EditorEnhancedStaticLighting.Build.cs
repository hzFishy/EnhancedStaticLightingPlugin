// By hzFishy - 2026 - Do whatever you want with it.

using UnrealBuildTool;

public class EditorEnhancedStaticLighting : ModuleRules
{
    public EditorEnhancedStaticLighting(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                // Core Engine
                "Core", 
                // Editor
                "EditorSubsystem",
                // Misc
                "DeveloperSettings"
            }
        );
        
        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                // Core Engine
                "CoreUObject", "Engine",
                // UI
                "Slate", "SlateCore",
                // Inputs
                "InputCore",
                // Editor
                "UnrealEd", "ToolWidgets", "ToolMenus", "WorkspaceMenuStructure", "Landscape",
                // Lighting
                "GPULightmass"
            }
        );
    }
}