// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

// Editor目标才包含工具模块；Game目标只保留两个Runtime模块。
public class EmberTrialEditorTarget : TargetRules
{
    public EmberTrialEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.AddRange(new string[] { "EmberTrial", "EmberTrialUI", "EmberTrialEditor" });
    }
}
