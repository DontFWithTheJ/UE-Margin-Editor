// Copyright 2026 Non Sequitur. All Rights Reserved.

using UnrealBuildTool;

public class MarginEditor : ModuleRules
{
    public MarginEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",
            "CoreUObject",
            "Engine"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Slate",
            "SlateCore",
            "InputCore",
            "UnrealEd",
            "PropertyEditor",
            "AppFramework"
        });
    }
}
