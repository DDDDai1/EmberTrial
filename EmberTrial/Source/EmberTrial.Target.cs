// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

// Runtime目标保留Core / UI，不把Editor校验器或编辑器依赖带入游戏。
public class EmberTrialTarget : TargetRules
{
    public EmberTrialTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.AddRange(new string[] { "EmberTrial", "EmberTrialUI" });
    }
}
