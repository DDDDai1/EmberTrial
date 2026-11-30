# UE 5.9 Preview 2 迁移

2026-11-28。目标是在 Windows 上用 UE 5.9 Preview 2 打开、构建和验证 EmberTrial，随后由用户接入 Codex。Epic 在该版本提供 Unreal MCP 与 Unreal Assistant，MCP 处于 Experimental 阶段。[Preview 2 公告](https://forums.unrealengine.com/t/preview-2-unreal-engine-5-9-preview/2852840) · [Unreal MCP](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor)

## 当前状态

| 项目 | 实际状态 |
| --- | --- |
| 主工程 | `E:\UE_Project\Demo\EmberTrial\EmberTrial.uproject` 已关联 `5.9`。旧引擎 **5.5.4-40574608** 位于 `D:\UE5\UE_5.5`。 |
| 迁移基线 | `Artifacts/UE59_Migration/Baseline_5.5.4/EmberTrial`。已逐文件校验 SHA-256，含当前未提交源码和资产在内共 707 个文件，410 份 UE 资产。配置检查 PASS。 |
| 迁移副本 | `Artifacts/UE59_Migration/Preview_5.9/EmberTrial`。从基线复制工程与构建脚本，配置检查 PASS。构建输出、编辑器缓存和运行档将由迁移测试重新生成。 |
| UE 5.9 | 已安装在 `D:\UE5\UE_5.9`。`Engine/Build/Build.version` 与 Epic 安装清单均确认版本为 **5.9.0-60738873**。迁移副本关联 `5.9`。 |
| M8-01C | 用户验收尚未通过。候选地图、三份轻击序列与未提交修改已纳入迁移基线。 |

迁移基线保存在本地的忽略目录。Epic 建议在工程副本上升级，因为用新版本保存的资产可能无法再由旧版本读取。[Epic 工程升级说明](https://dev.epicgames.com/documentation/en-us/unreal-engine/updating-projects-to-newer-versions-of-unreal-engine)

## 安装与转换

1. 在 Epic Games Launcher 的「虚幻引擎 → 库」中新增引擎版本，选择 **5.9 Preview 2**，安装到独立目录。安装时记录实际目录。首次启动若有安装或账户提示，由用户处理。[Epic 安装说明](https://dev.epicgames.com/documentation/en-us/unreal-engine/install-unreal-engine)
2. 在迁移副本中切换关联，确认刚安装的引擎可以读取工程描述文件。检查三个模块的依赖、项目插件和两个 `Target.cs`，以实际 UBT 输出确定构建兼容设置，以及需要的 MSVC 和 Windows SDK。将首轮兼容修改留在副本中。
3. 分别运行 `EmberTrialEditor Win64 Development` 与 `EmberTrial Win64 Development`。用副本下的 `Tools/Refresh-CLion.ps1 -EngineRoot <实际引擎目录>` 生成三模块索引，验证 C++ 跳转、Editor 启动与调试。按真实 UBT 产物核对脚本的响应文件路径、C++ 标准和本机运行配置。
4. 在 UE 5.9 中复验下表。先验证打开、校验和 Cook，确需重存的资产按原因保存并记入迁移清单。测试存档和设置使用独立目录。

迁移副本的两个构建目标采用 `BuildSettingsVersion.V8` 和 `EngineIncludeOrderVersion.Unreal5_9`。UE 5.9 默认跳过模块顶层的 `Tests`，因此 Core 和 UI 在开发配置显式保留这些文件。UBT 已选择 VS2022 MSVC **14.44.35220** 与 Windows SDK **10.0.26100.0**。

2026-11-28，副本的 Editor Development 构建成功。首次构建在原 5.5 规则下触发共享构建产物的警告等级冲突，改为 V8 后通过。CLion 的 CMake 和 Ninja 配置成功，编译数据库包含 Core 121、UI 43、Editor 3 个编译单元。日志位于 `Artifacts/UE59_Migration/EditorBuildLocal.log`。

首次加载确认 75 份资产和 4 张地图可读。5.9 启动时对旧 `r.Mobile.VirtualTextures=False` 触发 Ensure，使命令行校验返回 1。副本已移除旧键，继续通过现有 `r.VirtualTextures=False` 设置关闭虚拟纹理。

首轮自动化执行了 60 项，45 项通过、15 项失败。UE 5.9 的 `APlayerController::IsLocalController()` 在没有 NetDriver 时要求已标记为本地控制器或关联 `ULocalPlayer`。受影响的测试在临时世界中直接生成控制器。为这些控制器补上 `SetAsLocalPlayerController()` 后，全组 **60 项通过，0 项失败**。日志位于 `Artifacts/UE59_Migration/Automation.log`。

正式路线 PIE 使用 D3D12 SM6。实际从主菜单进入 Entry，首场敌人到玩家的完整导航路径返回 3 个点，左键扣除 25、Q 恢复到 100，冲刺与 P 暂停恢复、闪避、混合遭遇锁定切换、祭坛 E 均通过。死亡 Retry 与返回菜单 Continue 均回到 A 点，X 为 −1050。记录位于 `Artifacts/UE59_Migration/FormalPIE.json` 与 `PIE.log`。

5.9 仍报告 Fab 插件依赖声明警告、GameplayEffect 的 `StackingType` 弃用，以及读入旧地图时的 Recast 容量调整提示。正式路线的实际寻路已通过，地图留待正常迭代时按需保存。

Win64 Development 的 Game 目标构建通过。UAT 使用该目标完成 Cook、Stage、Package 与 Archive，退出码 **0**，耗时 **419.33 秒**。包路径为 `Artifacts/UE59_Migration/Package/Attempt01/Windows/EmberTrial.exe`。[Game Build](../Artifacts/UE59_Migration/GameBuild.log) · [UAT 日志](../Artifacts/UE59_Migration/Package.log)

独立进程读入隔离目录中的 UE 5.5.4 存档。主菜单启用 Continue，实机点击后出生于 **Checkpoint_A**，恢复序号 **1**、已清场 **1**、空装备槽和治疗次数 **3**，四张 HUD 可见。人工按 Esc 停止电脑操作，验证记录到达 A 点。[独立运行日志](../Artifacts/UE59_Migration/PackagedSave55.log)

## 迁移验收

| 检查 | 通过条件 |
| --- | --- |
| 构建与 CLion | Editor / Game 双构建完成，三个模块均可索引，编辑器启动日志与 `Build.version` 一致 |
| 配置和资产 | 配置脚本、正式资产校验通过。主菜单、正式地图与轻击候选图能打开，角色、AnimBP、Montage、行为树和关键 Widget 可加载 |
| 自动化与键鼠 | 运行 `EmberTrial` 全组自动化。实机从主菜单进入，复验移动、锁定、攻击与闪避、遗物和设置、失败重试、保存退出和跨进程继续。M8-01C 的主观验收仍按原章节进行 |
| 打包 | Win64 Development 已完成 Build、Cook、Stage 和 Package，独立进程从主菜单读回隔离的 5.5.4 存档并恢复到 A 点 |

已同步 22 个工程文件，包含 `.uproject`、`DefaultEngine.ini`、两个 Target、两个模块 Build.cs、15 份测试和 CLion 刷新脚本。本地清单位于 `Artifacts/UE59_Migration/AppliedFiles.txt`。需要回退时重新使用保存的 5.5.4 基线及原引擎目录。Codex 接入由用户操作。

仓库内的主工程已使用 5.9 重新完成 Editor Development 构建、三模块 CLion 索引刷新和配置检查（0 错误、0 警告）。本机 CLion Run 指向 `D:/UE5/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe`。主工程的 411 份 Content 文件已与迁移前基线逐份核对 SHA-256。[主工程构建日志](../Artifacts/UE59_Migration/MainEditorBuild.log)

### 并行构建时的 D3D12 分配失败

首次独立包验证结束后，测试进程停留在 Checkpoint_A，与主工程首次 Editor Build 同时运行。**23:31:11**，游戏的 D3D12 Fence 调用返回 `E_OUTOFMEMORY`。日志记录本地显存用量 **2192 MB**、预算 **7188 MB**，整机可用物理内存仅 **8.55 MB**。主工程构建随后完成。单独运行 CLion 自带 CMake 和 Ninja 配置成功，生成 Core 121、UI 43、Editor 3 个索引条目。[崩溃日志](../Artifacts/UE59_Migration/PackagedSave55.log) · [CMake 复验](../Artifacts/UE59_Migration/RHI_Memory_Recheck/CMake.log)

迁移验证脚本现等待独立游戏退出，并在旧测试包仍运行时提示先退出再执行完整构建。实机验证与首次完整编译依次运行。日常变更只需重新读取 CMake 模型时，已有有效 UBT 产物可用 `Refresh-CLion.ps1 -SkipBuild` 更新索引。

同一份 5.9 开发包在编译空闲时以原 DX12 和画质重跑，读档抵达 A 点后运行 **3 分 21 秒**并正常退出，超过原先约 **3 分 10 秒**的崩溃时间。期间采到整机显卡用量峰值 **2427 MiB**。随后用原 CLion Debug 配置重新生成项目，三个模块共 **167** 个编译条目，均使用 5.9 的索引数据。检查时没有遗留的独立测试游戏或 Unreal Editor 进程。[独立包复跑](../Artifacts/UE59_Migration/RHI_Memory_Recheck/Standalone.log) · [内存采样](../Artifacts/UE59_Migration/RHI_Memory_Recheck/memory.csv) · [Debug CMake 配置日志](../Artifacts/UE59_Migration/RHI_Memory_Recheck/ReloadCLionDebug.log)

## Commit / Push

- 本轮提交纳入 22 份工程文件和更新的核心文档。可按 `AppliedFiles.txt` 核对工程文件，M8-01C 的动作资产与此前玩法改动按原批次提交。
- 迁移实现英文 `build: migrate EmberTrial to Unreal Engine 5.9 Preview 2`
- 迁移实现中文 `build: 将烬火试炼迁移至 Unreal Engine 5.9 Preview 2`
- 若单独提交文档，英文 `docs: record UE 5.9 migration and verification`
- 文档中文 `docs: 记录 UE 5.9 迁移与验收结果`
