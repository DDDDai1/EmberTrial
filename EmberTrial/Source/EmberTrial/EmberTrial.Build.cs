using UnrealBuildTool;

public class EmberTrial : ModuleRules
{
    public EmberTrial(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // UE 5.9 excludes module-level Tests by default. Preserve development automation.
        bForceIncludeTestsFolder = Target.Configuration != UnrealTargetConfiguration.Shipping &&
            Target.Configuration != UnrealTargetConfiguration.Test;

        // 公开头导出ASC / Tag / 输入与AI类型；保持现有Public依赖，不引入UI / Editor。
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "ApplicationCore", "InputCore", "EnhancedInput",
            "GameplayAbilities", "GameplayTags", "AIModule"
        });

        // Gameplay任务 / 物理只在实现中使用；旧Practice头通过ModuleDirectory私有路径解析。
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "GameplayTasks", "PhysicsCore", "SlateCore", "Niagara"
        });

        // 遗物目录集成测试只在Editor编译；Game不引入AssetRegistry依赖。
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("AssetRegistry");
        }

        PrivateIncludePaths.Add(ModuleDirectory);
    }
}
